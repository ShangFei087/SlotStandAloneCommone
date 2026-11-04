#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"
#include <string.h>

#define MH_WILD    9  //美猴王wild
#define MH_PRIZE   13
#define MH_MULTI   14

/* 奖金档位 1/2/3/5/8/10。策划案未给权重，先用固定档。 */
static uint8_t MhFaceTier(void)
{
	static const uint8_t face[6] = { 1, 2, 3, 5, 8, 10 };
	return face[JRandFrom(0, 5)];
}

static uint8_t MhUnlocked(const uint8_t* locked, uint8_t cells)
{
	uint8_t n = 0;
	uint8_t i;
	for (i = 0; i < cells; ++i)
	{
		if (!locked[i])
			++n;
	}
	return n;
}

static uint8_t MhPickUnlocked(const uint8_t* locked, uint8_t cells, uint8_t* found)
{
	uint8_t slot[GE_WheelChessMaxNum];
	uint8_t n = 0;
	uint8_t i;

	*found = 0;
	for (i = 0; i < cells; ++i)
	{
		if (!locked[i])
			slot[n++] = i;
	}
	if (n == 0)
		return 0;
	*found = 1;
	return slot[JRandFrom(0, (uint32_t)n - 1)];
}

static void MhFillColumnWild(Matrix_u* mxu, uint8_t col, int8_t* wildRow)
{
	uint8_t row;
	for (row = 0; row < 3; ++row)
	{
		uint8_t pos = (uint8_t)(row * COL_MAX + col);
		mxu->dataArray[pos] = MH_WILD;
		if (wildRow != NULL)
			wildRow[pos] = 1;
	}
}

void GameResult_3983_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3983_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3983_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
#ifdef _DebugControlMode
	if (inst == NULL) return;
	GameResult_DebugApplyFeature(info, inst, mxu, betVal, matrixBet, idVec, gameId, inst->gameConfig.header.Scatter, 3, inst->gameConfig.header.Bonus, 3);
#endif
}

void GameResult_3983_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	uint8_t index;
	uint8_t col;
	uint8_t row;
	uint16_t idVec[GE_MaxIDNum];

	(void)betVal;
	(void)freeMxu;
	if (info == NULL || inst == NULL) return;

	info->nFreeNum = 10;
	info->nFreeBet = 0;
	if (info->nFreeNum > GE_MaxFreeNum)
		info->nFreeNum = GE_MaxFreeNum;

	for (index = 0; index < info->nFreeNum; ++index)
	{
		Matrix_u mxu;
		Matrix_u tempmxu;
		uint8_t hit;
		int32_t win;

		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount);
		Matrix_u_copy(&tempmxu, &mxu);
		memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum);
		for (col = 0; col < COL_MAX; ++col)
		{
			hit = 0;
			for (row = 0; row < 3; ++row)
			{
				uint8_t pos = (uint8_t)(row * COL_MAX + col);
				if (mxu.dataArray[pos] == MH_WILD)
					hit = 1;
			}
			if (hit && col > 0)
				MhFillColumnWild(&tempmxu, col, info->WildPosArray[index]);
		}

		win = (int32_t)computeLineWins_Defaults(&tempmxu, idVec, &inst->gameConfig, gameId);
		info->FreeBetArray[index] = (uint32_t)win;
		info->nFreeBet += (uint32_t)win;
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index]));
		for (col = 0; col < tempmxu.idVecSize && col < GE_MaxIDNum; ++col)
			info->FreeIDVec[index][col] = idVec[col];
		Matrix_u_copy(&info->pFreeMxu[index], &mxu);
	}
}

void GameResult_3983_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{ 
	uint8_t locked[GE_WheelChessMaxNum]; // 格子是否已锁定
	uint16_t face[GE_WheelChessMaxNum]; // 奖金分数，档位乘线数，不含倍数
	uint8_t tier[GE_WheelChessMaxNum]; // 面值档 1/2/3/5/8/10
	uint8_t roundLock[GE_WheelChessMaxNum]; // 锁定轮次，触发盘为 0
	uint8_t tag[GE_WheelChessMaxNum]; // 1 奖金，2 倍数图标
	uint8_t mul[GE_WheelChessMaxNum]; // 该格已累计的倍数
	uint8_t kind[GE_WheelChessMaxNum]; // 结算用种类
	uint8_t i; // 格子下标
	uint8_t spins; // 剩余重转次数
	uint8_t played; // 已经转过的次数
	uint8_t lineCount; // 线数，用来换算奖金面值
	uint8_t cells; // 矩阵格子数量

	if (info == NULL || inst == NULL || bonusMxu == NULL) return;
	(void)betVal;
	(void)gameId;

	lineCount = inst->gameConfig.header.lineCount;
	cells = inst->gameConfig.header.wheelChessNum;

	memset(locked, 0, sizeof(locked));
	memset(face, 0, sizeof(face));
	memset(tier, 0, sizeof(tier));
	memset(roundLock, 0, sizeof(roundLock));
	memset(tag, 0, sizeof(tag));
	memset(mul, 0, sizeof(mul));
	memset(kind, 0, sizeof(kind));
	memset(info->BonusData, 0, sizeof(info->BonusData));
	info->nBonusBet = 0;

	for (i = 0; i < cells; ++i) 
	{ 
		if (bonusMxu->dataArray[i] != inst->gameConfig.header.Bonus)
			continue;
		locked[i] = 1;
		kind[i] = MH_PRIZE;
		tag[i] = 1;
		roundLock[i] = 0;
		tier[i] = MhFaceTier();
		face[i] = (uint16_t)(tier[i] * lineCount);
	} 

	spins = 3;
	played = 0;
	while (spins > 0)
	{
		uint8_t landed = 0;
		uint8_t newMulti = 0;

		++played;
		--spins;
		if (played <= 10)
		{
			for (i = 0; i < cells; ++i)
			{
				uint32_t roll;
				if (locked[i])
					continue;
				roll = JRandFrom(0, 99);
				if (roll < 55)
					continue;
				if (roll >= 78 && roll < 96)
					continue;

				landed = 1;
				locked[i] = 1;
				roundLock[i] = played;
				if (roll < 78)
				{
					kind[i] = MH_PRIZE;
					tag[i] = 1;
					tier[i] = MhFaceTier();
					face[i] = (uint16_t)(tier[i] * lineCount);
				}
				else
				{
					kind[i] = MH_MULTI;
					tag[i] = 2;
					++newMulti;
				}
			}
		}

		if (newMulti > 0)
		{
			for (i = 0; i < cells; ++i)
			{
				if (kind[i] != MH_PRIZE)
					continue;
				if (mul[i] == 0)
					mul[i] = (uint8_t)(1 + newMulti);
				else
					mul[i] = (uint8_t)(mul[i] + newMulti);
			}
			for (i = 0; i < cells; ++i)
			{
				if (kind[i] != MH_MULTI)
					continue;
				kind[i] = MH_PRIZE;
				mul[i] = 0;
				tier[i] = MhFaceTier();
				face[i] = (uint16_t)(tier[i] * lineCount);
			}
		}

		if (landed)
			spins = 3;

		landed = 1;
		for (i = 0; i < cells; ++i)
		{
			if (!locked[i])
				landed = 0;
		}
		if (landed)
			break;
	}

	for (i = 0; i < cells; ++i)
	{
		uint32_t score;
		if (!locked[i] || tag[i] == 0)
			continue;
		score = face[i];
		if (mul[i] > 0)
			score *= mul[i];
		info->nBonusBet += score;
		info->BonusData[i] = (uint16_t)(tag[i] * 10000u + roundLock[i] * 100u + tier[i]);
	}
	info->BlindSymbol = (int8_t)spins;
}

void GameResult_3983_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{ 
	uint8_t locked[GE_WheelChessMaxNum]; // 格子是否已锁定
	uint16_t face[GE_WheelChessMaxNum]; // 奖金分数，档位乘线数，不含倍数
	uint8_t tier[GE_WheelChessMaxNum]; // 奖金档位，彩金格则是彩金类型
	uint8_t roundLock[GE_WheelChessMaxNum]; // 锁定轮次，触发盘为 0
	uint8_t tag[GE_WheelChessMaxNum]; // 1 奖金，2 倍数图标，3 彩金
	uint8_t mul[GE_WheelChessMaxNum]; // 该格已累计的倍数
	uint8_t kind[GE_WheelChessMaxNum]; // 结算用种类
	uint8_t jpType[GAME_Local_JP_MAX]; // 待落彩金类型：0 Major，1 Minor，2 Mini
	uint8_t jpRound[GAME_Local_JP_MAX]; // 计划出现的重转轮次
	uint8_t jpUsed[GAME_Local_JP_MAX]; // 该枚彩金是否已经落下
	uint8_t jpCount; // 本局必须落下的彩金个数
	uint8_t prizeCap; // 奖金和倍数合计不能超过的格子数
	uint8_t prizeNum; // 已经占用的奖金和倍数格
	uint8_t i; // 格子下标
	uint8_t spins; // 剩余重转次数
	uint8_t played; // 已经转过的次数
	uint8_t lineCount; // 线数，用来换算奖金面值
	uint8_t cells; // 矩阵格子数量

	if (info == NULL || inst == NULL || jackpotMxu == NULL) return; // 参数不齐直接返回
	(void)betVal; // 彩金金额已在 JPBetArray，这里不用下注额
	(void)gameId; // 线数和格子数都从 inst 取

	lineCount = inst->gameConfig.header.lineCount; // 取线数
	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格子数

	memset(locked, 0, sizeof(locked)); // 清空锁定标记
	memset(face, 0, sizeof(face)); // 清空分数
	memset(tier, 0, sizeof(tier)); // 清空档位和彩金类型
	memset(roundLock, 0, sizeof(roundLock)); // 清空锁定轮次
	memset(tag, 0, sizeof(tag)); // 清空输出种类
	memset(mul, 0, sizeof(mul)); // 清空倍数
	memset(kind, 0, sizeof(kind)); // 清空结算种类
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 清空对外的格子编码
	info->nBonusBet = 0; // 奖金总倍数清零，不含彩金金额

	jpCount = info->nJPCount; // 彩金个数与已判定结果对齐
	if (jpCount > cells) // 彩金个数不能超过盘面
		jpCount = cells; // 超出部分截断
	prizeCap = (uint8_t)(cells - jpCount); // 奖金 + 倍数最多占这么多格
	prizeNum = 0; // 还没有占用

	// 彩金安排轮次
	for (i = 0; i < jpCount; ++i) 
	{
		jpType[i] = info->JPTypeArray[i]; // 记下类型，顺序不能打乱
		jpRound[i] = (uint8_t)JRandFrom(1, 10); // 随机落在第 1~10 轮
		jpUsed[i] = 0; // 还没落下
	} 

	// 扫描触发盘
	for (i = 0; i < cells; ++i) 
	{
		if (jackpotMxu->dataArray[i] != inst->gameConfig.header.Bonus) // 不是 Bonus
			continue; // 空白格留给后面重转，彩金也不在触发盘上出
		if (prizeNum >= prizeCap) // 奖金格已经达到上限
			continue; // 多出来的 Bonus 不再锁成奖金，把格子留给彩金
		++prizeNum; // 占用一格奖金
		locked[i] = 1; // 触发上来的 Bonus 立刻锁定
		kind[i] = MH_PRIZE; // 先变成奖金
		tag[i] = 1; // 输出万位为奖金
		roundLock[i] = 0; // 触发盘轮次记 0
		tier[i] = MhFaceTier(); // 抽面值档
		face[i] = (uint16_t)(tier[i] * lineCount); // 分数 = 档位乘线数
	} 

	spins = 3; // 初始给 3 次重转
	played = 0;
	while (spins > 0) 
	{ 
		uint8_t landed = 0; // 本转是否落下新图标
		uint8_t newMulti = 0; // 本转新落下的倍数图标个数

		++played;
		--spins;
		// 前 10 转可以落子，之后整转留空
		if (played <= 10)
		{ 
			// 本转先落彩金，再掷奖金和倍数
			uint8_t jpLeft = 0; // 还没落下的彩金个数
			uint8_t k; // 彩金下标
			uint8_t empty; // 当前空格数
			uint8_t forceAll; // 本转是否要把剩余彩金全部落下

			for (k = 0; k < jpCount; ++k) // 统计未落彩金
			{
				if (!jpUsed[k]) // 还没落下
					++jpLeft; // 剩余个数加一
			}
			empty = MhUnlocked(locked, cells); // 数空格
			forceAll = (played >= 10 || spins == 0 || (jpLeft > 0 && empty <= jpLeft)) ? 1 : 0; // 最后一轮、次数用尽或空格不够时必须出完
			for (k = 0; k < jpCount; ++k) 
			{ 
				uint8_t found = 0; // 是否找到空格
				uint8_t pos; // 落到的格子
				if (jpUsed[k]) // 已经落下
					continue; // 跳过
				if (!forceAll && jpRound[k] != played) // 不是本轮计划，也不是强制清尾
					continue; // 留到后面的轮次
				pos = MhPickUnlocked(locked, cells, &found); // 在空格里随机选一格
				if (!found) 
					break;
				locked[pos] = 1; // 彩金格锁定
				roundLock[pos] = played; // 千百位：实际落下的轮次
				tag[pos] = 3; // 万位：彩金
				tier[pos] = jpType[k]; // 十个位：0 Major，1 Minor，2 Mini
				kind[pos] = 0; // 不参与奖金倍数结算
				face[pos] = 0; // 彩金没有奖金面值
				jpUsed[k] = 1; // 这枚彩金已经出现
				landed = 1; // 本转有新图标
			} 

			for (i = 0; i < cells; ++i) // 逐格重转
			{ 
				uint32_t roll; // 本格随机数 0~99
				uint8_t left = 0; // 重转前再数一次未落彩金
				if (locked[i]) // 已锁定的格子不再重转
					continue;  
				for (k = 0; k < jpCount; ++k) // 统计还没落下的彩金
				{ // 看一枚彩金
					if (!jpUsed[k]) // 还没落下
						++left; // 需要继续留空格
				} 
				if (MhUnlocked(locked, cells) <= left) // 空格只够留给彩金
					break; // 不再落奖金或倍数
				if (prizeNum >= prizeCap) // 奖金和倍数已达到格子上限 不再落奖金或倍数
					break; 

				roll = JRandFrom(0, 99); // 随机一次
				if (roll < 55) // 0~54 为空白
					continue; // 本格不落图标
				if (roll >= 78 && roll < 96) // 彩金档不在这里随机出 当作空白
					continue; 
				landed = 1; // 本转有新图标
				locked[i] = 1; // 落下后锁定
				++prizeNum; // 奖金或倍数占用一格
				roundLock[i] = played; // 千百位：第几轮锁定
				if (roll < 78) // 55~77 为奖金
				{
					kind[i] = MH_PRIZE; // 记成奖金
					tag[i] = 1; // 万位：奖金
					tier[i] = MhFaceTier(); // 抽面值档
					face[i] = (uint16_t)(tier[i] * lineCount); // 分数 = 档位乘线数
				} 
				else // 96~99 为倍数
				{ 
					kind[i] = MH_MULTI; // 记成倍数图标
					tag[i] = 2; // 万位：倍数图标，转换前先记下
					++newMulti; // 本转倍数个数加一
				} 
			} 
		} 

		// 本转出现了倍数
		if (newMulti > 0) 
		{ 
			for (i = 0; i < cells; ++i) // 找可以吃倍数的奖金
			{ 
				if (kind[i] != MH_PRIZE) // 不是奖金
					continue; // 彩金和倍数图标本身不吃这一转
				if (mul[i] == 0) // 这格还没有倍数
					mul[i] = (uint8_t)(1 + newMulti); // 1 个倍数图标就是 2 倍
				else // 已有倍数
					mul[i] = (uint8_t)(mul[i] + newMulti); // 继续累加，不封顶
			} 

			// 处理本转的倍数图标,倍数图标自己变成新奖金
			for (i = 0; i < cells; ++i) 
			{ 
				if (kind[i] != MH_MULTI) // 不是倍数图标 跳过
					continue; 
				kind[i] = MH_PRIZE; // 结算后改成奖金
				mul[i] = 0; // 新奖金还没有倍数
				tier[i] = MhFaceTier(); // 重新抽面值档
				face[i] = (uint16_t)(tier[i] * lineCount); // 分数 = 档位乘线数，tag 仍是 2
			} 
		}

		if (landed) // 本转有新图标落下,剩余次数回到 3
			spins = 3; // 

		landed = 1; // 借用这个标记检查是否全部锁定
		for (i = 0; i < cells; ++i) // 扫描整盘
		{ // 找还没锁定的格子
			if (!locked[i]) // 还有空位
				landed = 0; // 盘面未满
		} // 满盘检查完
		if (landed) // 15 格都已锁定
			break; // 提前结束
	} 

	//// 汇总并写出格子编码
	for (i = 0; i < cells; ++i) 
	{ // 处理一个已锁定格
		uint32_t score; // 该格真实奖金分数
		if (!locked[i] || tag[i] == 0) // 空格
			continue; // 保持 BonusData 为 0
		if (tag[i] != 3) // 奖金和倍数图标才计分
		{ // 彩金金额不进 nBonusBet
			score = face[i]; // 先取档位乘线数
			if (mul[i] > 0) // 这格被加过倍数
				score *= mul[i]; // 再乘累计倍数
			info->nBonusBet += score; // 累加奖金总倍数
		} // 彩金金额仍在 JPBetArray
		info->BonusData[i] = (uint16_t)(tag[i] * 10000u + roundLock[i] * 100u + tier[i]); // 30201 = 第 2 轮 Minor
	} 
	info->BlindSymbol = (int8_t)spins; // 记下结束时还剩的次数
}

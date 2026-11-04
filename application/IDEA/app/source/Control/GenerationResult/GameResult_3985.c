#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"

#include <stdlib.h>
#include <string.h>

#define MD_WILD      9 //Wild
#define MD_SCATTER   10 //Scatter
#define MD_BONUS     11 //Bonus
#define MD_TAG_PRIZE 1
#define MD_TAG_JP    3
#define MD_EMPTY_MAX 54
#define MD_PRIZE_MAX 79
#define MD_CHEST_MAX 91
#define MD_CHEST_DEN 10
#define MD_SPIN_CAP  20
#define MD_JP_PLAN   10 /* 彩金计划落在第 1~10 转，对齐中国风 3983 */

static const uint8_t kMdFace[6] = { 1, 2, 3, 5, 8, 10 };
static const uint8_t kMdChestNum[3] = { 1, 5, 10 };

/* 随机抽一档现金奖面值：1/2/3/5/8/10 */
uint8_t MdFaceTier(void)
{
	return kMdFace[JRandFrom(0, 5)];
}

/* 统计盘面指定符号个数 */
uint8_t MdCount(const Matrix_u* mxu, uint8_t symbol, uint8_t cells)
{
	uint8_t n = 0;
	uint8_t i;
	if (mxu == NULL) return 0;
	for (i = 0; i < cells; ++i)
	{
		if (mxu->dataArray[i] == symbol)
			++n;
	}
	return n;
}

/* 判断该格是否禁止被 Wild 扩散覆盖（Wild / Scatter / Bonus） */
uint8_t MdKeep(uint8_t chess)
{
	return chess == MD_WILD || chess == MD_SCATTER || chess == MD_BONUS;
}

/* 将指定格涂成 Wild；越界或 MdKeep 的符号则跳过 */
void MdPaintWild(Matrix_u* dst, int8_t pos)
{
	if (dst == NULL || pos < 0 || pos >= (int8_t)GE_WheelChess3x5Num) return;
	if (MdKeep(dst->dataArray[pos])) return;
	dst->dataArray[pos] = MD_WILD;

}

/* 按原盘 Wild 向十字（上下左右）扩散一格，写入 dst；不覆盖 Scatter/Wild/加局图标 */
void MdSpreadWild(const Matrix_u* src, Matrix_u* dst)
{
	uint8_t i;
	for (i = 0; i < GE_WheelChess3x5Num; ++i)
	{
		uint8_t col;
		if (src->dataArray[i] != MD_WILD)
			continue;
		col = (uint8_t)(i % COL_MAX);
		MdPaintWild(dst, (int8_t)i - (int8_t)COL_MAX);
		MdPaintWild(dst, (int8_t)i + (int8_t)COL_MAX);
		if (col > 0)
			MdPaintWild(dst, (int8_t)i - 1);
		if (col + 1 < COL_MAX)
			MdPaintWild(dst, (int8_t)i + 1);
	}
}

/* 统计宝藏盘尚未锁定的空格数 */
uint8_t MdEmpty(const uint8_t* locked, uint8_t cells)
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

/* 在未锁定空格中随机选一格；found=1 表示选中，返回下标 */
uint8_t MdPickEmpty(const uint8_t* locked, uint8_t cells, uint8_t* found)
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

/* 统计尚未落下的彩金枚数 */
uint8_t MdJpLeft(const uint8_t* jpUsed, uint8_t jpCount)
{
	uint8_t n = 0;
	uint8_t k;
	for (k = 0; k < jpCount; ++k)
	{
		if (!jpUsed[k])
			++n;
	}
	return n;
}

/* 锁定一格现金奖：随机档位，面值=档位×线数，记入锁定轮次 */
void MdLockPrize(uint8_t pos, uint8_t played, uint8_t* locked, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t* roundLock, uint8_t lineCount)
{
	uint8_t faceTier = MdFaceTier();
	locked[pos] = 1;
	tag[pos] = MD_TAG_PRIZE;
	tier[pos] = faceTier;
	cash[pos] = 1;
	roundLock[pos] = played;
	face[pos] = (uint16_t)((uint32_t)faceTier * lineCount);
}

/* 锁定一格彩金：写入类型与轮次；金额一般走 JPBetArray，face/payCash 按调用方传入 */
void MdLockJp(uint8_t pos, uint8_t played, uint8_t jpType, uint16_t jpFace, uint8_t payCash, uint8_t* locked, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t* roundLock)
{
	locked[pos] = 1;
	tag[pos] = MD_TAG_JP;
	tier[pos] = jpType;
	face[pos] = jpFace;
	cash[pos] = payCash;
	roundLock[pos] = played;
}

/* 一次宝箱压进一个 int32：
   [7:0] round  [11:8] chestPos  [13:12] addIdx  [15:14] cnt
   [19:16] t0  [23:20] t1  [27:24] t2   空目标为 15 */
static uint32_t MdPackChestEvt(uint8_t round, uint8_t chestPos, uint8_t addIdx, uint8_t cnt, uint8_t t0, uint8_t t1, uint8_t t2)
{
	if (cnt < 1) t0 = 15;
	if (cnt < 2) t1 = 15;
	if (cnt < 3) t2 = 15;
	return ((uint32_t)round)
		| ((uint32_t)(chestPos & 15u) << 8)
		| ((uint32_t)(addIdx & 3u) << 12)
		| ((uint32_t)(cnt & 3u) << 14)
		| ((uint32_t)(t0 & 15u) << 16)
		| ((uint32_t)(t1 & 15u) << 20)
		| ((uint32_t)(t2 & 15u) << 24);
}

static void MdPushChest(RoundInfo_t* info, uint8_t round, uint8_t chestPos, uint8_t addIdx, uint8_t cnt, uint8_t t0, uint8_t t1, uint8_t t2)
{
	if (info == NULL || info->nChestEvt >= GE_ChestEvtMax)
		return;
	info->ChestEvt[info->nChestEvt++] = MdPackChestEvt(round, chestPos, addIdx, cnt, t0, t1, t2);
}

/* 宝箱：先给随机 1~3 个不重复现金奖加固定档面值，再兑付并清空所在列现金奖（宝箱本身不锁定） */
void MdChest(uint8_t pos, uint8_t played, RoundInfo_t* info, uint8_t* locked, uint16_t* face, uint8_t* tag, uint8_t* cash, uint8_t cells, uint8_t lineCount, uint32_t* paidNow)
{
	uint8_t prizes[GE_WheelChessMaxNum];	// 当前盘上可被加值的现金奖下标池
	uint8_t n = 0;							// 池中现金奖个数
	uint8_t give = 0;						// 本宝箱要发放加值的格数（1~3）
	uint8_t got = 0;						// 实际加到的格数
	uint8_t i;								// 格子扫描下标
	uint8_t col;							// 宝箱所在列
	uint8_t addIdx;							// 加值档下标 0/1/2
	uint8_t t0 = 15;						// 被加值的格子，15 表示没有
	uint8_t t1 = 15;
	uint8_t t2 = 15;
	uint16_t add;							// 统一加值：约总押 0.1 / 0.5 / 1 倍

	for (i = 0; i < cells; ++i)				// 收集所有已锁定的现金奖
	{
		if (locked[i] && tag[i] == MD_TAG_PRIZE) // 彩金格不参与加值
			prizes[n++] = i;				// 记入候选池
	}
	addIdx = (uint8_t)JRandFrom(0, 2);		// 0→1，1→5，2→10
	add = (uint16_t)(((uint32_t)lineCount * kMdChestNum[addIdx]) / MD_CHEST_DEN); // 线数 × 档 / 10
	if (n > 0)								// 盘上至少有一个现金奖才发放
	{
		give = 1;							// 默认至少发 1 格
		if (n > 1)							// 多于 1 个时可发到 min(3,n) 格
			give = (uint8_t)JRandFrom(1, n >= 3 ? 3 : n); // 随机 1~3，且不超过现有个数
	}
	while (give > 0 && n > 0)				// 不重复地发给 give 个现金奖
	{
		uint8_t pick = (uint8_t)JRandFrom(0, (uint32_t)n - 1); // 在剩余池中随机抽一个
		uint8_t cell = prizes[pick];		// 抽中的格子
		uint32_t sum = (uint32_t)face[cell] + add; // 原面值加上本档加值
		if (sum > 60000u)					// 防止 uint16 溢出
			sum = 60000u;
		face[cell] = (uint16_t)sum;			// 写回加值后面值
		if (got == 0) t0 = cell;			// 记下第 1 个目标
		else if (got == 1) t1 = cell;
		else if (got == 2) t2 = cell;
		++got;
		prizes[pick] = prizes[n - 1];		// 用末尾填坑，保证同一格不再抽到
		--n;								// 池缩小
		--give;								// 还剩几次发放
	}
	MdPushChest(info, played, pos, addIdx, got > 3 ? 3 : got, t0, t1, t2); // 记一条压缩事件给前端

	col = (uint8_t)(pos % COL_MAX);			// 宝箱落点所在列（0~4）
	for (i = 0; i < cells; ++i)				// 立刻兑付并清空该列现金奖
	{
		if ((i % COL_MAX) != col)			// 不是宝箱所在列
			continue;
		if (!locked[i] || tag[i] != MD_TAG_PRIZE) // 只处理该列锁定的现金奖，彩金不动
			continue;
		if (cash[i])						// 可兑付则累进中途已付
			*paidNow += face[i];
		locked[i] = 0;						// 解锁，格子变回空白
		face[i] = 0;						// 清面值
		tag[i] = 0;							// 清类型
		cash[i] = 0;						// 清兑付标记
	}
}

void GameResult_3985_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3985_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3985_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
#ifdef _DebugControlMode
	if (info == NULL || inst == NULL || mxu == NULL || matrixBet == NULL || idVec == NULL) return;

	int32_t i;
	uint8_t want;
	uint8_t need;
	uint8_t have;
	uint8_t add;
	want = gDebugControlMode.resType;
	if (want != RT_Jackpot)
	{
		GameResult_DebugClearJp(info);
	}

	switch (want)
	{
	case RT_Win:
	{
		for (i = 0; i < DEBUG_WINLOSE_MAX_TRY; ++i)
		{
			RoundInfo_t_ResetexceptJp(info);
			GameResult_DebugClearJp(info);
			Matrix_u_reset(mxu);
			NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
			*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
			if (mxu->resultType == want)
			{
				return;
			}
		}
		GenerationResult_GenerateLose(inst, mxu, idVec, gameId);
		*matrixBet = 0;
	}
	break;
	case RT_Lose:
	{
		for (i = 0; i < DEBUG_WINLOSE_MAX_TRY; ++i)
		{
			RoundInfo_t_ResetexceptJp(info);
			GameResult_DebugClearJp(info);
			Matrix_u_reset(mxu);
			NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
			*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
			if (mxu->resultType == want)
			{
				return;
			}
		}
		GenerationResult_GenerateLose(inst, mxu, idVec, gameId);
		*matrixBet = 0;
	}
	break;
	case RT_FreeWin:
	{
		Matrix_u_reset(mxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
		need = JRandFrom(3,5);
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, MD_SCATTER);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertSymbolEx(mxu, inst->gameConfig, MD_SCATTER, add, 1);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		GenerationResult_GenerateFree(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_BonusWin:
	{
		Matrix_u_reset(mxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
		need = JRandFrom(4, 6);
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, MD_BONUS);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertSymbolEx(mxu, inst->gameConfig, MD_BONUS, add, 1);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		GenerationResult_GenerateBonus(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_Jackpot:
	{
		Matrix_u_reset(mxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
		need == JRandFrom(4, 6);
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, MD_BONUS);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertSymbolEx(mxu, inst->gameConfig, MD_BONUS, add, 1);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		GenerationResult_GenerateJackpot(info, betVal, inst, mxu, gameId);
	}
	break;
	}
#endif
}

void GameResult_3985_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	uint8_t index;					// 当前生成到第几局免费
	uint8_t scatterCount;			// 触发盘上的 Scatter（符号 10）个数
	uint8_t level;					// 免费档位：0/1/2 对应 3/4/5 个 Scatter
	uint8_t cells;					// 参与计数的格子数
	uint16_t idVec[GE_MaxIDNum];	// 本局中奖线 ID

	cells = inst->gameConfig.header.wheelChessNum; // 配置盘面格数，美杜莎为 15
	scatterCount = MdCount(freeMxu, inst->gameConfig.header.Scatter, cells); // 统计触发盘符号 10
	level = 0;						// 不足 3 个时仍走 3 个 Scatter 的档位
	if (scatterCount >= 3)			// 3 个及以上才按个数升档
	{
		level = (uint8_t)(scatterCount - 3); // 3→0，4→1，5→2
		if (level > 2)				// 超过 5 个仍按 5 个档
			level = 2;
	}
	info->nFreeNum = GET_FREE_TIME(inst->gameConfig.header.id, level); // 查表：8 / 10 / 12 次
	info->nFreeBet = 0;				// 免费总倍数从 0 累加
	index = 0;						// 从第 0 局开始生成

	while (index < info->nFreeNum)	// 局中 +1/+2 会增大 nFreeNum，循环跟着变长
	{
		Matrix_u mxu;				// 本局原始转轴结果
		Matrix_u tempmxu;			// Wild 扩散后的结算盘
		uint8_t add=0;				// 本局单个加次
		uint8_t totaladd=0;			// 本局单个总加次
		uint8_t col;				// 中奖线写入下标
		int32_t win;				// 本局线奖倍数

		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount); // 按免费转轴出盘，含 +1/+2
		Matrix_u_copy(&tempmxu, &mxu); // 结算盘先复制原盘

		if (info->nFreeNum < GE_MaxFreeNum)
		{
			//先加次数
			memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum);
			for (uint8_t i = 0; i < cells; ++i)
			{
				if (Matrix_u_getIntData(&tempmxu, inst->gameConfig, i) == MD_SCATTER)
				{
					uint16_t randNum = JRandFrom(0, 10000);
					if (randNum > 9500)
						add = 2;
					else if (randNum > 8000)
						add = 1;
					else
						add = 0;

					info->WildPosArray[index][i] = add;
					totaladd += add;
				}
			}
		}
		else
		{
			memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum);
			totaladd = 0;
		}
		

		if (totaladd + info->nFreeNum>GE_MaxFreeNum)
		{
			memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum);
			totaladd = 0;
		}
		info->nFreeNum = info->nFreeNum + totaladd;


		//上下左右扩散wild
		MdSpreadWild(&mxu, &tempmxu); 

		//算分
		win = (int32_t)computeLineWins_Defaults(&tempmxu, idVec, &inst->gameConfig, gameId); // 用扩散后的盘算线奖
		info->FreeBetArray[index] = (uint32_t)win; // 记下本局赢分
		info->nFreeBet += (uint32_t)win; // 累加免费总倍数
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index])); // 清空本局中奖线
		for (col = 0; col < tempmxu.idVecSize && col < GE_MaxIDNum; ++col) // 拷贝有效中奖线
			info->FreeIDVec[index][col] = idVec[col];
		Matrix_u_copy(&info->pFreeMxu[index], &mxu); // 存原盘
	
		++index;				
	}
}

void GameResult_3985_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	uint8_t locked[GE_WheelChessMaxNum];	// 格子是否已锁定
	uint16_t face[GE_WheelChessMaxNum];		// 现金奖面值（档位×线数，可被宝箱加值）
	uint8_t tag[GE_WheelChessMaxNum];		// 格子类型：0 空，1 现金奖
	uint8_t tier[GE_WheelChessMaxNum];		// 面值档位 1/2/3/5/8/10
	uint8_t cash[GE_WheelChessMaxNum];		// 是否计入 nBonusBet（现金奖为 1）
	uint8_t roundLock[GE_WheelChessMaxNum];	// 锁定轮次，触发盘为 0
	uint8_t i;								// 格子下标
	uint8_t spins;							// 剩余重转次数
	uint8_t played;							// 已转次数
	uint8_t lineCount;						// 线数，用来换算面值
	uint8_t cells;							// 盘面格数
	uint32_t paidNow;						// 宝箱中途已兑付的金额


	lineCount = inst->gameConfig.header.lineCount; // 取线数，美杜莎为 25
	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格数，一般为 15

	memset(locked, 0, sizeof(locked));		// 清空锁定
	memset(face, 0, sizeof(face));			// 清空面值
	memset(tag, 0, sizeof(tag));			// 清空类型
	memset(tier, 0, sizeof(tier));			// 清空档位
	memset(cash, 0, sizeof(cash));			// 清空兑付标记
	memset(roundLock, 0, sizeof(roundLock)); // 清空锁定轮次
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 清空对外格子编码
	info->nChestEvt = 0;					// 清空宝箱事件
	info->nBonusBet = 0;					// 宝藏总倍数清零
	paidNow = 0;							// 中途兑付从 0 起

		// 扫描触发盘
	for (i = 0; i < cells; ++i)			
	{
		if (bonusMxu->dataArray[i] != inst->gameConfig.header.Bonus) // 不是奖金图标
			continue;						
		MdLockPrize(i, 0, locked, face, tag, tier, cash, roundLock, lineCount); // 触发格立刻锁成现金奖，轮次记 0
	}

	spins = 3;								// 初始 3 次重转
	played = 0;								// 还没开始转
	while (spins > 0)						// 次数用完才停；超过上限后只空转
	{
		uint8_t landed = 0;					// 本转是否出现奖金/宝箱（均重置次数）
		uint8_t chest = 0;					// 本转是否已经出过宝箱

		++played;							// 当前是第几次重转
		--spins;							// 消耗一次
		if (MdEmpty(locked, cells) == 0)	// 已无空格
			break;							// 提前结束
		if (played > MD_SPIN_CAP)			// 超过 MD_SPIN_CAP 次只扣次数，不再落子
			continue;

		for (i = 0; i < cells; ++i)			// 每个空格各自掷一次
		{
			uint32_t roll;					// 本格随机数 0~99
			if (locked[i])					// 已锁定不再重转
				continue;
			roll = JRandFrom(0, 99);		// 掷一次
			if (roll <= MD_EMPTY_MAX)		// 0~54：空
				continue;
			if (roll <= MD_PRIZE_MAX)		// 55~79：现金奖
			{
				MdLockPrize(i, played, locked, face, tag, tier, cash, roundLock, lineCount); // 锁成本转现金奖
				landed = 1;					// 本转有新图标，后面要重置次数
				continue;
			}
			if (roll <= MD_CHEST_MAX)		// 80~91：宝箱，一转只出一次
			{
				if (chest)					// 本转已有宝箱，后面的当空
					continue;
				chest = 1;
				MdChest(i, played, info, locked, face, tag, cash, cells, lineCount, &paidNow); // 给现金奖加值并兑付本列
				landed = 1;					// 宝箱也重置剩余次数为 3
				continue;
			}
			/* 92~99：当作空，彩金只走 GenJackpot */
		}

		if (landed)							// 本转落过现金奖或宝箱
			spins = 3;						// 剩余次数回到 3
		if (MdEmpty(locked, cells) == 0)	// 盘面已满
			break;
	}

	info->nBonusBet = paidNow;				// 先带上宝箱中途兑付
	for (i = 0; i < cells; ++i)				// 汇总仍锁着的格子
	{
		if (!locked[i] || tag[i] == 0)		// 空格跳过
			continue;
		if (cash[i])						// 现金奖面值计入宝藏倍数
			info->nBonusBet += face[i];
		info->BonusData[i] = (uint16_t)(tag[i] * 10000u + roundLock[i] * 100u + tier[i]); // 编码：类型×10000+轮次×100+档位
	}
	info->BlindSymbol = (int8_t)spins;		// 回传结束时剩余次数
}

void GameResult_3985_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	uint8_t locked[GE_WheelChessMaxNum];	// 格子是否已锁定
	uint16_t face[GE_WheelChessMaxNum];		// 现金奖面值；彩金格为 0（金额在 JPBetArray）
	uint8_t tag[GE_WheelChessMaxNum];		// 1 现金奖，3 彩金
	uint8_t tier[GE_WheelChessMaxNum];		// 现金档位，或彩金类型 Major/Minor/Mini
	uint8_t cash[GE_WheelChessMaxNum];		// 是否计入 nBonusBet；真彩金为 0
	uint8_t roundLock[GE_WheelChessMaxNum];	// 锁定轮次，触发盘为 0
	uint8_t jpType[GAME_Local_JP_MAX];		// 待落彩金类型，顺序与 JPTypeArray 一致
	uint8_t jpRound[GAME_Local_JP_MAX];		// 计划落在第几转
	uint8_t jpUsed[GAME_Local_JP_MAX];		// 该枚彩金是否已落下
	uint8_t jpCount;						// 本局必须落下的彩金个数
	uint8_t prizeCap;						// 现金奖最多占多少格（给彩金留空）
	uint8_t prizeNum;						// 当前已占用的现金奖格数
	uint8_t i;								// 格子下标
	uint8_t k;								// 彩金下标
	uint8_t spins;							// 剩余重转次数
	uint8_t played;							// 已转次数
	uint8_t lineCount;						// 线数
	uint8_t cells;							// 盘面格数
	uint32_t paidNow;						// 宝箱中途已兑付金额

	(void)betVal;							// 彩金金额已在 JPBetArray
	(void)gameId;							// 本函数不按 gameId 分支
	if (info == NULL || inst == NULL || jackpotMxu == NULL) return; // 参数无效直接返回

	lineCount = inst->gameConfig.header.lineCount; // 取线数
	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格数
	if (cells > GE_WheelChessMaxNum)		// 超过存储上限则截断
		cells = GE_WheelChessMaxNum;

	memset(locked, 0, sizeof(locked));		// 清空锁定
	memset(face, 0, sizeof(face));			// 清空面值
	memset(tag, 0, sizeof(tag));			// 清空类型
	memset(tier, 0, sizeof(tier));			// 清空档位/彩金类型
	memset(cash, 0, sizeof(cash));			// 清空兑付标记
	memset(roundLock, 0, sizeof(roundLock)); // 清空锁定轮次
	memset(jpUsed, 0, sizeof(jpUsed));		// 彩金均未落下
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 清空对外格子编码
	info->nChestEvt = 0;					// 清空宝箱事件
	info->nBonusBet = 0;					// 宝藏总倍数清零（不含彩金金额）
	paidNow = 0;							// 中途兑付从 0 起

	jpCount = info->nJPCount;				// 与主流程判定的彩金个数对齐
	if (jpCount > GAME_Local_JP_MAX)		// 不超过本地彩金数组容量
		jpCount = GAME_Local_JP_MAX;
	if (jpCount > cells)					// 彩金个数不能超过盘面
		jpCount = cells;
	prizeCap = (uint8_t)(cells - jpCount);	// 现金奖最多占 cells-jpCount 格
	prizeNum = 0;							// 尚未占用

	for (i = 0; i < jpCount; ++i)			// 为每枚彩金排程
	{
		jpType[i] = info->JPTypeArray[i];	// 记下类型，顺序不能打乱
		jpRound[i] = (uint8_t)JRandFrom(1, MD_JP_PLAN); // 随机落在第 1~10 转
		jpUsed[i] = 0;						// 还没落下
	}

	for (i = 0; i < cells; ++i)				// 扫描触发盘带入奖金
	{
		if (jackpotMxu->dataArray[i] != inst->gameConfig.header.Bonus) // 不是奖金图标
			continue;
		if (prizeNum >= prizeCap)			// 已达现金奖上限，空位留给彩金
			continue;
		MdLockPrize(i, 0, locked, face, tag, tier, cash, roundLock, lineCount); // 触发格锁成现金奖
		++prizeNum;							// 占用一格现金奖
	}

	spins = 3;								// 初始 3 次重转
	played = 0;								// 还没开始转
	while (spins > 0)						// 次数用完才停；超过上限后只空转
	{
		uint8_t landed = 0;					// 本转是否出现奖金/彩金/宝箱（均重置次数）
		uint8_t chest = 0;					// 本转是否已经出过宝箱
		uint8_t jpLeft;						// 尚未落下的彩金个数
		uint8_t empty;						// 当前空格数
		uint8_t forceAll;					// 本转是否强制出完剩余彩金

		++played;							// 当前是第几次重转
		--spins;							// 消耗一次
		if (MdEmpty(locked, cells) == 0)	// 已无空格
			break;
		if (played > MD_SPIN_CAP)			// 超过 40 次只扣次数，不再落彩金/奖金/宝箱
			continue;

		jpLeft = MdJpLeft(jpUsed, jpCount);	// 统计未落彩金
		empty = MdEmpty(locked, cells);		// 统计空格
		forceAll = (played >= MD_JP_PLAN || spins == 0 || (jpLeft > 0 && empty <= jpLeft)) ? 1 : 0; // 第 10 转、次数用尽或空格不够时必须出完

		for (k = 0; k < jpCount; ++k)		// 本转先落彩金
		{
			uint8_t found = 0;				// 是否找到空格
			uint8_t pos;					// 落到的格子
			if (jpUsed[k])					// 已经落下
				continue;
			if (!forceAll && jpRound[k] != played) // 未到计划轮次且非强制
				continue;
			pos = MdPickEmpty(locked, cells, &found); // 随机选空格
			if (!found)						// 没有空格
				break;
			MdLockJp(pos, played, jpType[k], 0, 0, locked, face, tag, tier, cash, roundLock); // 锁成彩金格，金额不进 face
			jpUsed[k] = 1;					// 标记已落
			landed = 1;						// 本转有新图标
		}

		for (i = 0; i < cells; ++i)			// 再掷现金奖和宝箱
		{
			uint32_t roll;					// 本格随机数 0~99
			jpLeft = MdJpLeft(jpUsed, jpCount); // 重算剩余彩金
			empty = MdEmpty(locked, cells);	// 重算空格
			if (locked[i])					// 已锁定跳过
				continue;
			if (empty <= jpLeft)			// 空格只够留给彩金
				break;						// 不再落奖金/宝箱
			if (prizeNum >= prizeCap)		// 现金奖已达上限
				break;

			roll = JRandFrom(0, 99);		// 掷一次
			if (roll <= MD_EMPTY_MAX)		// 0~54：空
				continue;
			if (roll <= MD_PRIZE_MAX)		// 55~79：现金奖
			{
				MdLockPrize(i, played, locked, face, tag, tier, cash, roundLock, lineCount); // 锁现金奖
				++prizeNum;					// 占用一格
				landed = 1;					// 本转有新图标
				continue;
			}
			if (roll <= MD_CHEST_MAX)		// 80~91：宝箱，一转只出一次
			{
				if (chest)					// 本转已有宝箱，后面的当空
					continue;
				chest = 1;
				MdChest(i, played, info, locked, face, tag, cash, cells, lineCount, &paidNow); // 加值并兑付本列现金奖
				prizeNum = 0;				// 清列后重数现金奖占用
				for (k = 0; k < cells; ++k)
				{
					if (locked[k] && tag[k] == MD_TAG_PRIZE) // 仍锁着的现金奖
						++prizeNum;
				}
				landed = 1;					// 宝箱也重置剩余次数为 3
				continue;
			}
			/* 92~99：不当随机彩金，彩金只按 jpRound 落下 */
		}

		if (landed)							// 本转落过现金奖、彩金或宝箱
			spins = 3;						// 剩余次数回到 3
		if (MdEmpty(locked, cells) == 0)	// 盘面已满
			break;
	}

	for (k = 0; k < jpCount; ++k)			// 收尾：未落完的彩金强制塞进空格
	{
		uint8_t found = 0;					// 是否找到空格
		uint8_t pos;						// 落到的格子
		if (jpUsed[k])						// 已经落下
			continue;
		pos = MdPickEmpty(locked, cells, &found); // 随机选空格
		if (!found)							// 没有空格则放弃剩余
			break;
		MdLockJp(pos, played > 0 ? played : 1, jpType[k], 0, 0, locked, face, tag, tier, cash, roundLock); // 强制落下
		jpUsed[k] = 1;						// 标记已落
	}

	info->nBonusBet = paidNow;				// 先带上宝箱中途兑付
	for (i = 0; i < cells; ++i)				// 汇总仍锁着的格子
	{
		if (!locked[i] || tag[i] == 0)		// 空格跳过
			continue;
		if (cash[i])						// 仅现金奖计入宝藏倍数
			info->nBonusBet += face[i];
		info->BonusData[i] = (uint16_t)(tag[i] * 10000u + roundLock[i] * 100u + tier[i]); // 编码：类型×10000+轮次×100+档位/彩金类型
	}
	info->BlindSymbol = (int8_t)spins;		// 回传结束时剩余次数
}

void GameResult_3985_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
{
	uint8_t i;

	if (pRes == NULL || info == NULL || Mxu == NULL || idVec == NULL)
		return;
	pRes->resType = resType;				// 结果类型
	Matrix_u_copy(&pRes->matrix, Mxu);		// 触发盘
	for (i = 0; i < Mxu->idVecSize && i < GE_MaxIDNum; ++i)
		pRes->IDVec[i] = idVec[i];			// 触发局中奖线

	if (resType == RT_FreeWin)
	{
		pRes->nTotalFreeBet = info->nFreeBet;	// 免费总倍数
		pRes->nTotalFreeTime = info->nFreeNum;	// 免费总次数，含局中加次
		pRes->matrix.idVecSize = Mxu->idVecSize;
		for (i = 0; i < GE_MaxFreeNum; ++i)
			pRes->FreeBetArray[i] = info->FreeBetArray[i];
	}
	else if (resType == RT_BonusWin )
	{
		pRes->nBonusBet = info->nBonusBet;		// 宝藏现金倍数
		pRes->nBonusType = info->nBonusType;
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol; // 结束时剩余次数
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i];
		pRes->nChestEvt = info->nChestEvt;
		for (i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];
		pRes->matrix.idVecSize = Mxu->idVecSize;
	
	}
	else if ( resType == RT_Jackpot)
	{
		pRes->nBonusBet = info->nBonusBet;		// 宝藏现金倍数
		pRes->nBonusType = info->nBonusType;
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol; // 结束时剩余次数
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i];
		pRes->nChestEvt = info->nChestEvt;
		for (i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];
		pRes->matrix.idVecSize = Mxu->idVecSize;
		if (resType == RT_Jackpot)
		{
			pRes->nJPCount = info->nJPCount;
			for (i = 0; i < GAME_Local_JP_MAX; ++i)
			{
				pRes->JPBetArray[i] = info->JPBetArray[i];
				pRes->JPTypeArray[i] = info->JPTypeArray[i];
			}
			pRes->nTotalJackpotBet = info->nTotalJackpotBet;
		}
	}
}

void GameResult_3985_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
{
	uint8_t i;
	uint8_t lineNum = 0;

	if (pRes == NULL || info == NULL)
		return;
	if (freeIdx < 0 || freeIdx >= GE_MaxFreeNum)
		return;
	OutResult_reset(pRes);
	pRes->resType = (info->FreeBetArray[freeIdx] > 0) ? RT_Win : RT_Lose;
	Matrix_u_copy(&pRes->matrix, &info->pFreeMxu[freeIdx]); // 原盘，不含扩散
	pRes->nMatrixBet = info->FreeBetArray[freeIdx];
	for (i = 0; i < GE_MaxIDNum; ++i)
	{
		pRes->IDVec[i] = info->FreeIDVec[freeIdx][i];
		if (pRes->IDVec[i] != 0)
			lineNum = (uint8_t)(i + 1);		// 线号从前往后紧挨着放，最后一条非 0 即条数
	}
	pRes->matrix.idVecSize = lineNum;		// 嵌入式按这个长度发线号
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray));
}

int8_t* OutResToJson_3985(OutResult_t* outRes, GameInstance_t* inst)
{
	char* strRes;
	size_t used = 0;
	int8_t* idVecStr = NULL;
	int8_t* matrixStr = NULL;
	int8_t cells;

	if (outRes == NULL || inst == NULL)
		return NULL;
	strRes = (char*)malloc(2048);
	if (strRes == NULL)
		return NULL;
	cells = (int8_t)inst->gameConfig.header.wheelChessNum; // 美杜莎 15 格
	strRes[0] = '\0';
	append_format(strRes, 2048, &used, "{");
	append_format(strRes, 2048, &used, "\"OpenType\":%d,", outRes->openType);
	append_format(strRes, 2048, &used, "\"ResultType\":%d,", outRes->resType);

	idVecStr = ArrayU16ToString(outRes->IDVec, GE_MaxIDNum, 0);
	append_format(strRes, 2048, &used, "\"IDVec\":%s,", idVecStr ? (const char*)idVecStr : "[]");
	matrixStr = ByteArrayToString(outRes->matrix.dataArray, cells);
	append_format(strRes, 2048, &used, "\"Matrix\":%s,", matrixStr ? (const char*)matrixStr : "[]");

	if (outRes->resType == RT_FreeWin)
	{
		int8_t* freeBetStr;
		append_format(strRes, 2048, &used, "\"TotalFreeBet\":%d,", outRes->nTotalFreeBet);
		append_format(strRes, 2048, &used, "\"TotalFreeTime\":%d,", outRes->nTotalFreeTime);
		freeBetStr = ArrayToString((int32_t*)outRes->FreeBetArray, outRes->nTotalFreeTime, 1);
		append_format(strRes, 2048, &used, "\"FreeBetArray\":%s,", freeBetStr ? (const char*)freeBetStr : "[]");
		free(freeBetStr);
	}
	if (outRes->openType == OT_Give)
	{
	}
	if (outRes->resType == RT_BonusWin )
	{
		int8_t* bonusStr;
		int8_t* chestStr;
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		bonusStr = ArrayU16ToString(outRes->BonusData, cells, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
		chestStr = ArrayToString((int32_t*)outRes->ChestEvt, outRes->nChestEvt, 1);
		append_format(strRes, 2048, &used, "\"ChestEvt\":%s,", chestStr ? (const char*)chestStr : "[]");
		free(chestStr);
	}

	if ( outRes->resType == RT_Jackpot)
	{
		int8_t* bonusStr;
		int8_t* chestStr;
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		bonusStr = ArrayU16ToString(outRes->BonusData, cells, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
		chestStr = ArrayToString((int32_t*)outRes->ChestEvt, outRes->nChestEvt, 1);
		append_format(strRes, 2048, &used, "\"ChestEvt\":%s,", chestStr ? (const char*)chestStr : "[]");
		free(chestStr);
		int8_t* jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);
		int8_t* jpBetStr = ArrayToString((int32_t*)outRes->JPBetArray, outRes->nJPCount, 1);
		append_format(strRes, 2048, &used, "\"JPCount\":%d,", outRes->nJPCount);
		append_format(strRes, 2048, &used, "\"JPTypeArray\":%s,", jpTypeStr ? (const char*)jpTypeStr : "[]");
		append_format(strRes, 2048, &used, "\"JPBetArray\":%s,", jpBetStr ? (const char*)jpBetStr : "[]");
		append_format(strRes, 2048, &used, "\"TotalJackpotBet\":%d,", outRes->nTotalJackpotBet);
		free(jpTypeStr);
		free(jpBetStr);
	}
	append_format(strRes, 2048, &used, "\"TotalBet\":%d", outRes->nMatrixBet);
	append_format(strRes, 2048, &used, "}");
	free(idVecStr);
	free(matrixStr);
	return (int8_t*)strRes;
}

void OutResToSenv_3985(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	int32_t pos = 0;
	int32_t i;
	uint8_t cells;

	if (outRes == NULL || inst == NULL || res == NULL)
		return;
	cells = inst->gameConfig.header.wheelChessNum;
	res[pos++] = (int32_t)gameId;
	res[pos++] = (int32_t)outRes->openType;
	res[pos++] = (int32_t)outRes->resType;
	res[pos++] = outRes->matrix.idVecSize;	// 中奖线条数
	res[pos++] = outRes->nMatrixBet;
	res[pos++] = cells;
	for (i = 0; i < outRes->matrix.idVecSize && i < GE_MaxIDNum; ++i)
		res[pos++] = outRes->IDVec[i];
	for (i = 0; i < cells && i < GE_WheelChessMaxNum; ++i)
		res[pos++] = outRes->matrix.dataArray[i];

	if (outRes->resType == RT_FreeWin)
	{
		res[pos++] = outRes->nTotalFreeTime;
		res[pos++] = outRes->nTotalFreeBet;
		for (i = 0; i < outRes->nTotalFreeTime && i < GE_MaxFreeNum; ++i)
			res[pos++] = outRes->FreeBetArray[i];
	}
	if (outRes->openType == OT_Give)
	{
	
	}
	if (outRes->resType == RT_BonusWin)
	{
		res[pos++] = outRes->nBonusBet;
		for (i = 0; i < cells && i < GE_BonusDataMaxNum; ++i)
			res[pos++] = outRes->BonusData[i];
		res[pos++] = outRes->nChestEvt;
		for (i = 0; i < outRes->nChestEvt && i < GE_ChestEvtMax; ++i)
			res[pos++] = (int32_t)outRes->ChestEvt[i];
	}

	if (outRes->resType == RT_Jackpot)
	{
		res[pos++] = outRes->nBonusBet;
		for (i = 0; i < cells && i < GE_BonusDataMaxNum; ++i)
			res[pos++] = outRes->BonusData[i];
		res[pos++] = outRes->nChestEvt;
		for (i = 0; i < outRes->nChestEvt && i < GE_ChestEvtMax; ++i)
			res[pos++] = (int32_t)outRes->ChestEvt[i];
		if (outRes->resType == RT_Jackpot)
		{
			res[pos++] = outRes->nJPCount;
			for (i = 0; i < GAME_Local_JP_MAX; ++i)
				res[pos++] = outRes->JPTypeArray[i];
			for (i = 0; i < GAME_Local_JP_MAX; ++i)
				res[pos++] = outRes->JPBetArray[i];
			res[pos++] = outRes->nTotalJackpotBet;
		}
	}
}

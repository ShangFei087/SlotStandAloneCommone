#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"
#include <string.h>

#define CS_WILD   8

/* 奖金档位 1/2/3/5/8/10。BonusData：万位 1 奖金、3 彩金，千百位是第几次点选，十个位是档位或彩金类型。 */
static uint8_t CsFaceTier(void)
{
	static const uint8_t face[6] = { 1, 2, 3, 5, 8, 10 };
	return face[JRandFrom(0, 5)];
}

static void CsExpandFromTop(Matrix_u* mxu)
{
	uint8_t col;
	uint8_t row;
	for (col = 0; col < COL_MAX; ++col)
	{
		if (mxu->dataArray[col] != CS_WILD)
			continue;
		for (row = 1; row < 3; ++row)
			mxu->dataArray[row * COL_MAX + col] = CS_WILD;
	}
}

void GameResult_3992_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3992_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3992_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
#ifdef _DebugControlMode
	if (inst == NULL) return;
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
		need = JRandFrom(3, 5);
		uint8_t freeSymbol = inst->gameConfig.header.Scatter;
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, freeSymbol);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertSymbolEx(mxu, inst->gameConfig, freeSymbol, add, 1);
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
		need = JRandFrom(3, 5);
		uint8_t featureSymbol = inst->gameConfig.header.Bonus;
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, featureSymbol);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertSymbolEx(mxu, inst->gameConfig, featureSymbol, add, 1);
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
		need = JRandFrom(3, 5);
		uint8_t featureSymbol = inst->gameConfig.header.Bonus;
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, featureSymbol);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertSymbolEx(mxu, inst->gameConfig, featureSymbol, add, 1);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		GenerationResult_GenerateJackpot(info, betVal, inst, mxu, gameId);
	}
	break;
	}
#endif
}

/* 3/4/5 个 Scatter 给 5/10/20 次免费。扩展 Wild 只认第 1 行，出现后整列变 Wild。 */
void GameResult_3992_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	uint8_t scatterCount = 0; // 触发盘上的 Scatter 个数
	uint8_t index; // 当前免费转下标
	uint8_t i; // 盘面格子或中奖线下标
	uint16_t idVec[GE_MaxIDNum]; // 本转中奖线号

	//统计 Scatter数量
	if (freeMxu != NULL) 
	{
		for (i = 0; i < inst->gameConfig.header.wheelChessNum; ++i) 
		{
			if (freeMxu->dataArray[i] == inst->gameConfig.header.Scatter) 
				++scatterCount; 
		}
	}

	info->nFreeNum = GET_FREE_TIME(inst->gameConfig.header.id, scatterCount - 3); // 3/4/5 个对应 5/10/20 次
	info->nFreeBet = 0; // 免费局总倍数清零

	for (index = 0; index < info->nFreeNum; ++index) // 逐次生成免费转
	{
		Matrix_u mxu; // 本转原始盘面
		Matrix_u tempMxu; // 第 1 行 Wild 向下扩展后的盘面
		int32_t win; // 本转线奖倍数

		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount); // 按免费滚轮随机出盘
		Matrix_u_copy(&tempMxu, &mxu); // 原盘复制到扩展盘
		CsExpandFromTop(&tempMxu); // 第 1 行是 Wild 8 时，下方两格也变成 8
		memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum); // 清空本转 Wild 位置
		for (i = 0; i < inst->gameConfig.header.wheelChessNum; ++i) // 遍历扩展后的盘面
		{
			if (tempMxu.dataArray[i] == CS_WILD) // 该格是 Wild（8）
				info->WildPosArray[index][i] = 1; // 标记 Wild 位置
		}
		win = (int32_t)computeLineWins_Defaults(&tempMxu, idVec, &inst->gameConfig, gameId); // 用扩展后的盘面算线奖
		info->FreeBetArray[index] = (uint32_t)win; // 记录本转倍数
		info->nFreeBet += (uint32_t)win; // 累加免费局总倍数
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index])); // 清空本转中奖线
		for (i = 0; i < tempMxu.idVecSize && i < GE_MaxIDNum; ++i) // 拷贝有效中奖线
			info->FreeIDVec[index][i] = idVec[i]; // 写入中奖线号
		Matrix_u_copy(&info->pFreeMxu[index], &mxu); // 保存扩展前的原始盘面
	}
}

void GameResult_3992_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	uint8_t bonusCount = 0; // 触发盘上的 Bonus 个数
	uint8_t picks; // 可点选次数
	uint8_t i; // 第几次点选
	uint8_t cells; // 盘面格子数
	uint8_t lineCount; // 线数，用来换算奖金

	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格子数
	lineCount = inst->gameConfig.header.lineCount; // 取线数
	for (i = 0; i < cells; ++i) // 遍历触发盘，只用来决定点选次数
	{
		if (bonusMxu->dataArray[i] == inst->gameConfig.header.Bonus)
			++bonusCount; // 累计 Bonus 个数
	}
	if (bonusCount >= 5) // 5 个及以上给 10 次
		picks = 10;
	else if (bonusCount == 4) // 4 个给 8 次
		picks = 8;
	else // 3 个及以下给 6 次
		picks = 6;

	memset(info->BonusData, 0, sizeof(info->BonusData)); // 未点中的次数保持 0
	info->nBonusBet = 0; // 奖金总倍数清零
	info->nBonusType = picks; // 记录点选次数
	info->BlindSymbol = (int8_t)picks; // 盲盒数量与点选次数相同

	for (i = 0; i < picks; ++i) // BonusData[i] 对应该次第几次点选
	{
		uint8_t tier;
		if (JRandFrom(0, 10000) >= 7000)
			continue;
		tier = CsFaceTier(); // 奖金面值档 1/2/3/5/8/10
		info->BonusData[i] = (uint16_t)(10000u + (uint16_t)(i + 1) * 100u + tier); // 10110 = 第 1 次点选，档位 10
		info->nBonusBet += (uint32_t)tier * lineCount; // 累加档位乘线数
	}
}

void GameResult_3992_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	uint8_t bonusCount = 0; // 触发盘上的 Bonus 个数
	uint8_t picks; // 可点选次数
	uint8_t jpPick[GAME_Local_JP_MAX]; // 第 k 个已开彩金落在第几次点选
	uint8_t pickUsed[16]; // 该次点选是否已分配给彩金
	uint8_t jpCount; // 本局已开出的本地彩金个数
	uint8_t i; // 第几次点选
	uint8_t k; // 已开彩金下标
	uint8_t cells; // 盘面格子数
	uint8_t lineCount; // 线数，用来换算普通奖金

	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格子数
	lineCount = inst->gameConfig.header.lineCount; // 取线数
	for (i = 0; i < cells; ++i) // 遍历触发盘，只用来决定点选次数
	{
		if (jackpotMxu->dataArray[i] == inst->gameConfig.header.Bonus) 
			++bonusCount; // 累计 Bonus 个数
	}
	if (bonusCount >= 5) // 5 个及以上给 10 次
		picks = 10;
	else if (bonusCount == 4) // 4 个给 8 次
		picks = 8;
	else // 3 个及以下给 6 次
		picks = 6;

	jpCount = info->nJPCount; // 使用开奖已经决定的彩金个数

	memset(pickUsed, 0, sizeof(pickUsed)); // 点选序号都还没分配给彩金
	for (k = 0; k < jpCount; ++k) // 按开奖顺序给每个彩金抽一个点选序号
	{
		uint8_t guard; // 随机找空序号的尝试次数
		uint8_t slot = 0; // 这次点选的序号
		for (guard = 0; guard < 30; ++guard) // 最多随机 30 次
		{
			slot = (uint8_t)JRandFrom(0, (uint32_t)picks - 1); // 随机一次点选
			if (!pickUsed[slot]) // 这次还没分配
				break;
		}
		if (pickUsed[slot]) // 随机没找到时改成顺序找，保证每个彩金都有序号
		{
			for (slot = 0; slot < picks; ++slot)
			{
				if (!pickUsed[slot])
					break;
			}
		}
		pickUsed[slot] = 1; // 这次点选留给第 k 个彩金
		jpPick[k] = slot; // 保持 JPTypeArray 的顺序
	}

	memset(info->BonusData, 0, sizeof(info->BonusData)); // 未点中的次数保持 0
	info->nBonusBet = 0; // 只累计普通奖金，不含彩金金额
	info->nBonusType = picks; // 记录点选次数
	info->BlindSymbol = (int8_t)picks; // 盲盒数量与点选次数相同

	for (i = 0; i < picks; ++i) // BonusData[i] 是第 i 次点选
	{
		uint8_t jpIndex = 0xFF; // 本次若是彩金，对应 JPTypeArray 的下标
		uint8_t tier;
		for (k = 0; k < jpCount; ++k) // 看这次点选是不是预先留给彩金的
		{
			if (jpPick[k] == i)
				jpIndex = k;
		}
		if (jpIndex != 0xFF) // 这次必须给出已开彩金，金额仍在 JPBetArray
		{
			info->BonusData[i] = (uint16_t)(30000u + (uint16_t)(i + 1) * 100u + info->JPTypeArray[jpIndex]); // 30201 = 第 2 次点选 Minor
			continue;
		}
		if (JRandFrom(0, 10000) >= 7000) // 和奖金相同：70% 给，30% 不给
			continue;
		tier = CsFaceTier(); // 奖金面值档 1/2/3/5/8/10
		info->BonusData[i] = (uint16_t)(10000u + (uint16_t)(i + 1) * 100u + tier); // 10110 = 第 1 次点选，档位 10
		info->nBonusBet += (uint32_t)tier * lineCount; // 累加档位乘线数
	}
}

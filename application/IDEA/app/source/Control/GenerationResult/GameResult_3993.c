#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"
#include <string.h>

#define SYM_BLACK_PANTHER 9  // 黑豹

// 免费局：盘面每个 Wild 随机赋 ×2/×3/×5
void AssignWildMul_3993(Matrix_u* mxu, GameInstance_t* inst, int8_t* wildRow)
{
	const int8_t mulTable[3] = { 2, 3, 5 };
	uint8_t n = inst->gameConfig.header.wheelChessNum;
	memset(wildRow, 0, GE_WheelChessMaxNum);
	for (uint8_t i = 0; i < n; ++i)
	{
		if (mxu->dataArray[i] == inst->gameConfig.header.Wild)
			wildRow[i] = mulTable[JRandFrom(0, 2)];
	}
}

void GameResult_3993_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	// 正常结果生成
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
	// 已是免费 / Bonus / JP：不处理
	if (mxu->resultType == RT_FreeWin ||
		mxu->resultType == RT_BonusWin ||
		mxu->resultType == RT_Jackpot)
		return;
#ifdef _IMHERE
	uint8_t temp[] = { 0,1,10,0,11,1,12,4,2,7,12,8,12,4,1 };
	Matrix_u_setIntData(mxu, inst->gameConfig, temp);
#endif // _IMHERE

	uint8_t pantherCount = Matrix_u_getTypeNum(mxu, inst->gameConfig, 9);
	uint8_t bonusCount = Matrix_u_getTypeNum(mxu, inst->gameConfig, inst->gameConfig.header.Bonus);
	if (pantherCount < 1 || bonusCount < 1 || bonusCount >= 6) return;
	int32_t totalPrize = 0;
	info->BlindSymbol = 1;
	for (uint8_t i = 0; i < inst->gameConfig.header.wheelChessNum; ++i)
	{
		if (Matrix_u_getIntData(mxu, inst->gameConfig, i) == inst->gameConfig.header.Bonus)
		{
			info->BonusData[i] = JRandFrom(10, 25) * inst->gameConfig.header.lineCount;
			totalPrize += info->BonusData[i];
		}
	}

	*matrixBet += totalPrize;
	mxu->resultType = RT_Win;  // 原本是输也改成赢
}

void GameResult_3993_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	// 输局结果生成
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

// 黑豹收集达标后：把指定符号替换为黑豹(9)
void BPReplaceSymbol(Matrix_u* pMatrix, GameInstance_t* inst, uint8_t type)
{
	for (int8_t i = 0; i < inst->gameConfig.header.wheelChessNum; ++i)
	{
		if (pMatrix->dataArray[i] == type)
			pMatrix->dataArray[i] = SYM_BLACK_PANTHER;
	}
}

// 免费游戏
void GameResult_3993_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	if (info == NULL || inst == NULL || freeMxu == NULL) return;

	Matrix_u OriginalMx;   // 本局刚转出的原始盘 → 存入 pFreeMxu
	Matrix_u tempmxu;      // 替换后的结算盘 → 只用于算奖
	Matrix_u_reset(&OriginalMx);
	Matrix_u_reset(&tempmxu);
	uint16_t idVec[GE_MaxIDNum] = { 0 };

	uint8_t scatterCount = Matrix_u_getTypeNum(freeMxu, inst->gameConfig, inst->gameConfig.header.Scatter);
	info->nFreeNum = GET_FREE_TIME(inst->gameConfig.header.id, scatterCount - 3);
	info->nFreeBet = 0;

	int8_t blackPantherCount = 0; // 黑豹符号累计数量
	int8_t BPCollectArray[4] = { 4, 10, 18, 28 }; // ≥4蛇 ≥10鸟 ≥18猴 ≥28鳄 → 黑豹
	int8_t symbolChangeArray[4] = { 5, 6, 7, 8 };
	for (uint8_t index = 0; index < info->nFreeNum; ++index)
	{
		Matrix_u_reset(&OriginalMx);
		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &OriginalMx, inst->gameConfig.header.rowCount);
		// 结算盘从原始盘拷出，只改 tempmxu
		Matrix_u_copy(&tempmxu, &OriginalMx);

		// 先替换黑豹
		for (int8_t i = 3; i >= 0; --i)
		{
			if (blackPantherCount >= BPCollectArray[i])
			{
				for (int8_t j = 0; j <= i; ++j)
					BPReplaceSymbol(&tempmxu, inst, symbolChangeArray[j]);
				break;
			}
		}
		// 后累计黑豹
		blackPantherCount += Matrix_u_getTypeNum(&tempmxu, inst->gameConfig, SYM_BLACK_PANTHER);
		info->nGoldBullCount[index] = (uint16_t)blackPantherCount;  //代替 免费收集黑豹数量

		AssignWildMul_3993(&tempmxu, inst, info->WildPosArray[index]);
#ifdef _IMHERE
		uint8_t temp[] = {
			0,1,4, 0,12,
			1,2,12,1,10,
			5,7,10,2,2 };
		Matrix_u_setIntData(&tempmxu, inst->gameConfig, temp);
		for (int8_t i = 0; i < 15; i++)
		{
			info->WildPosArray[index][i] = 0;
		}
		info->WildPosArray[index][9] = 3;
		info->WildPosArray[index][12] = 3;
#endif // _IMHERE
		int32_t matrixBet = (int32_t)computeLineFreeWins_3993(&tempmxu, idVec, &inst->gameConfig, (uint32_t)gameId, info->WildPosArray[index]);

		info->nFreeBet += matrixBet;
		info->FreeBetArray[index] = matrixBet;
		if (matrixBet > 0)
		{
			for (uint8_t i = 0; i < tempmxu.idVecSize; ++i)
				info->FreeIDVec[index][i] = idVec[i];
		}

		// pFreeMxu 存原始盘；线奖信息来自结算盘
		Matrix_u_copy(&info->pFreeMxu[index], &OriginalMx);
		info->pFreeMxu[index].idVecSize = tempmxu.idVecSize;
		info->pFreeMxu[index].resultType = tempmxu.resultType;
	}
}

//彩金结果生成
void GameResult_3993_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	if (info == NULL) return;


	int dataArray[GE_WheelChess3x5Num] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
	uint8_t PosVec[GE_WheelChess3x5Num];
	uint8_t PosSize = GE_WheelChess3x5Num;

	// 初始化可插入的位置集合
	for (uint8_t i = 0; i < PosSize; i++)
	{
		PosVec[i] = dataArray[i];
	}

	uint8_t randNum = 0;
	uint8_t randPos = 0;

	// 遍历 Bonus 符号并计算每个位置的彩金
	for (uint8_t i = 0; i < inst->gameConfig.header.wheelChessNum; ++i)
	{
		if (bonusMxu->dataArray[i] == inst->gameConfig.header.Bonus)
		{
			uint16_t score = JRandFrom(10, 40) * inst->gameConfig.header.lineCount;
			info->BonusData[i] = 10000 + score;
			info->nBonusBet += score;

			// 如果位置已被占用，则从 PosVec 中删除该位置
			for (int j = 0; j < PosSize; j++)
			{
				if (PosVec[j] == i)
				{
					for (int k = j; k < PosSize - 1; k++)
					{
						PosVec[k] = PosVec[k + 1];
					}
					PosSize--;
					break;
				}
			}
		}
	}

	// 追加随机插入 Bonus（确保数量达到预期）
	uint8_t insertCount = 0;
	if (PosSize > 1)
	{
		insertCount = JRandFrom(1, PosSize - 1);
	}
	// insertCount = 8;  // 固定插入数量示例（调试用）

	// 随机插入 Bonus 到未占用的位置
	for (uint8_t i = 0; i < insertCount; ++i)
	{
		// 随机选择一个可用位置索引
		randNum = JRandFrom(0, PosSize - 1);
		// 获取该索引对应的实际落点位置
		randPos = PosVec[randNum];
		uint16_t score = JRandFrom(10, 30) * inst->gameConfig.header.lineCount;
		info->BonusData[randPos] = 10000 + score;
		info->nBonusBet += score;

		// 删除已使用的位置并向后移位
		for (int j = randNum; j < PosSize - 1; j++)
		{
			PosVec[j] = PosVec[j + 1];
		}
		PosSize--;
	}
}

void GameResult_3993_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	if (info == NULL) return;

	int dataArray[GE_WheelChess3x5Num] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
	uint8_t PosVec[GE_WheelChess3x5Num];
	uint8_t PosSize = inst->gameConfig.header.wheelChessNum;

	// 初始化可用的位置集合
	for (uint8_t i = 0; i < PosSize; i++)
	{
		PosVec[i] = dataArray[i];
	}

	uint8_t randNum = 0;
	uint8_t randPos = 0;

	// 扫描 Bonus 符号并计算对应彩金
	for (uint8_t i = 0; i < inst->gameConfig.header.wheelChessNum; ++i)
	{
		if (jackpotMxu->dataArray[i] == inst->gameConfig.header.Bonus)
		{
			uint16_t score = JRandFrom(10, 30) * inst->gameConfig.header.lineCount;
			info->BonusData[i] = 10000 + score;
			info->nBonusBet += score;

			// 如果位置已被占用，则从 PosVec 中删除该位置
			for (int j = 0; j < PosSize; j++)
			{
				if (PosVec[j] == i)
				{
					for (int k = j; k < PosSize - 1; k++)
					{
						PosVec[k] = PosVec[k + 1];
					}
					PosSize--;
					break;
				}
			}
		}
	}

	// 在可用位置上插入随机 Bonus
	uint8_t insertCount = 0;
	if (PosSize > 1)
	{
		insertCount = JRandFrom(3, PosSize - 1);
	}
	// insertCount = 8;  // 固定插入数量示例（调试用）
	//先插入彩金图标
	if (info->nJPCount > 0)
	{
		if (insertCount > info->nJPCount)
		{
			insertCount -= info->nJPCount;
		}
		else
		{
			insertCount = 0;
		}
		for (uint8_t i = 0; i < info->nJPCount; ++i)
		{
			// 随机选择一个可用位置索引
			randNum = JRandFrom(0, PosSize - 1);
			// 获取该索引对应的实际落点位置
			randPos = PosVec[randNum];
			info->BonusData[randPos] = 40000 + info->JPTypeArray[i];

			// 删除已使用的位置并向后移位
			for (int j = randNum; j < PosSize - 1; j++)
			{
				PosVec[j] = PosVec[j + 1];
			}
			PosSize--;
		}
	}

	// 随机插入 Bonus 到未占用的位置
	for (uint8_t i = 0; i < insertCount; ++i)
	{
		// 随机选择一个可用位置索引
		randNum = JRandFrom(0, PosSize - 1);
		// 获取该索引对应的实际落点位置
		randPos = PosVec[randNum];
		uint16_t score = JRandFrom(10, 30) * inst->gameConfig.header.lineCount;
		info->BonusData[randPos] = 10000 + score;
		info->nBonusBet += score;

		// 删除已使用的位置并向后移位
		for (int j = randNum; j < PosSize - 1; j++)
		{
			PosVec[j] = PosVec[j + 1];
		}
		PosSize--;
	}
}

void GameResult_3993_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
{
	pRes->resType = resType;
	Matrix_u_copy(&pRes->matrix, Mxu);
	for (uint8_t i = 0; i < Mxu->idVecSize; ++i)
	{
		pRes->IDVec[i] = idVec[i];
	}

	if (resType == RT_FreeWin)
	{
		pRes->nTotalFreeBet = info->nFreeBet;
		pRes->nTotalFreeTime = info->nFreeNum;
		pRes->matrix.idVecSize = Mxu->idVecSize;
		for (uint8_t i = 0; i < GE_MaxFreeNum; ++i)
		{
			pRes->FreeBetArray[i] = info->FreeBetArray[i];
		}
	}
	else if (resType == RT_BonusWin)
	{
		pRes->nBonusBet = info->nBonusBet;
		for (uint8_t i = 0; i < GE_WheelChessMaxNum; ++i)
		{
			pRes->BonusData[i] = info->BonusData[i];
		}
		pRes->matrix.idVecSize = Mxu->idVecSize;
	}
	else if (resType == RT_Win)
	{
		pRes->BlindSymbol = info->BlindSymbol;
		if (pRes->BlindSymbol == 1)
		{
			for (uint8_t i = 0; i < GE_WheelChessMaxNum; ++i)
			{
				pRes->BonusData[i] = info->BonusData[i];
			}
		}
	}
	else if (resType == RT_Lose)
	{
	}
	else if (resType == RT_Jackpot)
	{
		pRes->nBonusBet = info->nBonusBet;
		for (uint8_t i = 0; i < GE_WheelChessMaxNum; ++i)
		{
			pRes->BonusData[i] = info->BonusData[i];
		}

		pRes->nJPCount = info->nJPCount;
		for (int i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			pRes->JPBetArray[i] = info->JPBetArray[i];
			pRes->JPTypeArray[i] = info->JPTypeArray[i];
		}
		pRes->nTotalJackpotBet = info->nTotalJackpotBet;

		pRes->matrix.idVecSize = Mxu->idVecSize;
	}
	else
	{
		// 其他结果类型（预留）
	}
}

void GameResult_3993_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
{
	OutResult_reset(pRes);
	pRes->resType = (info->FreeBetArray[freeIdx] > 0) ? RT_Win : RT_Lose;
	Matrix_u_copy(&pRes->matrix, &info->pFreeMxu[freeIdx]);
	pRes->nMatrixBet = info->FreeBetArray[freeIdx];
	for (uint8_t i = 0; i < GE_MaxIDNum; ++i) pRes->IDVec[i] = info->FreeIDVec[freeIdx][i];
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray));
	pRes->nGoldBullCount = info->nGoldBullCount[freeIdx]; // 黑豹累计
}

int8_t* GameResult_3993_OutResToJsonn(OutResult_t* outRes, GameInstance_t* inst)
{
	char* strRes = (char*)malloc(2048);
	size_t used = 0;
	int8_t* idVecStr = NULL;
	int8_t* matrixStr = NULL;
	int8_t* bonusStr = NULL;
	int8_t* freeBetStr = NULL;
	int8_t* wildStr = NULL;
	int8_t curwheelChessNum = inst->gameConfig.header.wheelChessNum;
	// JSON 缓冲分配失败时直接返回 NULL
	if (strRes == NULL || outRes == NULL) return NULL;

	strRes[0] = '\0';
	append_format(strRes, 2048, &used, "{");

	append_format(strRes, 2048, &used, "\"OpenType\":%d,", outRes->openType);
	append_format(strRes, 2048, &used, "\"ResultType\":%d,", outRes->resType);

	idVecStr = ArrayU16ToString(outRes->IDVec, GE_MaxIDNum, 0);
	append_format(strRes, 2048, &used, "\"IDVec\":%s,", idVecStr ? (const char*)idVecStr : "[]");

	matrixStr = ByteArrayToString(outRes->matrix.dataArray, curwheelChessNum);
	append_format(strRes, 2048, &used, "\"Matrix\":%s,", matrixStr ? (const char*)matrixStr : "[]");


	//普通游戏特殊奖
	if (outRes->BlindSymbol == 1)
	{
		append_format(strRes, 2048, &used, "\"Panther\":%d,", outRes->BlindSymbol);
		bonusStr = ArrayU16ToString(outRes->BonusData, curwheelChessNum, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
	}

	if (outRes->resType == RT_FreeWin)
	{
		append_format(strRes, 2048, &used, "\"TotalFreeBet\":%d,", outRes->nTotalFreeBet);
		append_format(strRes, 2048, &used, "\"TotalFreeTime\":%d,", outRes->nTotalFreeTime);

		freeBetStr = ArrayToString((int32_t*)outRes->FreeBetArray, outRes->nTotalFreeTime, 1);
		append_format(strRes, 2048, &used, "\"FreeBetArray\":%s,", freeBetStr ? (const char*)freeBetStr : "[]");
		free(freeBetStr);
	}

	if (outRes->openType == OT_Give)
	{
		append_format(strRes, 2048, &used, "\"GoldBullCount\":%d,", outRes->nGoldBullCount);

		wildStr = ByteArrayToString(outRes->WildPosArray, curwheelChessNum);
		append_format(strRes, 2048, &used, "\"WildData\":%s,", wildStr ? (const char*)wildStr : "[]");
		free(wildStr);
	}

	if (outRes->resType == RT_BonusWin)
	{

		append_format(strRes, 2048, &used, "\"BonusType\":%d,", outRes->nBonusType);
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		bonusStr = ArrayU16ToString(outRes->BonusData, curwheelChessNum, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
	}

	if (outRes->resType == RT_Jackpot)
	{
		int8_t* jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);
		int8_t* jpBetStr = ArrayToString((int32_t*)outRes->JPBetArray, outRes->nJPCount, 1);
		append_format(strRes, 2048, &used, "\"JPCount\":%d,", outRes->nJPCount);
		append_format(strRes, 2048, &used, "\"JPTypeArray\":%s,", jpTypeStr ? (const char*)jpTypeStr : "[]");
		append_format(strRes, 2048, &used, "\"JPBetArray\":%s,", jpBetStr ? (const char*)jpBetStr : "[]");
		append_format(strRes, 2048, &used, "\"TotalJackpotBet\":%d,", outRes->nTotalJackpotBet);
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		bonusStr = ArrayU16ToString(outRes->BonusData, curwheelChessNum, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
		free(jpTypeStr);
		free(jpBetStr);
	}

	append_format(strRes, 2048, &used, "\"TotalBet\":%d", outRes->nMatrixBet);
	append_format(strRes, 2048, &used, "}");

	if (outRes->nMatrixBet > 500 && outRes->BlindSymbol == 0 && outRes->openType != OT_Give)
	{
		int8_t i = 0;
	}
	free(idVecStr);
	free(matrixStr);
	return (int8_t*)strRes;
}

void GameResult_3993_OutResToSenv(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	int32_t pos = 0;
	uint8_t wheelChessNum = inst->gameConfig.header.wheelChessNum;

	res[pos++] = (int32_t)gameId;						// ret
	res[pos++] = (int32_t)outRes->openType;				// OpenType
	res[pos++] = (int32_t)outRes->resType;				// ResultType
	res[pos++] = outRes->matrix.idVecSize;				// lineNum
	res[pos++] = outRes->nMatrixBet;					// TotalBet
	res[pos++] = wheelChessNum;							// MatrixLength
	res[pos++] = outRes->BlindSymbol;					// Panther
	// IDVec
	for (int32_t i = 0; i < outRes->matrix.idVecSize; i++)
	{
		res[pos++] = outRes->IDVec[i];
	}
	//Matrix
	for (int32_t i = 0; i < wheelChessNum; i++)
	{
		res[pos++] = outRes->matrix.dataArray[i];
	}

	if (outRes->BlindSymbol == 1)
	{
		for (int32_t i = 0; i < wheelChessNum; i++)
		{
			res[pos++] = outRes->BonusData[i];
		}
	}

	if (outRes->resType == RT_FreeWin)
	{
		res[pos++] = outRes->nTotalFreeTime;					// nTotalFreeTime
		res[pos++] = outRes->nTotalFreeBet;					// nTotalFreeBet
		//FreeBetArray
		for (int32_t i = 0; i < outRes->nTotalFreeTime; i++)
		{
			res[pos++] = outRes->FreeBetArray[i];
		}
	}

	if (outRes->openType == OT_Give)
	{
		res[pos++] = outRes->nGoldBullCount;					// 免费收集黑豹数量
		//WildPosArray
		for (int32_t i = 0; i < wheelChessNum; i++)
		{
			res[pos++] = outRes->WildPosArray[i];
		}
	}

	if (outRes->resType == RT_BonusWin)
	{
		res[pos++] = outRes->nBonusBet;						// nBonusBet
		for (int32_t i = 0; i < wheelChessNum; i++)
		{
			res[pos++] = outRes->BonusData[i];
		}
	}

	if (outRes->resType == RT_Jackpot)
	{
		res[pos++] = outRes->nBonusBet;
		for (int32_t i = 0; i < wheelChessNum; i++)
		{
			res[pos++] = outRes->BonusData[i];
		}
		res[pos++] = outRes->nJPCount;
		for (int32_t i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			res[pos++] = outRes->JPTypeArray[i];
		}
		for (int32_t i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			res[pos++] = outRes->JPBetArray[i];
		}
		res[pos++] = outRes->nTotalJackpotBet;
	}
}

#ifdef _DebugControlMode
void GameResult_3993_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	if (inst == NULL) return;
	int32_t i;
	uint8_t want;
	uint8_t need;
	uint8_t have;
	uint8_t add;
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);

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
			GameResult_3993_GenNormal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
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
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, inst->gameConfig.header.Scatter);
		need = JRandFrom(3, 5);
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertScatter(mxu, inst->gameConfig, add);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		if (ops == NULL || ops->genFree == NULL) return;
		ops->genFree(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_BonusWin:
	{
		Matrix_u_reset(mxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, inst->gameConfig.header.Bonus);
		need = 6;
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertBonus(mxu, inst->gameConfig, add);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		if (ops == NULL || ops->genBonus == NULL) return;
		ops->genBonus(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_Jackpot:
	{
		Matrix_u_reset(mxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, inst->gameConfig.header.Bonus);
		need = 6;
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertBonus(mxu, inst->gameConfig, add);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		if (ops == NULL || ops->genJackpot == NULL) return;
		ops->genJackpot(info, betVal, inst, mxu, gameId);
	}
	break;
	}
}
#endif
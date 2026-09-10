#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"

void GameResult_3996_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	int8_t haveBonus = 0;
	uint8_t needBonus = 0;
	if (inst == NULL || mxu == NULL || matrixBet == NULL || idVec == NULL)
	{
		return;
	}
	/*  先正常随一局 */
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3996_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	// 输局结果生成
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3996_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	if (info == NULL || inst == NULL || freeMxu == NULL) return;

	Matrix_u mxu;
	Matrix_u_reset(&mxu);
	uint16_t idVec[GE_MaxIDNum] = { 0 };

	uint8_t scatterCount = Matrix_u_getTypeNum(freeMxu, inst->gameConfig, inst->gameConfig.header.Scatter);
	info->nFreeNum = GET_FREE_TIME(inst->gameConfig.header.id, scatterCount - 3);
	info->nFreeBet = 0;
	int8_t scatterNum = 0;

	int8_t wildMultiplied = 0;// 当前轮 Wild 倍数
	int8_t wildCount = 0; // Wild 符号数量统计
	int8_t wildindex = 0; // Wild 位置索引（保留字段）
	int8_t wildCollectArray[4] = { 0,4,8,12 }; // Wild 收集阈值数组：达到后提升倍数
	int8_t wildMultipliedArray[4] = { 1,2,3,4 }; // Wild 倍数表：与阈值一一对应
	for (uint8_t index = 0; index < info->nFreeNum; index++)
	{
		while (1)
		{
			Matrix_u_reset(&mxu);
			NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount);

			// 统计本轮盘面 Wild 的数量
			wildCount += Matrix_u_getTypeNum(&mxu, inst->gameConfig, inst->gameConfig.header.Wild);
			// 根据 Wild 数量选择对应倍数
			for (int8_t i = 3; i >= 0; --i)
			{
				if (wildCount >= wildCollectArray[i])
				{
					wildMultiplied = wildMultipliedArray[i];
					break;
				}
			}

#ifdef _IMHERE
			uint8_t mxudata[GE_WheelChessMaxNum] =
			{
			   4,6,10,2,9,
			   0,7,4,2,0,
			   10,0,9,9,0
			};
			Matrix_u_setIntData(&mxu, inst->gameConfig, mxudata);
			wildMultiplied = 3;
#endif
			
			info->BonusData[index] = wildMultiplied; //用BonusData当作每局wild的倍数

			int32_t matrixBet = computeLineFreeWins_3996(&mxu, idVec, &inst->gameConfig, (uint32_t)gameId, wildMultiplied);

			info->nFreeBet += matrixBet;
			Matrix_u_copy(&info->pFreeMxu[index], &mxu);
			info->FreeBetArray[index] = matrixBet;

			if (matrixBet > 0)
			{
				for (uint8_t i = 0; i < mxu.idVecSize; ++i)
				{
					info->FreeIDVec[index][i] = idVec[i];
				}
			}

			uint8_t addFree = Matrix_u_getTypeNum(&mxu, inst->gameConfig, inst->gameConfig.header.Scatter);
			if (info->nFreeNum + addFree <= 30)
			{
				info->nFreeNum += addFree;
				break;
			}
			else
			{
				// 超上限：丢弃本盘重抽（建议同时回滚 wildCount / FreeIDVec）
				info->nFreeBet -= matrixBet;
				info->FreeBetArray[index] = 0;
			}
			continue;
		}

		info->pFreeMxu[index].idVecSize = mxu.idVecSize;
		info->pFreeMxu[index].resultType = mxu.resultType;
	}
}

void GameResult_3996_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	if (info == NULL) return;

	info->nBonusBet = 0;
	info->nBonusType = 0;
	for (int8_t i = 0; i < GE_WheelChessMaxNum; ++i)
	{
		info->BonusData[i] = 0;
	}

	int dataArray[GE_WheelChess3x5Num] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 };
	uint8_t PosVec[GE_WheelChess3x5Num];
	uint8_t PosSize = inst->gameConfig.header.wheelChessNum;

	// 初始化可用位置集合
	for (uint8_t i = 0; i < PosSize; i++)
	{
		PosVec[i] = dataArray[i];
	}

	uint8_t randNum = 0;
	uint8_t randPos = 0;

	// 扫描 Bonus 符号并计算对应彩金
	for (uint8_t i = 0; i < inst->gameConfig.header.wheelChessNum; ++i)
	{
		if (bonusMxu->dataArray[i] == inst->gameConfig.header.Bonus)
		{
			uint16_t score = JRandFrom(15, 40) * inst->gameConfig.header.lineCount;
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

	// 随机插入 Bonus 到未占用的位置
	for (uint8_t i = 0; i < insertCount; ++i)
	{
		// 随机选择一个可用位置索引
		randNum = JRandFrom(0, PosSize - 1);
		// 获取该索引对应的实际落点位置
		randPos = PosVec[randNum];
		uint16_t score = JRandFrom(15, 40) * inst->gameConfig.header.lineCount;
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

void GameResult_3996_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	if (info == NULL) return;

	info->nBonusBet = 0;
	info->nBonusType = 0;
	for (int8_t i = 0; i < GE_WheelChessMaxNum; ++i)
	{
		info->BonusData[i] = 0;
	}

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
			uint16_t score = JRandFrom(10, 20) * inst->gameConfig.header.lineCount;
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
	//insertCount = 9;  // 固定插入数量示例（调试用）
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
		uint16_t score = JRandFrom(10, 20) * inst->gameConfig.header.lineCount;
		info->BonusData[randPos] = 10000 + score;
		info->nBonusBet += score;

		// 删除已使用的位置并向后移位
		for (int j = randNum; j < PosSize - 1; j++)
		{
			PosVec[j] = PosVec[j + 1];
		}
		PosSize--;
	}


	insertCount = 0;  // 固定插入数量示例（调试用）
}

void GameResult_3996_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
{
	OutResult_reset(pRes);
	int8_t resType = 0;
	//设定结果类型
	if (info->FreeBetArray[freeIdx] > 0)
	{
		resType = RT_Win;
	}
	else
	{
		resType = RT_Lose;
	}

	//设定矩阵数据
	Matrix_u_copy(&pRes->matrix, &info->pFreeMxu[freeIdx]);
	pRes->nMatrixBet = info->FreeBetArray[freeIdx];
	pRes->BlindSymbol = info->BonusData[freeIdx];
	// FreeIDVec 的元素类型为 uint16_t，直接按类型拷贝到 outRes->IDVec。
	for (uint8_t i = 0; i < GE_MaxIDNum; ++i)
	{
		pRes->IDVec[i] = info->FreeIDVec[freeIdx][i];
	}
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray));
	pRes->resType = resType;
}

void GameResult_3996_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
{
		int32_t freeTotal = 0;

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
			pRes->nBonusType = info->nBonusType;
			pRes->BlindSymbol = info->BlindSymbol;
			for (uint8_t i = 0; i < GE_WheelChessMaxNum; ++i)
			{
				pRes->BonusData[i] = info->BonusData[i];
			}

			pRes->matrix.idVecSize = Mxu->idVecSize;
			for (uint8_t i = 0; i < Mxu->idVecSize; ++i)
			{
				pRes->IDVec[i] = idVec[i];
			}

		}
		else if (resType == RT_Win)
		{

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
			for (uint8_t i = 0; i < Mxu->idVecSize; ++i)
			{
				pRes->IDVec[i] = idVec[i];
			}
		}
		else
		{
			//失败结果
		}
}

int8_t* GameResult_3996_OutResToJsonn(OutResult_t* outRes, GameInstance_t* inst)
{
	char* strRes = (char*)malloc(2048);
	size_t used = 0;
	int8_t* idVecStr = NULL;
	int8_t* matrixStr = NULL;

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

	if (outRes->resType == RT_FreeWin)
	{
		append_format(strRes, 2048, &used, "\"TotalFreeBet\":%d,", outRes->nTotalFreeBet);
		append_format(strRes, 2048, &used, "\"TotalFreeTime\":%d,", outRes->nTotalFreeTime);

		int8_t* freeBetStr = ArrayToString((int32_t*)outRes->FreeBetArray, outRes->nTotalFreeTime, 1);
		append_format(strRes, 2048, &used, "\"FreeBetArray\":%s,", freeBetStr ? (const char*)freeBetStr : "[]");
		free(freeBetStr);
	}
	if (outRes->openType == OT_Give)
	{
		append_format(strRes, 2048, &used, "\"WildMultiply\":%d,", outRes->BlindSymbol);
	}

	int8_t* bonusStr;
	// 若出现金额/类型变化，记录 BonusData 等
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

	free(idVecStr);
	free(matrixStr);
	return (int8_t*)strRes;
}

void GameResult_3996_OutResToSenv(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	int32_t pos = 0;
	uint8_t wheelChessNum = inst->gameConfig.header.wheelChessNum;

	res[pos++] = (int32_t)gameId;						// ret
	res[pos++] = (int32_t)outRes->openType;				// OpenType
	res[pos++] = (int32_t)outRes->resType;				// ResultType
	res[pos++] = outRes->matrix.idVecSize;				// lineNum
	res[pos++] = outRes->nMatrixBet;					// TotalBet
	res[pos++] = wheelChessNum;							// MatrixLength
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
		res[pos++] = outRes->BlindSymbol;
	}

	if (outRes->resType == RT_BonusWin)
	{
		res[pos++] = outRes->nBonusBet;						// nBonusBet
		res[pos++] = outRes->nBonusType;						// nBonusType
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

void GameResult_3996_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	if (inst == NULL) return;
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
		RoundInfo_t_ResetexceptJp(info);
		Matrix_u_reset(mxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
		have = Matrix_u_getTypeNum(mxu, inst->gameConfig, inst->gameConfig.header.Scatter);
		need = 3;
		if (have < need)
		{
			add = (uint8_t)(need - have);
			Matrix_u_insertScatter(mxu, inst->gameConfig, add);
		}
		*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
		mxu->resultType = want;
		GenerationResult_GenerateFree(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_BonusWin:
	{
		Matrix_u_reset(mxu);
		RoundInfo_t_ResetexceptJp(info);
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
		GenerationResult_GenerateBonus(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_Jackpot:
	{
		Matrix_u_reset(mxu);
		RoundInfo_t_ResetexceptJp(info);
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
		GenerationResult_GenerateJackpot(info, betVal, inst, mxu, gameId);
	}
	break;
	}
}
#endif
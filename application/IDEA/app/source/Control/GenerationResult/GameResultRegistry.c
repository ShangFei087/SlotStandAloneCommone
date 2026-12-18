#include "GameResultRegistry.h"

#include <string.h>

//------------------------------------------外部调用------------------------------------------//
//根据矩阵的结果类型，生成不同结果
void GenerationResult_GenerateNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->genNormal == NULL)
	{
		return;
	}
	// 1) 生成“普通候选矩阵”：计算 mxu->resultType 与 matrixBet/idVec
	ops->genNormal(info, inst, mxu, betVal, matrixBet, idVec, gameId);

	// 2) 根据候选类型生成子局（Free / Bonus）
	if (mxu == NULL) return;
	switch (mxu->resultType)
	{
	case RT_Lose:
	{
		if (ops->genNormalLose)
		{
			ops->genNormalLose(info, inst, mxu, betVal, matrixBet, idVec, gameId);
		}
	}
	break;
	case RT_Win:
	{
		if (ops->genNormalWin)
		{
			ops->genNormalWin(info, inst, mxu, betVal, matrixBet, idVec, gameId);
		}
	}
	break;
	case RT_FreeWin:
	{
		if (ops->genFree) ops->genFree(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_BonusWin:
	{
		if (ops->genBonus) ops->genBonus(info, betVal, inst, mxu, gameId);
	}
	break;
	case RT_Jackpot:
	{
		if (ops->genJackpot) ops->genJackpot(info, betVal, inst, mxu, gameId);
	}
	break;
	default:
	{
	}
	break;
	}
}

//输
void GenerationResult_GenerateLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->genLose == NULL) return;
	ops->genLose(inst, loseMxu, idVec, gameId);
}
//展会模式生成免费结果
void GenerationResult_GenerateFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->genFree == NULL) return;
	ops->genFree(info, betVal, inst, freeMxu, gameId);
}
//展会模式生成大奖结果
void GenerationResult_GenerateBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->genBonus == NULL) return;
	ops->genBonus(info, betVal, inst, bonusMxu, gameId);
}
//展会模式生成彩金结果
void GenerationResult_GenerateJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->genJackpot == NULL) return;
	ops->genJackpot(info, betVal, inst, bonusMxu, gameId);
}

#ifdef _DebugControlMode

void GameResult_DebugClearJp(RoundInfo_t* info)
{
	int32_t i;
	if (info == NULL) return;
	info->nJPCount = 0;
	info->nTotalJackpotBet = 0;
	for (i = 0; i < GAME_Local_JP_MAX; ++i)
	{
		info->JPTypeArray[i] = 0;
		info->JPBetArray[i] = 0;
	}
}

void GameResult_DebugApplyFeature(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId, uint8_t freeSymbol, uint8_t freeNeed, uint8_t featureSymbol, uint8_t featureNeed)
{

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
		need = freeNeed;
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
		need = featureNeed;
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
		need = featureNeed;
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
}
#endif

//应用一局结果到OutRes
void GenerationResult_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->applyRound == NULL) return;
	ops->applyRound(pRes, resType, info, Mxu, idVec);
}
//应用免费结果到OutRes
void GenerationResult_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->applyFree == NULL) return;
	ops->applyFree(pRes, info, freeIdx);
}
//控制台输出结果
int8_t* GenerationResult_OutResToJson(OutResult_t* outRes, GameInstance_t* inst, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->outResJson == NULL || outRes == NULL || inst == NULL) return NULL;
	return ops->outResJson(outRes, inst);
}
//嵌入式输出结果
void GenerationResult_OutResToSenv(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	const GameResultOps_t* ops = GameResultRegistry_Get(gameId);
	if (ops == NULL || ops->outResSenv == NULL) return;
	ops->outResSenv(outRes, inst, res, gameId);
}
//--------------------------------------------公共--------------------------------------------//
// 生成阵列
void GameResult_Generic_Normal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	if (inst == NULL || mxu == NULL || matrixBet == NULL || idVec == NULL) return;

	NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, mxu, inst->gameConfig.header.rowCount);
	*matrixBet = Matrix_u_computerMatrixById(mxu, idVec, &inst->gameConfig, (uint32_t)gameId, info);
}
//正常赢
void GameResult_Generic_NormalWin(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	(void)info; (void)inst; (void)mxu; (void)betVal; (void)matrixBet; (void)idVec; (void)gameId;
}
//正常输
void GameResult_Generic_NormalLose(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	(void)info; (void)inst; (void)mxu; (void)betVal; (void)matrixBet; (void)idVec; (void)gameId;
}
//强制输
void GameResult_Generic_Lose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	if (inst == NULL || loseMxu == NULL || idVec == NULL) return;

	while (1)
	{
		Matrix_u_reset(loseMxu);
		NatureAlg_GenRndMxu(inst->gameConfig.header.normalRollTableId, loseMxu, inst->gameConfig.header.rowCount);
		Matrix_u_computerMatrixById(loseMxu, idVec, &inst->gameConfig, (uint32_t)gameId, NULL);
		if (loseMxu->resultType == RT_Lose)
		{
			break;
		}
	}
}
//应用输出结果
void GameResult_Generic_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
{
	int32_t jpTotal = 0;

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
		for (uint8_t i = 0; i < GE_BonusDataMaxNum; ++i)
		{
			pRes->BonusData[i] = info->BonusData[i];
		}
		pRes->nChestEvt = info->nChestEvt;
		for (uint8_t i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];

		pRes->matrix.idVecSize = Mxu->idVecSize;
		for (uint8_t i = 0; i < Mxu->idVecSize; ++i)
		{
			pRes->IDVec[i] = info->FreeIDVec[0][i];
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
		pRes->nBonusType = info->nBonusType;
		for (uint8_t i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i];
		pRes->nChestEvt = info->nChestEvt;
		for (uint8_t i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];

		pRes->nJPCount = info->nJPCount;
		for (int i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			pRes->JPBetArray[i] = info->JPBetArray[i];
			pRes->JPTypeArray[i] = info->JPTypeArray[i];
		}
		pRes->nTotalJackpotBet = info->nTotalJackpotBet;
	}
	else
	{
		//失败结果
	}
}
//应用免费结果
void GameResult_Generic_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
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
	// FreeIDVec 的元素类型为 uint16_t，直接按类型拷贝到 outRes->IDVec。
	for (uint8_t i = 0; i < GE_MaxIDNum; ++i)
	{
		pRes->IDVec[i] = info->FreeIDVec[freeIdx][i];
	}
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray));
	pRes->resType = resType;
}
//通用控制台输出结果
int8_t* ArrayToString(int32_t* pArray, int32_t length, int32_t keepZero)
{
	char* str = (char*)malloc(1024);
	size_t used = 0;

	if (str == NULL) return NULL;

	str[0] = '\0';
	append_format(str, 1024, &used, "[");

	for (int8_t i = 0; i < length; ++i)
	{
		if (keepZero || pArray[i] != 0)
		{
			append_format(str, 1024, &used, "%d,", pArray[i]);
		}
	}

	if (used > 1 && str[used - 1] == ',')
	{
		str[used - 1] = ']';
	}
	else
	{
		append_format(str, 1024, &used, "]");
	}

	return (int8_t*)str;
}

int8_t* ArrayU16ToString(uint16_t* pArray, int32_t length, uint16_t keepZero)
{
	char* str = (char*)malloc(1024);
	size_t used = 0;

	if (str == NULL) return NULL;

	str[0] = '\0';
	append_format(str, 1024, &used, "[");

	for (int32_t i = 0; i < length; ++i)
	{
		if (keepZero || pArray[i] != 0)
		{
			// 统一以 int32_t 打印，避免不同平台对 uint16 的格式不一致
			append_format(str, 1024, &used, "%d,", (int32_t)pArray[i]);
		}
	}

	if (used > 1 && str[used - 1] == ',')
	{
		str[used - 1] = ']';
	}
	else
	{
		append_format(str, 1024, &used, "]");
	}

	return (int8_t*)str;
}

int8_t* ByteArrayToString(int8_t* pArray, int8_t length)
{
	char* str = (char*)malloc(1024);
	size_t used = 0;

	if (str == NULL) return NULL;

	str[0] = '\0';
	append_format(str, 1024, &used, "[");

	for (int8_t i = 0; i < length; ++i)
	{
		if (pArray[i] != 15)
		{
			append_format(str, 1024, &used, "%d,", pArray[i]);
		}
	}

	if (used > 1 && str[used - 1] == ',')
	{
		str[used - 1] = ']';
	}
	else
	{
		append_format(str, 1024, &used, "]");
	}

	return (int8_t*)str;
}
int8_t* OutResToJson_Common(OutResult_t* outRes,GameInstance_t* inst)
{
	char* strRes = (char*)malloc(2048);
	size_t used = 0;
	int8_t* idVecStr = NULL;
	int8_t* matrixStr = NULL;
	int8_t curwheelChessNum = inst->gameConfig.header.wheelChessNum;
	int32_t bonusDataNum = (inst->id == 3990) ? GE_BonusDataMaxNum : curwheelChessNum;
	// 返回堆内存，调用方负责 free；失败返回 NULL。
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
	int8_t* wildStr;
	if (outRes->openType == OT_Give)
	{

	}

	uint8_t bonusCount = 0;
	uint8_t wildColCountArray[4] = { 1, 2, 3,3 };//3个转盘图标可以得到1列wild图标，4个转盘可以的2列......
	int8_t* bonusStr;

	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot)
	{
		//append_format(strRes, 2048, &used, "\"BonusType\":%d,", outRes->nBonusType);
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		bonusStr = ArrayU16ToString(outRes->BonusData, bonusDataNum, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
		{
			int8_t* chestStr = ArrayToString((int32_t*)outRes->ChestEvt, outRes->nChestEvt, 1);
			append_format(strRes, 2048, &used, "\"ChestEvt\":%s,", chestStr ? (const char*)chestStr : "[]");
			free(chestStr);
		}

		//中了彩金
		if (outRes->nJPCount > 0)
		{
			int8_t* jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);
			int8_t* jpBetStr = ArrayToString((int32_t*)outRes->JPBetArray, outRes->nJPCount, 1);
			append_format(strRes, 2048, &used, "\"JPCount\":%d,", outRes->nJPCount);
			append_format(strRes, 2048, &used, "\"JPTypeArray\":%s,", jpTypeStr ? (const char*)jpTypeStr : "[]");
			append_format(strRes, 2048, &used, "\"JPBetArray\":%s,", jpBetStr ? (const char*)jpBetStr : "[]");
			append_format(strRes, 2048, &used, "\"TotalJackpotBet\":%d,", outRes->nTotalJackpotBet);
			free(jpTypeStr);
			free(jpBetStr);
		}
	}

	append_format(strRes, 2048, &used, "\"TotalBet\":%d", outRes->nMatrixBet);

	append_format(strRes, 2048, &used, "}");

	free(idVecStr);
	free(matrixStr);
	return (int8_t*)strRes;
}
//通用嵌入式输出结果
void OutResToSenv_Common(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	int32_t pos = 0;
	uint8_t wheelChessNum = inst->gameConfig.header.wheelChessNum;
	uint8_t bonusDataNum = (gameId == 3990) ? (uint8_t)GE_BonusDataMaxNum : wheelChessNum;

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

	}

	if (outRes->resType == RT_BonusWin )
	{
		res[pos++] = outRes->nBonusBet;						// nBonusBet
		for (int32_t i = 0; i < bonusDataNum; i++)
		{
			res[pos++] = outRes->BonusData[i];
		}
		res[pos++] = outRes->nChestEvt;
		for (int32_t i = 0; i < outRes->nChestEvt && i < GE_ChestEvtMax; i++)
			res[pos++] = (int32_t)outRes->ChestEvt[i];
	}

	if ( outRes->resType == RT_Jackpot)
	{
		res[pos++] = outRes->nBonusBet;						// nBonusBet
		for (int32_t i = 0; i < bonusDataNum; i++)
		{
			res[pos++] = outRes->BonusData[i];
		}
		res[pos++] = outRes->nChestEvt;
		for (int32_t i = 0; i < outRes->nChestEvt && i < GE_ChestEvtMax; i++)
			res[pos++] = (int32_t)outRes->ChestEvt[i];

		res[pos++] = outRes->nJPCount;
		for (int32_t i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			res[pos++] = outRes->JPTypeArray[i];
		}
		for (int32_t i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			res[pos++] = outRes->JPBetArray[i];
		}
		res[pos++] = outRes->nTotalJackpotBet;				// nTotalJackpotBet
	}
}


typedef struct
{
	GameInstanceId_t gameId;
	GameResultOps_t ops;
} GameResultRegEntry_t;

static GameResultRegEntry_t gReg[GAME_INSTANCE_ID_MAX];
static int32_t gRegCount = 0;

int8_t GameResultRegistry_Register(GameInstanceId_t gameId, const GameResultOps_t* ops)
{
	if (ops == NULL) return 0;
	if (gameId == GAME_ID_INVALID) return 0;

	// 已存在则覆盖
	for (int32_t i = 0; i < gRegCount; ++i)
	{
		if (gReg[i].gameId == gameId)
		{
			gReg[i].ops = *ops;
			return 1;
		}
	}

	if (gRegCount > GAME_INSTANCE_ID_MAX) return 0;

	gReg[gRegCount].gameId = gameId;
	gReg[gRegCount].ops = *ops;
	gRegCount++;
	return 1;
}

const GameResultOps_t* GameResultRegistry_Get(GameInstanceId_t gameId)
{
	if (gameId == GAME_ID_INVALID) return NULL;
	for (int32_t i = 0; i < gRegCount; ++i)
	{
		if (gReg[i].gameId == gameId)
		{
			return &gReg[i].ops;
		}
	}
	return NULL;
}

void GameResult_3985_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3985_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId);
void GameResult_3985_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId);
void GameResult_3985_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId);
void GameResult_3985_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3985_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3985_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec);
void GameResult_3985_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx);
int8_t* OutResToJson_3985(OutResult_t* outRes, GameInstance_t* inst);
void OutResToSenv_3985(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);
void GameResult_3986_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3986_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId);
void GameResult_3986_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId);
void GameResult_3986_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId);
void GameResult_3986_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3986_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3986_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec);
void GameResult_3986_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx);
int8_t* OutResToJson_3986(OutResult_t* outRes, GameInstance_t* inst);
void OutResToSenv_3986(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);
void GameResult_3984_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3984_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId);
void GameResult_3984_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId);
void GameResult_3984_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId);
void GameResult_3984_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3984_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3984_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec);
void GameResult_3984_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx);
int8_t* OutResToJson_3984(OutResult_t* outRes, GameInstance_t* inst);
void OutResToSenv_3984(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);
void GameResult_3980_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3980_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId);
void GameResult_3980_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId);
void GameResult_3980_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId);
void GameResult_3980_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3980_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_3980_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec);
void GameResult_3980_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx);
int8_t* OutResToJson_3980(OutResult_t* outRes, GameInstance_t* inst);
void OutResToSenv_3980(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);

static void CnStyle_FillOps(GameResultOps_t* ops, GenNormalFn genNormal, GenFreeFn genFree, GenBonusFn genBonus, GenLoseFn genLose, ApplyDebugModeFn applyDebug)
{
	memset(ops, 0, sizeof(*ops));
	ops->genNormal = genNormal;
	ops->genNormalWin = GameResult_Generic_NormalWin;
	ops->genNormalLose = GameResult_Generic_NormalLose;
	ops->genFree = genFree;
	ops->genBonus = genBonus;
	ops->genLose = genLose;
	ops->applyRound = GameResult_Generic_ApplyMatrixToOutResByRound;
	ops->applyFree = GameResult_Generic_ApplyMatrixToOutResForFree;
	ops->outResJson = OutResToJson_Common;
	ops->outResSenv = OutResToSenv_Common;
#ifdef _DebugControlMode
	ops->applyDebug = applyDebug;
#else
	(void)applyDebug;
#endif
}

void GameResultRegistry_InitDefaults(void)
{
	GameResultOps_t ops;

	memset(gReg, 0, sizeof(gReg));
	gRegCount = 0;

	CnStyle_FillOps(&ops, GameResult_3985_GenNormal, GameResult_3985_GenFree, GameResult_3985_GenBonus, GameResult_3985_GenLose, GameResult_3985_ApplyDebugMode);
	ops.genJackpot = GameResult_3985_GenJackpot;
	ops.applyRound = GameResult_3985_ApplyMatrixToOutResByRound;
	ops.applyFree = GameResult_3985_ApplyMatrixToOutResForFree;
	ops.outResJson = OutResToJson_3985;
	ops.outResSenv = OutResToSenv_3985;
	(void)GameResultRegistry_Register(3985, &ops);

	CnStyle_FillOps(&ops, GameResult_3986_GenNormal, GameResult_3986_GenFree, GameResult_3986_GenBonus, GameResult_3986_GenLose, GameResult_3986_ApplyDebugMode);
	ops.genJackpot = GameResult_3986_GenJackpot;
	ops.applyRound = GameResult_3986_ApplyMatrixToOutResByRound;
	ops.applyFree = GameResult_3986_ApplyMatrixToOutResForFree;
	ops.outResJson = OutResToJson_3986;
	ops.outResSenv = OutResToSenv_3986;
	(void)GameResultRegistry_Register(3986, &ops);

	CnStyle_FillOps(&ops, GameResult_3984_GenNormal, GameResult_3984_GenFree, GameResult_3984_GenBonus, GameResult_3984_GenLose, GameResult_3984_ApplyDebugMode);
	ops.genJackpot = GameResult_3984_GenJackpot;
	ops.applyRound = GameResult_3984_ApplyMatrixToOutResByRound;
	ops.applyFree = GameResult_3984_ApplyMatrixToOutResForFree;
	ops.outResJson = OutResToJson_3984;
	ops.outResSenv = OutResToSenv_3984;
	(void)GameResultRegistry_Register(3984, &ops);

	CnStyle_FillOps(&ops, GameResult_3980_GenNormal, GameResult_3980_GenFree, GameResult_3980_GenBonus, GameResult_3980_GenLose, GameResult_3980_ApplyDebugMode);
	ops.genJackpot = GameResult_3980_GenJackpot;
	ops.applyRound = GameResult_3980_ApplyMatrixToOutResByRound;
	ops.applyFree = GameResult_3980_ApplyMatrixToOutResForFree;
	ops.outResJson = OutResToJson_3980;
	ops.outResSenv = OutResToSenv_3980;
	(void)GameResultRegistry_Register(3980, &ops);
}


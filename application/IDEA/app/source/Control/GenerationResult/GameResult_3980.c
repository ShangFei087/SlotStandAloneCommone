#include "GameResultRegistry.h"								// 开奖注册、通用生成和结果结构 
#include "../Matrix/Matrix_u_TriggersById.h"					// 线奖计算、随机数 

#include <stdlib.h>												// malloc、free
#include <string.h>												// memset、memcpy

#define ZS_CELLS      15										// 3 行 5 列，共 15 格 
#define ZS_FREE_BASE  6											// 3 个及以上 Scatter 固定 6 次免费 
#define ZS_WILD_MAX   6											// 常驻 Wild 最多 6 个 
#define ZS_FREE_PLAIN_AFTER 20									// 免费次数大于 20 后改用纯普通图标轴 
#define ZS_ROLL_NO_WILD 8										// 赠送轴：无 Wild。下标与 ComputerData 一致 
#define ZS_ROLL_PLAIN   9										// 赠送轴：无 Wild、Scatter、Bonus、加次图标 
#define ZS_WILD_BORN  3											// 开局从 Scatter 位置生出 3 个常驻 Wild

#define ZS_WILD       9											// Wild，只替代 0～8
#define ZS_SCATTER    10										// Scatter，触发免费 
#define ZS_PLUS1      12										// 免费轴 +1 次 
#define ZS_PLUS2      13										// 免费轴 +2 次 

/* 从空位池里随机拿走一格，并把它从池中删掉。 */
static uint8_t ZsTakePos(uint8_t* posVec, uint8_t* posSize)
{
	uint8_t idx;
	uint8_t pos;
	uint8_t j;
	idx = (uint8_t)JRandFrom(0, (uint32_t)(*posSize - 1));
	pos = posVec[idx];
	for (j = idx; j + 1 < *posSize; ++j)
		posVec[j] = posVec[j + 1];
	--(*posSize);
	return pos;
}

/* 奖金面值。总押注的 10～20 倍，单位是线注倍数。 */
static uint16_t ZsPrizeScore(uint8_t lineCount)
{
	return (uint16_t)(JRandFrom(10, 20) * lineCount);
}

/* 在空格上放奖金、倍数转盘或彩金转盘倍数。三种等概率。面值计入 BonusBet。 */
static void ZsPlaceFeature(RoundInfo_t* info, uint8_t pos, uint8_t lineCount)
{
	uint8_t kind;
	uint8_t mult;
	uint16_t score;

	kind = (uint8_t)JRandFrom(0, 2);
	if (kind == 0)
	{
		score = ZsPrizeScore(lineCount);
		info->BonusData[pos] = (uint16_t)(10000u + score);
		info->nBonusBet += score;
		return;
	}
	if (kind == 1)
	{
		mult = (uint8_t)JRandFrom(1, 5);
		score = (uint16_t)((uint32_t)mult * lineCount);
		info->BonusData[pos] = (uint16_t)(20000u + mult);
		info->nBonusBet += score;
		return;
	}
	mult = (uint8_t)JRandFrom(6, 11);
	score = (uint16_t)((uint32_t)mult * lineCount);
	info->BonusData[pos] = (uint16_t)(30000u + mult);
	info->nBonusBet += score;
}

/* move sticky wilds together, count unchanged */
static void ZsMoveWilds(uint8_t* sticky)
{
	uint8_t order[ZS_CELLS];
	uint8_t n = 0;
	uint8_t i;
	uint8_t k;
	uint8_t j;
	uint8_t tmp;

	for (i = 0; i < ZS_CELLS; ++i)
	{
		order[i] = i;
		if (sticky[i])
			++n;
	}

	for (i = ZS_CELLS - 1; i > 0; --i)
	{
		j = (uint8_t)JRandFrom(0, i);
		tmp = order[i];
		order[i] = order[j];
		order[j] = tmp;
	}

	memset(sticky, 0, ZS_CELLS);
	for (k = 0; k < n; ++k)
		sticky[order[k]] = 1;
}

void GameResult_3980_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)	
{																
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);	
}																

void GameResult_3980_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)	
{																
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);		
}																

void GameResult_3980_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)	
{																
#ifdef _DebugControlMode										
	if (inst == NULL)											
		return;													
	GameResult_DebugApplyFeature(info, inst, mxu, betVal, matrixBet, idVec, gameId, inst->gameConfig.header.Scatter, 3, inst->gameConfig.header.Bonus, 3);	
#else														
	(void)info; (void)inst; (void)mxu; (void)betVal; (void)matrixBet; (void)idVec; (void)gameId;	
#endif														
}																

void GameResult_3980_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)	
{																
	uint8_t sticky[ZS_CELLS];									// 常驻 Wild 所在格。1 表示有 
	uint8_t index;												// 当前生成到第几转，从 0 起 
	uint8_t n;													// 已经放上的出生 Wild 个数 
	uint8_t i;													// 格子下标 

	if (info == NULL || inst == NULL)							// 参数无效 
		return;													// 直接返回 
	memset(sticky, 0, sizeof(sticky));							
	n = 0;														// 还没放出生 Wild
	if (freeMxu != NULL)										
	{															
		for (i = 0; i < ZS_CELLS; ++i)							
		{													
			if (freeMxu->dataArray[i] == ZS_SCATTER && n < ZS_WILD_BORN)	// 这格是 Scatter，并且还没放满 3 个 
			{													
				sticky[i] = 1;									
				++n;											
			}													
		}														
	}														

	info->nFreeNum = ZS_FREE_BASE;		//固定6次						
	info->nFreeBet = 0;											
	index = 0;													
	while (index < info->nFreeNum && index < GE_MaxFreeNum)
	{															
		Matrix_u mxu;											// 本转停轮盘，不盖常驻 Wild
		Matrix_u payMxu;										// 盖上常驻 Wild 后的结算盘 
		uint16_t idVec[GE_MaxIDNum];							// 本转中奖线 
		uint8_t have;											// 位移之后已有的常驻个数 
		uint8_t haveBefore;										// 本转新 Wild 留下之前的个数 
		uint8_t stickyBefore[ZS_CELLS];							// 本转新 Wild 留下之前的常驻位置 
		uint8_t add;											// 本转要加的免费次数 
		uint8_t col;											// 中奖线写入下标 
		int8_t rollId;											// 本转使用的滚轴表号 
		int32_t win;											// 本转线奖倍数 

		ZsMoveWilds(sticky);									// 整组挪到新的不重叠位置 
		have = 0;												// 数位移后的常驻个数，再决定用哪条轴 
		for (i = 0; i < ZS_CELLS; ++i)							
		{														
			if (sticky[i])										
				++have;											
		}				

		//选择RollTable
		if (info->nFreeNum > ZS_FREE_PLAIN_AFTER)				// 次数已经大于 20，这一转不再加 Wild、不再加次 
			rollId = ZS_ROLL_PLAIN;								
		else if (have >= ZS_WILD_MAX)							// 常驻已经满 6 个，这一转不再滚出新 Wild
			rollId = ZS_ROLL_NO_WILD;							
		else													// 还没满 6 个，也还没过 20 次 
			rollId = inst->gameConfig.header.freeRollTableId;	
		NatureAlg_GenRndMxu(rollId, &mxu, inst->gameConfig.header.rowCount);	

		if (rollId == inst->gameConfig.header.freeRollTableId)	// 只有带 Wild 的免费轴才可能一次多出 
		{														
			uint8_t fresh = 0;									
			for (i = 0; i < ZS_CELLS; ++i)						
			{													
				if (mxu.dataArray[i] == ZS_WILD && !sticky[i])	
					++fresh;									
			}													
			if ((uint8_t)(have + fresh) > ZS_WILD_MAX)			// 留下会超过 6 个,整盘作废，改用无 Wild 轴 
			{													
				rollId = ZS_ROLL_NO_WILD;					
				NatureAlg_GenRndMxu(rollId, &mxu, inst->gameConfig.header.rowCount);
			}													
		}													
		haveBefore = have;										
		memcpy(stickyBefore, sticky, ZS_CELLS);				// 超过 25 次重转时用这份还原 
		for (i = 0; i < ZS_CELLS; ++i)							// 把没超上限的新 Wild 留下 
		{														
			if (mxu.dataArray[i] != ZS_WILD)					
				continue;										
			if (sticky[i])										
				continue;										
			if (have >= ZS_WILD_MAX)							
				break;										
			sticky[i] = 1;										
			++have;												
		}														

		add = 0;												// 本转加次从 0 起 
		for (i = 0; i < ZS_CELLS; ++i)							// 统计没被 Wild 盖住的加次图标 
		{														
			if (sticky[i])										
				continue;										
			if (mxu.dataArray[i] == ZS_PLUS1)					
				add = (uint8_t)(add + 1);					
			else if (mxu.dataArray[i] == ZS_PLUS2)				
				add = (uint8_t)(add + 2);						
		}														
		if ((uint16_t)info->nFreeNum + add > GE_MaxFreeNum)		// 加上去会超过 25 次,整盘作废，改用只含 0～8 的轴 
		{														
			memcpy(sticky, stickyBefore, ZS_CELLS);				// 这一转新留下的 Wild 也一起丢掉 
			have = haveBefore;									// 常驻个数回到停轮前 
			add = 0;											
			rollId = ZS_ROLL_PLAIN;								
			NatureAlg_GenRndMxu(rollId, &mxu, inst->gameConfig.header.rowCount);	
		}														
		Matrix_u_copy(&payMxu, &mxu);							
		for (i = 0; i < ZS_CELLS; ++i)							
		{														
			if (sticky[i])										
				payMxu.dataArray[i] = ZS_WILD;					
		}														
		info->nFreeNum = (uint8_t)(info->nFreeNum + add);		

		win = (int32_t)computeLineWins_Defaults(&payMxu, idVec, &inst->gameConfig, gameId);	
		info->FreeBetArray[index] = (uint32_t)win;			
		info->nFreeBet += (uint32_t)win;						
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index]));
		for (col = 0; col < payMxu.idVecSize && col < GE_MaxIDNum; ++col)	
			info->FreeIDVec[index][col] = idVec[col];			
		memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum);	
		for (i = 0; i < ZS_CELLS; ++i)							
			info->WildPosArray[index][i] = sticky[i] ? 1 : 0;	
		Matrix_u_copy(&info->pFreeMxu[index], &mxu);			
		++index;												
	}															
}																

void GameResult_3980_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	uint8_t posVec[ZS_CELLS];
	uint8_t posSize;
	uint8_t i;
	uint8_t prizeCount;
	uint8_t lineCount;
	uint8_t pos;

	(void)betVal;
	(void)bonusMxu;
	(void)gameId;
	if (info == NULL || inst == NULL)
		return;
	lineCount = inst->gameConfig.header.lineCount;
	memset(info->BonusData, 0, sizeof(info->BonusData));
	memset(info->ChestEvt, 0, sizeof(info->ChestEvt));
	info->nChestEvt = 0;
	info->nBonusBet = 0;
	info->nBonusType = 0;
	info->BlindSymbol = 0;

	posSize = ZS_CELLS;
	for (i = 0; i < posSize; ++i)
		posVec[i] = i;
	if (posSize > 1)
	{
		prizeCount = (uint8_t)JRandFrom(1, (uint32_t)(posSize - 1));
		for (i = 0; i < prizeCount; ++i)
		{
			pos = ZsTakePos(posVec, &posSize);
			ZsPlaceFeature(info, pos, lineCount);
		}
	}
}

void GameResult_3980_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	uint8_t posVec[ZS_CELLS];
	uint8_t posSize;
	uint8_t i;
	uint8_t jpCount;
	uint8_t prizeCount;
	uint8_t lineCount;
	uint8_t pos;

	(void)betVal;
	(void)jackpotMxu;
	(void)gameId;
	if (info == NULL || inst == NULL)
		return;
	lineCount = inst->gameConfig.header.lineCount;
	memset(info->BonusData, 0, sizeof(info->BonusData));
	memset(info->ChestEvt, 0, sizeof(info->ChestEvt));
	info->nChestEvt = 0;
	info->nBonusBet = 0;
	info->nBonusType = 0;
	info->BlindSymbol = 0;

	posSize = ZS_CELLS;
	for (i = 0; i < posSize; ++i)
		posVec[i] = i;

	jpCount = info->nJPCount;
	if (jpCount > GAME_Local_JP_MAX)
		jpCount = GAME_Local_JP_MAX;
	if (jpCount >= posSize)
		jpCount = (uint8_t)(posSize - 1);
	for (i = 0; i < jpCount; ++i)
	{
		pos = ZsTakePos(posVec, &posSize);
		info->BonusData[pos] = (uint16_t)(40000u + info->JPTypeArray[i]);
	}

	if (posSize > 1)
	{
		prizeCount = (uint8_t)JRandFrom(1, (uint32_t)(posSize - 1));
		for (i = 0; i < prizeCount; ++i)
		{
			pos = ZsTakePos(posVec, &posSize);
			ZsPlaceFeature(info, pos, lineCount);
		}
	}
}

void GameResult_3980_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)	// 把一局结果写到下发结构 
{																// 函数入口 
	uint8_t i;													// 拷贝下标 
	if (pRes == NULL || info == NULL || Mxu == NULL || idVec == NULL)	// 参数无效 
		return;													// 不写 
	pRes->resType = resType;									// 结果类型 
	Matrix_u_copy(&pRes->matrix, Mxu);							// 触发盘或普通盘 
	for (i = 0; i < Mxu->idVecSize && i < GE_MaxIDNum; ++i)		// 拷贝中奖线 
		pRes->IDVec[i] = idVec[i];								// 万千位线号，百位连数，十个位图标 

	if (resType == RT_FreeWin)									// 免费触发局
	{															// 写免费汇总 
		pRes->nTotalFreeBet = (int32_t)info->nFreeBet;			// 各转线奖合计 
		pRes->nTotalFreeTime = info->nFreeNum;					// 含 +1、+2 之后的总次数 
		pRes->matrix.idVecSize = Mxu->idVecSize;				// 触发局中奖线条数 
		for (i = 0; i < GE_MaxFreeNum; ++i)						// 每一转的倍数 
			pRes->FreeBetArray[i] = (int32_t)info->FreeBetArray[i];	// 没转到的位置保持 0
	}															// 免费汇总写完 
	else if (resType == RT_BonusWin || resType == RT_Jackpot)	// 神殿宝藏或彩金 
	{															// 写宝藏盘 
		pRes->nBonusBet = (int32_t)info->nBonusBet;				// 奖金和倍数奖合计，不含本地彩金 
		pRes->nBonusType = info->nBonusType;					// 宝藏类型，宙斯未另分档 
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol;			// 结束时剩余次数，JSON 字段 RespinsLeft
		for (i = 0; i < GE_BonusDataMaxNum; ++i)				// 拷贝格子编码 
			pRes->BonusData[i] = info->BonusData[i];			// 只用前 15 格 
		pRes->nChestEvt = info->nChestEvt;						// 过程条数 
		for (i = 0; i < GE_ChestEvtMax; ++i)					// 拷贝过程 
			pRes->ChestEvt[i] = info->ChestEvt[i];				// 一条 int32
		pRes->matrix.idVecSize = Mxu->idVecSize;				// 触发局中奖线条数 
		if (resType == RT_Jackpot)								// 本地彩金单独下发 
		{														// 写奖池结果 
			pRes->nJPCount = info->nJPCount;					// 本局彩金个数 
			for (i = 0; i < GAME_Local_JP_MAX; ++i)				// 三档都拷过去 
			{													// 循环体 
				pRes->JPBetArray[i] = info->JPBetArray[i];		// 金额 
				pRes->JPTypeArray[i] = info->JPTypeArray[i];	// 0 Major，1 Minor，2 Mini
			}													// 三档拷完 
			pRes->nTotalJackpotBet = info->nTotalJackpotBet;	// 彩金金额合计 
		}														// 彩金字段写完 
	}															// 宝藏字段写完 
}																// 函数结束 

void GameResult_3980_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)	// 把某一转免费写成赠送局
{																
	uint8_t i;													
	uint8_t lineNum = 0;										
	if (pRes == NULL || info == NULL)							
		return;													
	if (freeIdx < 0 || freeIdx >= GE_MaxFreeNum)				
		return;													
	OutResult_reset(pRes);										
	pRes->resType = (info->FreeBetArray[freeIdx] > 0) ? RT_Win : RT_Lose;	
	Matrix_u_copy(&pRes->matrix, &info->pFreeMxu[freeIdx]);		
	pRes->nMatrixBet = (int32_t)info->FreeBetArray[freeIdx];	
	for (i = 0; i < GE_MaxIDNum; ++i)							
	{															
		pRes->IDVec[i] = info->FreeIDVec[freeIdx][i];			
		if (pRes->IDVec[i] != 0)								
			lineNum = (uint8_t)(i + 1);							
	}															
	pRes->matrix.idVecSize = lineNum;							
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray));	
}																

int8_t* OutResToJson_3980(OutResult_t* outRes, GameInstance_t* inst)	// 结果转 JSON
{																// 函数入口 
	char* strRes;												// JSON 缓冲 
	size_t used = 0;											// 已写入长度 
	int8_t* idVecStr = NULL;									// 中奖线文本 
	int8_t* matrixStr = NULL;									// 盘面文本 
	int8_t cells;												// 盘面格数 

	if (outRes == NULL || inst == NULL)							// 参数无效 
		return NULL;											// 没有 JSON
	strRes = (char*)malloc(4096);								// 宝藏过程可能较长，留 4K
	if (strRes == NULL)											// 分配失败 
		return NULL;											// 没有 JSON
	cells = (int8_t)inst->gameConfig.header.wheelChessNum;		// 宙斯 15 格 
	strRes[0] = '\0';											// 缓冲先置空 
	append_format(strRes, 4096, &used, "{");					// 对象开始 
	append_format(strRes, 4096, &used, "\"OpenType\":%d,", outRes->openType);	// 0 普通开奖，1 赠送 
	append_format(strRes, 4096, &used, "\"ResultType\":%d,", outRes->resType);	// 0 输，1 盈，2 免费，3 宝藏，4 彩金 
	idVecStr = ArrayU16ToString(outRes->IDVec, GE_MaxIDNum, 0);	// 中奖线转文本，0 不保留 
	append_format(strRes, 4096, &used, "\"IDVec\":%s,", idVecStr ? (const char*)idVecStr : "[]");	// 没有线就是空数组 
	matrixStr = ByteArrayToString(outRes->matrix.dataArray, cells);	// 盘面转文本 
	append_format(strRes, 4096, &used, "\"Matrix\":%s,", matrixStr ? (const char*)matrixStr : "[]");	// 先行后列 

	if (outRes->resType == RT_FreeWin)							// 免费触发局才带汇总 
	{															// 写免费字段 
		int8_t* freeBetStr;										// 每转倍数文本 
		append_format(strRes, 4096, &used, "\"TotalFreeBet\":%d,", outRes->nTotalFreeBet);	// 免费线奖合计 
		append_format(strRes, 4096, &used, "\"TotalFreeTime\":%d,", outRes->nTotalFreeTime);	// 含加次后的总次数 
		freeBetStr = ArrayToString((int32_t*)outRes->FreeBetArray, outRes->nTotalFreeTime, 1);	// 0 也保留 
		append_format(strRes, 4096, &used, "\"FreeBetArray\":%s,", freeBetStr ? (const char*)freeBetStr : "[]");	// 每一转的倍数 
		free(freeBetStr);										// 释放临时文本 
	}															// 免费字段写完 
	if (outRes->openType == OT_Give)							// 赠送局带这一转的 Wild 位置 
	{															// 写 WildPos
		int32_t wilds[ZS_CELLS];								// 转成 int32 再输出 
		int8_t* wildStr;										// 位置文本 
		uint8_t i;												// 格子下标 
		for (i = 0; i < ZS_CELLS; ++i)							// 15 格 
			wilds[i] = outRes->WildPosArray[i];				// 0 没有，1 有常驻 Wild
		wildStr = ArrayToString(wilds, ZS_CELLS, 1);			// 0 也保留 
		append_format(strRes, 4096, &used, "\"WildPos\":%s,", wildStr ? (const char*)wildStr : "[]");	// 与 Matrix 同序 
		free(wildStr);											// 释放临时文本 
	}															// WildPos 写完 
	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot)	// 宝藏和彩金都带格子 
	{															// 写宝藏字段 
		int8_t* bonusStr;										// 格子编码文本 
		int8_t* chestStr;										// 过程文本 
		append_format(strRes, 4096, &used, "\"BonusBet\":%d,", outRes->nBonusBet);	// 不含本地彩金 
		append_format(strRes, 4096, &used, "\"RespinsLeft\":%d,", outRes->BlindSymbol);	// 结束时剩余次数 
		bonusStr = ArrayU16ToString(outRes->BonusData, cells, 1);	// 15 格，0 也保留 
		append_format(strRes, 4096, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");	// 万位种类，千百位轮次，个十位档位 
		free(bonusStr);											// 释放临时文本 
		chestStr = ArrayToString((int32_t*)outRes->ChestEvt, outRes->nChestEvt, 1);	// 只输出有效条数 
		append_format(strRes, 4096, &used, "\"ChestEvt\":%s,", chestStr ? (const char*)chestStr : "[]");	// 一条 int32
		free(chestStr);											// 释放临时文本 
	}															// 宝藏字段写完 
	if (outRes->resType == RT_Jackpot)							// 彩金再带奖池 
	{															// 写彩金字段 
		int8_t* jpTypeStr;										// 类型文本 
		int8_t* jpBetStr;										// 金额文本 
		jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);	// 按实际个数 
		jpBetStr = ArrayToString((int32_t*)outRes->JPBetArray, outRes->nJPCount, 1);	// 金额 
		append_format(strRes, 4096, &used, "\"JPCount\":%d,", outRes->nJPCount);	// 个数 
		append_format(strRes, 4096, &used, "\"JPTypeArray\":%s,", jpTypeStr ? (const char*)jpTypeStr : "[]");	// 0 Major，1 Minor，2 Mini
		append_format(strRes, 4096, &used, "\"JPBetArray\":%s,", jpBetStr ? (const char*)jpBetStr : "[]");	// 本地彩金金额 
		append_format(strRes, 4096, &used, "\"TotalJackpotBet\":%d,", outRes->nTotalJackpotBet);	// 彩金合计 
		free(jpTypeStr);										// 释放类型文本 
		free(jpBetStr);											// 释放金额文本 
	}															// 彩金字段写完 
	append_format(strRes, 4096, &used, "\"TotalBet\":%d", outRes->nMatrixBet);	// 本局线奖倍数。免费和宝藏触发局通常是触发盘的线奖 
	append_format(strRes, 4096, &used, "}");					// 对象结束 
	free(idVecStr);												// 释放中奖线文本 
	free(matrixStr);											// 释放盘面文本 
	return (int8_t*)strRes;										// 调用方负责释放 
}																// 函数结束 

void OutResToSenv_3980(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)	// 结果转二进制序列 
{																// 函数入口 
	int32_t pos = 0;											// 当前写入下标 
	int32_t i;													// 拷贝下标 
	uint8_t cells;												// 盘面格数 
	if (outRes == NULL || inst == NULL || res == NULL)			// 参数无效 
		return;													// 不写 
	cells = inst->gameConfig.header.wheelChessNum;				// 宙斯 15 格 
	res[pos++] = (int32_t)gameId;								// 游戏号 3980
	res[pos++] = (int32_t)outRes->openType;						// 0 普通开奖，1 赠送 
	res[pos++] = (int32_t)outRes->resType;						// 结果类型 
	res[pos++] = outRes->matrix.idVecSize;						// 中奖线条数 
	res[pos++] = outRes->nMatrixBet;							// 本局线奖倍数 
	res[pos++] = cells;											// 后面盘面的长度 
	for (i = 0; i < outRes->matrix.idVecSize && i < GE_MaxIDNum; ++i)	// 按条数写中奖线 
		res[pos++] = outRes->IDVec[i];							// 线号编码 
	for (i = 0; i < cells && i < GE_WheelChessMaxNum; ++i)		// 写盘面 
		res[pos++] = outRes->matrix.dataArray[i];				// 先行后列 

	if (outRes->resType == RT_FreeWin)							// 免费触发局
	{															// 写免费汇总 
		res[pos++] = outRes->nTotalFreeTime;					// 总次数 
		res[pos++] = outRes->nTotalFreeBet;						// 总倍数 
		for (i = 0; i < outRes->nTotalFreeTime && i < GE_MaxFreeNum; ++i)	// 每一转 
			res[pos++] = outRes->FreeBetArray[i];				// 该转线奖倍数 
	}															// 免费汇总写完 
	if (outRes->openType == OT_Give)							// 赠送局
	{															// 写 Wild 位置 
		for (i = 0; i < ZS_CELLS; ++i)							// 15 格 
			res[pos++] = outRes->WildPosArray[i];				// 0 没有，1 有 
	}															// Wild 位置写完 
	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot)	// 宝藏或彩金 
	{															// 写宝藏盘 
		res[pos++] = outRes->nBonusBet;							// 不含本地彩金 
		res[pos++] = outRes->BlindSymbol;						// 剩余重转次数 
		for (i = 0; i < cells && i < GE_BonusDataMaxNum; ++i)	// 15 格编码 
			res[pos++] = outRes->BonusData[i];					// 万位种类，千百位轮次，个十位档位 
		res[pos++] = outRes->nChestEvt;							// 过程条数 
		for (i = 0; i < outRes->nChestEvt && i < GE_ChestEvtMax; ++i)	// 有效过程 
			res[pos++] = (int32_t)outRes->ChestEvt[i];			// 一条 int32
	}															// 宝藏盘写完 
	if (outRes->resType == RT_Jackpot)							// 彩金 
	{															// 写奖池 
		res[pos++] = outRes->nJPCount;							// 个数 
		for (i = 0; i < GAME_Local_JP_MAX; ++i)					// 类型按数组容量写满 
			res[pos++] = outRes->JPTypeArray[i];				// 0 Major，1 Minor，2 Mini
		for (i = 0; i < GAME_Local_JP_MAX; ++i)					// 金额同样写满 
			res[pos++] = outRes->JPBetArray[i];					// 未用的位置是 0
		res[pos++] = outRes->nTotalJackpotBet;					// 彩金合计 
	}															// 奖池写完 
}																// 函数结束 

#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"
#include <stdlib.h>
#include <string.h>

#define GD_WILD  9
#define GD_PRIZE 11

/* 免费选项：次数，以及该选项里 Wild 连线共用的三个倍数。进免费时后端等概率抽一档，不由前端选择。 */
static const uint8_t gFreeSpins[5] = { 20, 15, 10, 7, 5 };
static const uint8_t gFreeMul[5][3] = {
	{ 2, 3, 5 },
	{ 3, 5, 8 },
	{ 5, 8, 10 },
	{ 8, 10, 15 },
	{ 10, 15, 25 }
};

static uint8_t GdFaceTier(void)
{
	static const uint8_t face[6] = { 1, 2, 3, 5, 8, 10 };
	return face[JRandFrom(0, 5)];
}

/* 万位类型，千百是次数，个十是档位。写入的次数最多 99，循环里的 played 不在这里停。 */
static uint16_t GdCellCode(uint32_t tag, uint8_t played, uint8_t tier)
{
	uint32_t roundNo = played;
	if (roundNo > 99u)
		roundNo = 99u;
	return (uint16_t)(tag * 10000u + roundNo * 100u + tier);
}

static uint8_t GdIsVaultSymbol(uint8_t sym)
{
	return (uint8_t)(sym == GD_PRIZE);
}

static uint8_t GdCountEmpty(const uint8_t* locked, uint8_t openCells)
{
	uint8_t n = 0;
	uint8_t i;
	for (i = 0; i < openCells; ++i)
	{
		if (!locked[i])
			++n;
	}
	return n;
}

static uint8_t GdPickEmpty(const uint8_t* locked, uint8_t openCells)
{
	uint8_t slot[GE_BonusDataMaxNum];
	uint8_t n = 0;
	uint8_t i;
	for (i = 0; i < openCells; ++i)
	{
		if (!locked[i])
			slot[n++] = i;
	}
	if (n == 0)
		return 0xFF;
	return slot[JRandFrom(0, (uint32_t)n - 1)];
}

static uint32_t GdScoreWildMul(Matrix_u* mxu, uint16_t* idVec, SlotGameConfig_t* gameConfig, GameInstanceId_t gameId, uint8_t mul, int8_t* wildMark)
{
	uint32_t total = 0;
	uint8_t line;
	uint8_t idVecCount = 0;
	CheckOnLineResult_t clr;

	if (mxu == NULL || idVec == NULL || gameConfig == NULL) return 0;
	for (line = 0; line < gameConfig->header.lineCount; ++line)
		idVec[line] = 0;

	for (line = 0; line < gameConfig->header.lineCount; ++line)
	{
		uint32_t odds;
		CheckOnLineResult_Init(&clr);
		checkOnLine_Defaults(mxu, line, &clr, gameConfig);
		if (!clr.bIsEliminate)
			continue;
		odds = GET_BET_VALUE(gameConfig->header.id, clr.nAvailChessType, clr.nEliminateNum - 2);
		if (clr.bHasWild && mul > 1)
			odds *= mul;
		total += odds;
		idVec[idVecCount++] = (uint16_t)(((uint32_t)line * 1000u) + ((uint32_t)clr.nEliminateNum * 100u) + clr.nAvailChessType);
		if (wildMark != NULL && clr.bHasWild)
		{
			uint8_t k;
			for (k = 0; k < clr.nEliminateNum && k < COL_MAX; ++k)
			{
				if (mxu->dataArray[clr.posVec[k]] == gameConfig->header.Wild)
					wildMark[clr.posVec[k]] = (int8_t)mul;
			}
		}
	}
	mxu->idVecSize = idVecCount;
	if (total > 0)
		mxu->resultType = RT_Win;
	return total;
}

void GameResult_3990_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3990_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3990_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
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
		need = 3;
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
		need = JRandFrom(4, 6);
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
		need = JRandFrom(4, 6);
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

void GameResult_3990_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	uint8_t option = (uint8_t)JRandFrom(0, 4); // 后端概率抽一档：20/15/10/7/5 次
	uint8_t index; // 当前生成到第几局免费
	uint16_t idVec[GE_MaxIDNum]; // 本局中奖线编码，算完再拷进结果

	info->BlindSymbol = (int8_t)option; // 记下所选免费档
	info->nFreeNum = gFreeSpins[option]; // 该档对应的免费次数
	info->nFreeBet = 0; // 免费总赢分先清零

	// 逐局生成免费转
	for (index = 0; index < info->nFreeNum; ++index) 
	{
		Matrix_u mxu; // 本局盘面
		uint8_t mul = gFreeMul[option][JRandFrom(0, 2)]; // 在该档三个倍数里随机一个
		int32_t win; // 本局赢分

		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount); // 用免费滚轮表转出盘面
		memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum); // 本局 Wild 位置标记先清掉
		win = (int32_t)GdScoreWildMul(&mxu, idVec, &inst->gameConfig, gameId, mul, info->WildPosArray[index]); // 算线奖，带 Wild 的线乘本局倍数，并标出 Wild 格
		info->nGoldBullCount[index] = mul; // 记下本局 Wild 倍数
		info->FreeBetArray[index] = (uint32_t)win; // 记下本局赢分
		info->nFreeBet += (uint32_t)win; // 累加到免费总赢分
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index])); // 本局中奖线记录先清零
		{
			uint8_t n; // 中奖线拷贝下标
			for (n = 0; n < mxu.idVecSize && n < GE_MaxIDNum; ++n) // 按实际条数拷贝，不超过容量
				info->FreeIDVec[index][n] = idVec[n]; // 写入本局中奖线
		}
		Matrix_u_copy(&info->pFreeMxu[index], &mxu); // 保存本局盘面
	}
}

void GameResult_3990_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	uint8_t locked[GE_BonusDataMaxNum]; // 40 格里哪些已经有图标
	uint8_t i; // 格子下标，按行优先，一行 5 格
	uint8_t spins; // 剩余次数，有新图标就回到 3
	uint8_t filled; // 40 格是否都已有图标
	uint8_t triggerCells; // 触发盘格子数，最多 15
	uint8_t brought; // 带入的奖金个数
	uint8_t initialRows; // 开局就解锁的行数
	uint8_t openRows; // 当前已解锁行数
	uint8_t newCount; // 彩金游戏里新落下的图标数，不含带入
	uint8_t openCells; // 已解锁行的格子数
	uint8_t lineCount; // 线数，金额按线数放大
	uint8_t played; // 已经转过的次数，带入格不计入

	triggerCells = inst->gameConfig.header.wheelChessNum; // 触发盘只有普通的 3 行
	lineCount = inst->gameConfig.header.lineCount; // 取线数
	memset(locked, 0, sizeof(locked)); // 40 格先都当空位
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 每格编码先清零
	info->nBonusBet = 0; // 宝库总赢分先清零
	info->nBonusType = 1; // 标记为皇家宝库
	info->nJPCount = 0; // 这里只出每格金额，不单列彩金笔数
	brought = 0; // 带入个数从触发盘现数

	// 第 1～3 行原位继承
	for (i = 0; i < triggerCells; ++i) 
	{
		uint8_t sym = bonusMxu->dataArray[i]; // 该格图标
		uint8_t tier; // 奖金档位 1/2/3/5/8/10
		if (!GdIsVaultSymbol(sym)) // 不是奖金
			continue; // 空位留给后面重转
		locked[i] = 1; // 带入的图标锁在原位
		++brought; // 计入带入个数
		tier = GdFaceTier(); // 随机一档
		info->BonusData[i] = GdCellCode(1u, 0, tier); // 带入次数写 0，例如档位 10 是 10010
		info->nBonusBet += (uint32_t)tier * lineCount; // 赢分按档位乘线数
	}

	if (brought <= 8) // 4～8 个：先开 3 行
		initialRows = 3;
	else if (brought <= 12) // 9～12 个：先开 4 行
		initialRows = 4;
	else // 13 个及以上：先开 5 行
		initialRows = 5;
	openRows = initialRows; // 多开的行一开始是空的
	newCount = 0; // 解锁只数新落下的图标
	spins = 3; // 初始 3 次
	played = 0; // 还没开始转
	filled = 0; // 第一转前 40 格还没铺满

	while (spins > 0 && filled == 0) // 次数用完，或 40 格铺满，就停
	{
		uint8_t landed = 0; // 本转有没有新图标
		filled = 1; // 先假设已经铺满，扫到空位再改回 0
		openCells = (uint8_t)(openRows * COL_MAX); // 只转已解锁的行
		++played; // 当前是第几次重转
		--spins; // 消耗一次
		for (i = 0; i < openCells; ++i) // 未锁定的空格各自掷一次
		{
			uint32_t roll;
			uint8_t tier; // 奖金档位
			if (locked[i]) // 已有图标的格子保持原值
				continue;
			roll = JRandFrom(0, 10000);
			if (roll < 9000) // 70% 不落图标
				continue;
			landed = 1; // 本转有新图标
			locked[i] = 1; // 新图标停在该格
			++newCount; // 累计新图标，用于解锁
			tier = GdFaceTier(); // 随机一档
			info->BonusData[i] = GdCellCode(1u, played, tier); // 例如第 12 转档位 5 是 11205
			info->nBonusBet += (uint32_t)tier * lineCount; // 赢分按档位乘线数
		}
		if (landed) // 本转落下过新图标
			spins = 3; // 剩余次数回到 3
		while (openRows < 8 && newCount >= (uint8_t)((openRows - initialRows + 1) * 4)) // 每多 4 个新图标开下一行
			++openRows; // 新开的行下一转才开始落图标
		for (i = 0; i < GE_BonusDataMaxNum; ++i) // 40 格都有图标才算铺满
		{
			if (!locked[i]) // 还有空位或未解锁的行
				filled = 0;
		}
	}

	info->BlindSymbol = 0; // 本函数不回传档位
}

void GameResult_3990_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	uint8_t locked[GE_BonusDataMaxNum]; // 40 格里哪些已经有图标
	uint8_t jpUsed[GAME_Local_JP_MAX]; // 这枚彩金是否已经落下
	uint8_t jpRound[GAME_Local_JP_MAX]; // 计划在第几次重转落下
	uint8_t i; // 格子下标
	uint8_t k; // 彩金下标，对应 JPTypeArray 的顺序
	uint8_t spins; // 剩余次数，有新图标就回到 3
	uint8_t filled; // 40 格是否都已有图标
	uint8_t played; // 已经转过的次数
	uint8_t triggerCells; // 触发盘格子数，最多 15
	uint8_t brought; // 带入的奖金个数
	uint8_t initialRows; // 开局就解锁的行数
	uint8_t openRows; // 当前已解锁行数
	uint8_t newCount; // 新落下的图标数，含彩金，不含带入
	uint8_t openCells; // 已解锁行的格子数
	uint8_t lineCount; // 线数，奖金按线数放大
	uint8_t jpCount; // 本局必须落下的彩金个数

	(void)betVal; // 彩金金额已在 JPBetArray
	(void)gameId; // 不按游戏号分支
	if (info == NULL || inst == NULL || jackpotMxu == NULL) return; // 参数不齐直接返回

	triggerCells = inst->gameConfig.header.wheelChessNum; // 触发盘只有普通的 3 行
	if (triggerCells > GE_WheelChessMaxNum) // 矩阵本身不超过 15 格
		triggerCells = GE_WheelChessMaxNum; // 多出来的不读
	lineCount = inst->gameConfig.header.lineCount; // 取线数
	memset(locked, 0, sizeof(locked)); // 40 格先都当空位
	memset(jpUsed, 0, sizeof(jpUsed)); // 彩金都还没落下
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 每格金额先清零
	info->nBonusBet = 0; // 只累计奖金，不含彩金金额
	info->nBonusType = 1; // 标记为皇家宝库

	jpCount = info->nJPCount; // 个数用开奖已经决定的值
	if (jpCount > GAME_Local_JP_MAX) // 不超过本地彩金档位数
		jpCount = GAME_Local_JP_MAX; // 超出部分不落
	for (k = 0; k < jpCount; ++k) // 给每枚彩金排一个出现轮次
		jpRound[k] = (uint8_t)JRandFrom(1, 6); // 计划落在第 1～6 转，来不及就在结束前补上

	brought = 0; // 带入个数从触发盘现数
	for (i = 0; i < triggerCells; ++i) // 第 1～3 行原位继承奖金
	{
		uint8_t sym = jackpotMxu->dataArray[i]; // 该格图标
		uint8_t tier; // 奖金档位 1/2/3/5/8/10
		if (!GdIsVaultSymbol(sym)) // 不是奖金
			continue; // 空位留给后面重转和彩金
		locked[i] = 1; // 带入的奖金锁在原位
		++brought; // 计入带入个数
		tier = GdFaceTier(); // 随机一档
		info->BonusData[i] = GdCellCode(1u, 0, tier); // 带入次数写 0，例如档位 10 是 10010
		info->nBonusBet += (uint32_t)tier * lineCount; // 赢分按档位乘线数，不含彩金
	}

	if (brought <= 8) // 4～8 个：先开 3 行
		initialRows = 3;
	else if (brought <= 12) // 9～12 个：先开 4 行
		initialRows = 4;
	else // 13 个及以上：先开 5 行
		initialRows = 5;
	openRows = initialRows; // 多开的行一开始是空的
	newCount = 0; // 解锁只数新落下的图标
	spins = 3; // 初始 3 次
	played = 0; // 还没开始转
	filled = 0; // 第一转前 40 格还没铺满

	while (spins > 0 && filled == 0) // 次数用完，或 40 格铺满，就停
	{
		uint8_t landed = 0; // 本转有没有新图标
		uint8_t jpLeft = 0; // 还没落下的彩金个数
		uint8_t empty; // 已解锁行里的空格数
		uint8_t force; // 本转是否要把剩余彩金全部落下
		filled = 1; // 先假设已经铺满，扫到空位再改回 0
		++played; // 当前是第几次重转
		--spins; // 消耗一次
		openCells = (uint8_t)(openRows * COL_MAX); // 只转已解锁的行
		for (k = 0; k < jpCount; ++k) // 统计未落彩金
		{
			if (!jpUsed[k])
				++jpLeft;
		}
		empty = GdCountEmpty(locked, openCells); // 数空格
		force = (uint8_t)(empty <= jpLeft || spins == 0); // 空格只够彩金，或次数用尽时必须出完
		for (k = 0; k < jpCount; ++k) // 按原顺序把本转该出的彩金放到空格上
		{
			uint8_t pos; // 落到的格子
			if (jpUsed[k]) // 已经落下
				continue;
			if (!force && jpRound[k] != played) // 不是本转计划，也不是强制清尾
				continue;
			pos = GdPickEmpty(locked, openCells); // 在已解锁空格里随机一格
			if (pos == 0xFF) // 没有空格
				break;
			locked[pos] = 1; // 彩金停在该格
			info->BonusData[pos] = GdCellCode(3u, played, info->JPTypeArray[k]); // 例如第 2 转 Minor 是 30201，金额仍在 JPBetArray
			jpUsed[k] = 1; // 这枚已经出现
			landed = 1; // 本转有新图标
			++newCount; // 彩金也计入解锁
		}
		for (i = 0; i < openCells; ++i) // 剩下的空格掷奖金
		{
			uint32_t roll; // 0～10000 的落点
			uint8_t tier; // 奖金档位
			jpLeft = 0; // 重转前再数一次未落彩金
			if (locked[i]) // 已有图标的格子保持原值
				continue;
			for (k = 0; k < jpCount; ++k) // 统计还没落下的彩金
			{
				if (!jpUsed[k])
					++jpLeft;
			}
			if (GdCountEmpty(locked, openCells) <= jpLeft) // 空格留给剩余彩金
				break;
			roll = JRandFrom(0, 10000); // 掷点
			if (roll < 7000) // 70% 不落图标
				continue;
			landed = 1; // 本转有新图标
			locked[i] = 1; // 奖金停在该格
			++newCount; // 累计新图标，用于解锁
			tier = GdFaceTier(); // 随机一档
			info->BonusData[i] = GdCellCode(1u, played, tier); // 例如第 12 转档位 5 是 11205
			info->nBonusBet += (uint32_t)tier * lineCount; // 赢分按档位乘线数
		}
		if (landed) // 本转落下过新图标
			spins = 3; // 剩余次数回到 3
		while (openRows < 8 && newCount >= (uint8_t)((openRows - initialRows + 1) * 4)) // 每多 4 个新图标开下一行
			++openRows; // 新开的行下一转才开始落图标
		for (i = 0; i < GE_BonusDataMaxNum; ++i) // 40 格都有图标才算铺满
		{
			if (!locked[i]) // 还有空位或未解锁的行
				filled = 0;
		}
	}

	info->BlindSymbol = 0; // 本函数不回传档位
}

void GameResult_3990_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
{
	uint8_t i;

	if (pRes == NULL || info == NULL || Mxu == NULL || idVec == NULL) return;
	pRes->resType = (uint8_t)resType; // 结果类型
	Matrix_u_copy(&pRes->matrix, Mxu); // 触发盘
	for (i = 0; i < Mxu->idVecSize && i < GE_MaxIDNum; ++i) // 触发局中奖线
		pRes->IDVec[i] = idVec[i];

	if (resType == RT_FreeWin) // 免费触发：档位和每一转的 Wild 倍数
	{
		pRes->nTotalFreeBet = (int32_t)info->nFreeBet; // 免费总赢分
		pRes->nTotalFreeTime = info->nFreeNum; // 免费次数
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol; // 抽中的免费档 0～4
		memset(pRes->BonusData, 0, sizeof(pRes->BonusData)); // 这局不用宝库格，前 n 格改记每转倍数
		for (i = 0; i < GE_MaxFreeNum; ++i)
		{
			pRes->FreeBetArray[i] = (int32_t)info->FreeBetArray[i]; // 第 i 转赢分
			if (i < info->nFreeNum)
				pRes->BonusData[i] = info->nGoldBullCount[i]; // 第 i 转 Wild 倍数
		}
	}
	else if (resType == RT_BonusWin || resType == RT_Jackpot) // 皇家宝库，固定 40 格
	{
		pRes->nBonusBet = (int32_t)info->nBonusBet; // 奖金合计，不含彩金金额
		pRes->nBonusType = (uint8_t)info->nBonusType; // 宝库标记
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol;
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i]; // 40 格编码，万位是类型
		pRes->nJPCount = info->nJPCount; // 彩金个数，纯奖金局为 0
		for (i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			pRes->JPTypeArray[i] = info->JPTypeArray[i];
			pRes->JPBetArray[i] = info->JPBetArray[i];
		}
		pRes->nTotalJackpotBet = info->nTotalJackpotBet;
	}
}

void GameResult_3990_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
{
	uint8_t i;
	uint8_t resType;

	if (pRes == NULL || info == NULL) return;
	if (freeIdx < 0 || freeIdx >= GE_MaxFreeNum) return;
	OutResult_reset(pRes);
	resType = (info->FreeBetArray[freeIdx] > 0) ? (uint8_t)RT_Win : (uint8_t)RT_Lose; // 本转有赢分就是赢
	Matrix_u_copy(&pRes->matrix, &info->pFreeMxu[freeIdx]); // 本转盘面
	pRes->nMatrixBet = (int32_t)info->FreeBetArray[freeIdx]; // 本转赢分
	for (i = 0; i < GE_MaxIDNum; ++i)
		pRes->IDVec[i] = info->FreeIDVec[freeIdx][i]; // 本转中奖线
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray)); // Wild 格子上的倍数
	pRes->nGoldBullCount = info->nGoldBullCount[freeIdx]; // 本转所有 Wild 连线共用的倍数
	pRes->BlindSymbol = (uint8_t)info->BlindSymbol; // 整段免费的档位
	pRes->resType = resType;
}

int8_t* GameResult_3990_OutResToJson(OutResult_t* outRes, GameInstance_t* inst)
{
	char* strRes;
	size_t used = 0;
	int8_t* idVecStr;
	int8_t* matrixStr;
	int8_t* extraStr;
	uint8_t cells;

	if (outRes == NULL || inst == NULL) return NULL;
	strRes = (char*)malloc(2048);
	if (strRes == NULL) return NULL;
	strRes[0] = '\0';
	cells = inst->gameConfig.header.wheelChessNum; // 触发盘和免费盘仍是 15 格
	append_format(strRes, 2048, &used, "{");
	append_format(strRes, 2048, &used, "\"OpenType\":%d,", outRes->openType);
	append_format(strRes, 2048, &used, "\"ResultType\":%d,", outRes->resType);
	idVecStr = ArrayU16ToString(outRes->IDVec, GE_MaxIDNum, 0);
	append_format(strRes, 2048, &used, "\"IDVec\":%s,", idVecStr ? (const char*)idVecStr : "[]");
	matrixStr = ByteArrayToString((int8_t*)outRes->matrix.dataArray, (int8_t)cells);
	append_format(strRes, 2048, &used, "\"Matrix\":%s,", matrixStr ? (const char*)matrixStr : "[]");
	if (outRes->resType == RT_FreeWin) // 触发局：档位、每转赢分、每转倍数
	{
		append_format(strRes, 2048, &used, "\"TotalFreeBet\":%d,", outRes->nTotalFreeBet);
		append_format(strRes, 2048, &used, "\"TotalFreeTime\":%d,", outRes->nTotalFreeTime);
		append_format(strRes, 2048, &used, "\"FreeType\":%d,", outRes->BlindSymbol);
		extraStr = ArrayToString(outRes->FreeBetArray, outRes->nTotalFreeTime, 1);
		append_format(strRes, 2048, &used, "\"FreeBetArray\":%s,", extraStr ? (const char*)extraStr : "[]");
		free(extraStr);
		extraStr = ArrayU16ToString(outRes->BonusData, outRes->nTotalFreeTime, 1); // 触发局把每转倍数放在 BonusData 前段
		append_format(strRes, 2048, &used, "\"FreeMulArray\":%s,", extraStr ? (const char*)extraStr : "[]");
		free(extraStr);
	}
	if (outRes->openType == OT_Give) // 单转赠送：本转倍数和 Wild 位置
	{
		append_format(strRes, 2048, &used, "\"WildMul\":%d,", outRes->nGoldBullCount);
	}
	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot) // 宝库固定 40 格
	{
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		extraStr = ArrayU16ToString(outRes->BonusData, GE_BonusDataMaxNum, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", extraStr ? (const char*)extraStr : "[]");
		free(extraStr);
		if (outRes->nJPCount > 0)
		{
			int8_t* jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);
			int8_t* jpBetStr = ArrayToString(outRes->JPBetArray, outRes->nJPCount, 1);
			append_format(strRes, 2048, &used, "\"JPCount\":%d,", outRes->nJPCount);
			append_format(strRes, 2048, &used, "\"JPTypeArray\":%s,", jpTypeStr ? (const char*)jpTypeStr : "[]");
			append_format(strRes, 2048, &used, "\"JPBetArray\":%s,", jpBetStr ? (const char*)jpBetStr : "[]");
			append_format(strRes, 2048, &used, "\"TotalJackpotBet\":%d,", outRes->nTotalJackpotBet);
			free(jpTypeStr);
			free(jpBetStr);
		}
	}
	append_format(strRes, 2048, &used, "\"TotalBet\":%d}", outRes->nMatrixBet);
	free(idVecStr);
	free(matrixStr);
	return (int8_t*)strRes;
}

void GameResult_3990_OutResToSenv(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	int32_t pos = 0;
	uint8_t cells;
	int32_t i;

	if (outRes == NULL || inst == NULL || res == NULL) return;
	cells = inst->gameConfig.header.wheelChessNum; // 盘面长度仍是 15
	res[pos++] = (int32_t)gameId;
	res[pos++] = (int32_t)outRes->openType;
	res[pos++] = (int32_t)outRes->resType;
	res[pos++] = outRes->matrix.idVecSize;
	res[pos++] = outRes->nMatrixBet;
	res[pos++] = cells;
	for (i = 0; i < outRes->matrix.idVecSize && i < GE_MaxIDNum; ++i)
		res[pos++] = outRes->IDVec[i];
	for (i = 0; i < cells && i < GE_WheelChessMaxNum; ++i)
		res[pos++] = outRes->matrix.dataArray[i];
	if (outRes->resType == RT_FreeWin) // 次数、总赢分、每转赢分、档位、每转倍数
	{
		res[pos++] = outRes->nTotalFreeTime;
		res[pos++] = outRes->nTotalFreeBet;
		for (i = 0; i < outRes->nTotalFreeTime && i < GE_MaxFreeNum; ++i)
			res[pos++] = outRes->FreeBetArray[i];
		res[pos++] = outRes->BlindSymbol; //免费类型
		for (i = 0; i < outRes->nTotalFreeTime && i < GE_MaxFreeNum; ++i)
			res[pos++] = outRes->BonusData[i]; //wild倍数数组
	}
	if (outRes->openType == OT_Give) // 本转倍数和 15 格 Wild 标记
	{
		res[pos++] = outRes->nGoldBullCount; //wild倍数
	}
	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot) // 40 格宝库
	{
		res[pos++] = outRes->nBonusBet;
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			res[pos++] = outRes->BonusData[i];
	
	}

	if (outRes->resType == RT_Jackpot)
	{
		res[pos++] = outRes->nBonusBet;
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			res[pos++] = outRes->BonusData[i];
		res[pos++] = outRes->nJPCount;
		for (i = 0; i < GAME_Local_JP_MAX; ++i)
			res[pos++] = outRes->JPTypeArray[i];
		for (i = 0; i < GAME_Local_JP_MAX; ++i)
			res[pos++] = outRes->JPBetArray[i];
		res[pos++] = outRes->nTotalJackpotBet;
	}
}

#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"

#include <stdlib.h>
#include <string.h>

#define PS_WILD_COLS_L  1	// 同符号变 Wild 的左边界列，0 起算，即第 2 列
#define PS_WILD_COLS_R  3	// 同符号变 Wild 的右边界列，即第 4 列
#define PS_SAME_NEED    6	// 第 2~4 列同一种普通符号达到此数量才变 Wild
#define PS_TAG_PRIZE    1	// BonusData 类型：现金奖
#define PS_TAG_JP       3	// BonusData 类型：彩金
#define PS_GRADE_NORMAL 0	// 开格档位：普通档
#define PS_GRADE_UP     1	// 开格档位：升级档
#define PS_CELL_GUARD   4	// 单格掷骰超过此次数仍未结算，强制落奖
#define PS_N_PRIZE      44	// 普通档 0~44：现金奖
#define PS_N_COLLECT    64	// 普通档 45~64：收集
#define PS_N_UP         82	// 普通档 65~82：升级；83~99：再开一格
#define PS_U_PRIZE      39	// 升级档 0~39：现金奖
#define PS_U_COLLECT    54	// 升级档 40~54：收集
#define PS_U_UP         69	// 升级档 55~69：升级
#define PS_U_BONUS      84	// 升级档 70~84：再开一格；85~99：2 倍
#define PS_JP_PLAN      10	// 彩金计划落在第 1~10 次开格，对齐 3985
#define PS_EVT_OPEN_UP  1	// 新开一格高奖励
#define PS_EVT_GRADE_UP 2	// 排队中的普通格升成高奖励
#define PS_EVT_OPEN     3	// 新开一格普通档
#define PS_EVT_COLLECT  4	// 收集
#define PS_EVT_DOUBLE   5	// 2 倍
#define PS_EVT_NONE     15	// 事件没有目标格

static const uint8_t kPsPrize[6] = { 1, 2, 3, 5, 8, 10 };
static const uint8_t kPsUpPrize[4] = { 8, 10, 15, 20 };
static const uint8_t kPsMeterNeed[3] = { 3, 4, 5 };					// Mini 3、Minor 4、Major 5
static const uint8_t kPsMeterType[3] = { JT_Mini, JT_Minor, JT_Major };	// 与收集条下标一一对应

typedef struct PsJpPlan_t
{
	uint8_t count;						/* 本局必须落下的彩金个数 */
	uint8_t type[GAME_Local_JP_MAX];	/* 与 JPTypeArray 同序 */
	uint8_t orderAt[GAME_Local_JP_MAX];	/* 计划在第几次完成时落下 */
	uint8_t used[GAME_Local_JP_MAX];	/* 该枚彩金是否已落下 */
	uint8_t prizeNum;					/* 已落现金奖格数 */
	uint8_t prizeCap;					/* 现金奖上限，其余格子留给彩金 */
} PsJpPlan_t;

/* 统计盘面前 cells 格里指定符号的个数；盘面为空返回 0 */
static uint8_t PsCount(const Matrix_u* mxu, uint8_t symbol, uint8_t cells)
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

/* 免费结算：第 2~4 列同一种普通符号（0~8）满 6 个时，这些格子改成 Wild，wildRow 对应位置记 1。第 1、5 列不参与 */
static void PsConvertSame(const Matrix_u* src, Matrix_u* dst, int8_t* wildRow, uint8_t wild)
{
	uint8_t symbol;
	for (symbol = 0; symbol < 9; ++symbol)
	{
		uint8_t count = 0;
		uint8_t i;
		for (i = 0; i < GE_WheelChess3x5Num; ++i)
		{
			uint8_t col = (uint8_t)(i % COL_MAX);
			if (col < PS_WILD_COLS_L || col > PS_WILD_COLS_R)
				continue;
			if (src->dataArray[i] == symbol)
				++count;
		}
		if (count < PS_SAME_NEED)
			continue;
		for (i = 0; i < GE_WheelChess3x5Num; ++i)
		{
			uint8_t col = (uint8_t)(i % COL_MAX);
			if (col < PS_WILD_COLS_L || col > PS_WILD_COLS_R)
				continue;
			if (src->dataArray[i] != symbol)
				continue;
			dst->dataArray[i] = wild;
			if (wildRow != NULL)
				wildRow[i] = 1;
		}
	}
}

/* 按列优先找下一格已打开且未结算的格子；没有则返回 -1 */
static int16_t PsNext(const uint8_t* sealed, const uint8_t* done, uint8_t cells)
{
	uint8_t col;
	uint8_t row;
	for (col = 0; col < COL_MAX; ++col)
	{
		for (row = 0; row < 3; ++row)
		{
			uint8_t pos = (uint8_t)(row * COL_MAX + col);
			if (pos >= cells)
				continue;
			if (!sealed[pos] && !done[pos])
				return (int16_t)pos;
		}
	}
	return -1;
}

/* 在未开格子里随机选一格。found=1 表示选中并返回下标；没有未开格则 found=0 */
static uint8_t PsPickSealed(const uint8_t* sealed, uint8_t cells, uint8_t* found)
{
	uint8_t slot[GE_WheelChessMaxNum];
	uint8_t n = 0;
	uint8_t i;
	*found = 0;
	for (i = 0; i < cells; ++i)
	{
		if (sealed[i])
			slot[n++] = i;
	}
	if (n == 0)
		return 0;
	*found = 1;
	return slot[JRandFrom(0, (uint32_t)n - 1)];
}

/* [7:0] 正在转的格 [11:8] 事件 [15:12] 目标格 [19:16] 收集条/收满 [23:20] 收集进度 */
static void PsPushEvt(RoundInfo_t* info, uint8_t self, uint8_t kind, uint8_t target, uint8_t extra, uint8_t count)
{
	if (info == NULL || info->nChestEvt >= GE_ChestEvtMax)
		return;
	info->ChestEvt[info->nChestEvt++] = (uint32_t)self
		| ((uint32_t)(kind & 15u) << 8)
		| ((uint32_t)(target & 15u) << 12)
		| ((uint32_t)(extra & 15u) << 16)
		| ((uint32_t)(count & 15u) << 20);
}

/* 随机打开一格未开格。asUpgrade 非 0 时该格直接进入升级档，否则普通档。没有未开格返回 0 */
static uint8_t PsOpen(RoundInfo_t* info, uint8_t self, uint8_t* sealed, uint8_t* grade, uint8_t cells, uint8_t asUpgrade)
{
	uint8_t found = 0;
	uint8_t pos = PsPickSealed(sealed, cells, &found);
	if (!found)
		return 0;
	sealed[pos] = 0;
	grade[pos] = asUpgrade ? PS_GRADE_UP : PS_GRADE_NORMAL;
	PsPushEvt(info, self, asUpgrade ? PS_EVT_OPEN_UP : PS_EVT_OPEN, pos, 0, 0);
	return 1;
}

/* 在已打开、未结算、普通档、且不是自己的格子里随机升一格为升级档。没有候选返回 0 */
static uint8_t PsUpgradeOpen(RoundInfo_t* info, uint8_t self, uint8_t* sealed, uint8_t* done, uint8_t* grade, uint8_t cells)
{
	uint8_t slot[GE_WheelChessMaxNum];
	uint8_t n = 0;
	uint8_t i;
	uint8_t pos;
	for (i = 0; i < cells; ++i)
	{
		if (i == self || sealed[i] || done[i] || grade[i] != PS_GRADE_NORMAL)
			continue;
		slot[n++] = i;
	}
	if (n == 0)
		return 0;
	pos = slot[JRandFrom(0, (uint32_t)n - 1)];
	grade[pos] = PS_GRADE_UP;
	PsPushEvt(info, self, PS_EVT_GRADE_UP, pos, 0, 0);
	return 1;
}

/* 升级：两边都能做时各一半概率，要么新开一格升级档，要么把已开的普通档升一档。只有一边能做时就做那一边 */
static void PsDoUpgrade(RoundInfo_t* info, uint8_t self, uint8_t* sealed, uint8_t* done, uint8_t* grade, uint8_t cells)
{
	uint8_t found = 0;
	uint8_t hasOpen;
	PsPickSealed(sealed, cells, &found);
	hasOpen = 0;
	{
		uint8_t i;
		for (i = 0; i < cells; ++i)
		{
			if (i != self && !sealed[i] && !done[i] && grade[i] == PS_GRADE_NORMAL)
				hasOpen = 1;
		}
	}
	if (found && hasOpen)
	{
		if (JRandFrom(0, 1) == 0)
			PsOpen(info, self, sealed, grade, cells, 1);
		else
			PsUpgradeOpen(info, self, sealed, done, grade, cells);
		return;
	}
	if (found)
		PsOpen(info, self, sealed, grade, cells, 1);
	else
		PsUpgradeOpen(info, self, sealed, done, grade, cells);
}

/* 在已结算的现金奖里随机选一格，面值乘 2，上限 60000。没有现金奖返回 0 */
static uint8_t PsApply2x(RoundInfo_t* info, uint8_t self, uint8_t* done, uint8_t* tag, uint8_t* cash, uint16_t* face, uint8_t cells)
{
	uint8_t slot[GE_WheelChessMaxNum];
	uint8_t n = 0;
	uint8_t i;
	uint8_t pick;
	uint32_t value;
	for (i = 0; i < cells; ++i)
	{
		if (done[i] && tag[i] == PS_TAG_PRIZE && cash[i])
			slot[n++] = i;
	}
	if (n == 0)
		return 0;
	pick = slot[JRandFrom(0, (uint32_t)n - 1)];
	value = (uint32_t)face[pick] * 2u;
	if (value > 60000u)
		value = 60000u;
	face[pick] = (uint16_t)value;
	PsPushEvt(info, self, PS_EVT_DOUBLE, pick, 0, 0);
	return 1;
}

/* 把当前格结算成现金奖：记完成序号，面值=档位×线数，并计入 nBonusBet */
static void PsFinishPrize(uint8_t pos, uint8_t faceTier, uint8_t order, uint8_t lineCount, uint8_t* done, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t* roundLock)
{
	done[pos] = 1;
	tag[pos] = PS_TAG_PRIZE;
	tier[pos] = faceTier;
	cash[pos] = 1;
	roundLock[pos] = order;
	face[pos] = (uint16_t)((uint32_t)faceTier * lineCount);
}

/* 统计已打开但还没结算的格子数 */
static uint8_t PsOpenLeft(const uint8_t* sealed, const uint8_t* done, uint8_t cells)
{
	uint8_t n = 0;
	uint8_t i;
	for (i = 0; i < cells; ++i)
	{
		if (!sealed[i] && !done[i])
			++n;
	}
	return n;
}

/* 统计排程里还没落下的彩金个数；plan 为空返回 0 */
static uint8_t PsJpLeft(const PsJpPlan_t* plan)
{
	uint8_t n = 0;
	uint8_t i;
	if (plan == NULL)
		return 0;
	for (i = 0; i < plan->count; ++i)
	{
		if (!plan->used[i])
			++n;
	}
	return n;
}

/* force=1 取第一枚未落彩金；否则取计划序号已到或已过的那枚 */
static int16_t PsDueJp(const PsJpPlan_t* plan, uint8_t nextOrder, uint8_t force)
{
	uint8_t i;
	if (plan == NULL)
		return -1;
	for (i = 0; i < plan->count; ++i)
	{
		if (plan->used[i])
			continue;
		if (force || plan->orderAt[i] <= nextOrder)
			return (int16_t)i;
	}
	return -1;
}

/* 真彩金：金额留在 JPBetArray，格子 face/cash 为 0，不进 nBonusBet */
static void PsLockScheduledJp(uint8_t pos, uint8_t jpIndex, uint8_t order, PsJpPlan_t* plan, uint8_t* done, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t* roundLock)
{
	done[pos] = 1;
	tag[pos] = PS_TAG_JP;
	tier[pos] = plan->type[jpIndex];
	face[pos] = 0;
	cash[pos] = 0;
	roundLock[pos] = order;
	plan->used[jpIndex] = 1;
}

/* 本格结算：现金奖已达上限则改锁剩余彩金，否则落现金奖 */
static void PsTryFinish(uint8_t pos, uint8_t faceTier, uint8_t* order, uint8_t lineCount, PsJpPlan_t* plan, uint8_t* done, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t* roundLock)
{
	int16_t due = -1;
	++(*order);
	if (*order > 99)
		*order = 99;
	if (plan != NULL && plan->prizeNum >= plan->prizeCap && PsJpLeft(plan) > 0)
		due = PsDueJp(plan, *order, 1);
	if (due >= 0)
	{
		PsLockScheduledJp(pos, (uint8_t)due, *order, plan, done, face, tag, tier, cash, roundLock);
		return;
	}
	PsFinishPrize(pos, faceTier, *order, lineCount, done, face, tag, tier, cash, roundLock);
	if (plan != NULL)
		++plan->prizeNum;
}

/* 排程里还没落下的指定类型彩金。没有则返回 -1 */
static int16_t PsUnusedType(const PsJpPlan_t* plan, uint8_t jpType)
{
	uint8_t i;
	if (plan == NULL)
		return -1;
	for (i = 0; i < plan->count; ++i)
	{
		if (plan->used[i])
			continue;
		if (plan->type[i] == jpType)
			return (int16_t)i;
	}
	return -1;
}

/* 随机加一条收集。只有还能开出同类型彩金才能收到满，满了把当前格锁成这枚真彩金。返回 1 表示本格已结算 */
static uint8_t PsCollect(RoundInfo_t* info, uint8_t pos, uint8_t* meter, uint8_t* order, PsJpPlan_t* plan, uint8_t* done, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t* roundLock)
{
	uint8_t which = (uint8_t)JRandFrom(0, 2);
	int16_t due;
	if ((uint8_t)(meter[which] + 1) < kPsMeterNeed[which])
	{
		meter[which] = (uint8_t)(meter[which] + 1);	// 未满，只加进度
		PsPushEvt(info, pos, PS_EVT_COLLECT, PS_EVT_NONE, which, meter[which]);
		return 0;
	}
	due = PsUnusedType(plan, kPsMeterType[which]);	// 这一档是否还能开出
	if (due < 0)
	{
		PsPushEvt(info, pos, PS_EVT_COLLECT, PS_EVT_NONE, which, meter[which]); // 开不出，进度停住
		return 0;
	}
	meter[which] = 0;								// 收满后清零
	PsPushEvt(info, pos, PS_EVT_COLLECT, pos, (uint8_t)(which + 8u), 0); // 高位 8 表示收满
	++(*order);
	if (*order > 99)
		*order = 99;
	PsLockScheduledJp(pos, (uint8_t)due, *order, plan, done, face, tag, tier, cash, roundLock);
	return 1;
}

static void PsPlaceLeftJp(RoundInfo_t* info, uint8_t* usedJp, uint8_t* done, uint16_t* face, uint8_t* tag, uint8_t* tier, uint8_t* cash, uint8_t cells)
{
	uint8_t i;
	if (info == NULL) return;
	for (i = 0; i < info->nJPCount && i < GAME_Local_JP_MAX; ++i)
	{
		uint8_t k;
		if (usedJp[i])
			continue;
		for (k = 0; k < cells; ++k)
		{
			if (!done[k] || tag[k] != PS_TAG_PRIZE || !cash[k])
				continue;
			usedJp[i] = 1;
			tag[k] = PS_TAG_JP;
			tier[k] = info->JPTypeArray[i];
			face[k] = 0;
			cash[k] = 0;
			break;
		}
	}
}

void GameResult_3986_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3986_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3986_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
#ifdef _DebugControlMode
	if (inst == NULL) return;
	GameResult_DebugApplyFeature(info, inst, mxu, betVal, matrixBet, idVec, gameId, inst->gameConfig.header.Scatter, 3, inst->gameConfig.header.Bonus, 4);
#else
	(void)info; (void)inst; (void)mxu; (void)betVal; (void)matrixBet; (void)idVec; (void)gameId;
#endif
}

void GameResult_3986_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{
	uint8_t index;					// 当前生成到第几局免费
	uint8_t scatterCount;			// 触发盘上的 Scatter（符号 10）个数
	uint8_t level;					// 免费档位：0/1/2 对应 3/4/5 个 Scatter
	uint8_t cells;					// 参与计数的格子数
	uint16_t idVec[GE_MaxIDNum];	// 本局中奖线 ID


	cells = inst->gameConfig.header.wheelChessNum; // 配置盘面格数，波塞冬为 15
	scatterCount = PsCount(freeMxu, inst->gameConfig.header.Scatter, cells); // 统计触发盘符号 10
	level = 0;						// 不足 3 个时仍走 3 个 Scatter 的档位
	if (scatterCount >= 3)			// 3 个及以上才按个数升档
	{
		level = (uint8_t)(scatterCount - 3); // 3→0，4→1，5→2
		if (level > 2)				// 超过 5 个仍按 5 个档
			level = 2;				// 档位封顶为 2
	}
	info->nFreeNum = GET_FREE_TIME(inst->gameConfig.header.id, level); // 查表：10 / 15 / 25 次
	info->nFreeBet = 0;				// 免费总倍数从 0 累加

	for (index = 0; index < info->nFreeNum; ++index) // 逐局生成，局数进循环前已定
	{
		Matrix_u mxu;				// 本局原始转轴结果
		Matrix_u tempmxu;			// 第 2~4 列同符号变 Wild 后的结算盘
		uint8_t col;				// 中奖线写入下标
		int32_t win;				// 本局线奖倍数

		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount); // 按免费转轴出盘
		Matrix_u_copy(&tempmxu, &mxu); // 结算盘先复制原盘
		memset(info->WildPosArray[index], 0, GE_WheelChessMaxNum); // 清空本局变 Wild 标记
		PsConvertSame(&mxu, &tempmxu, info->WildPosArray[index], inst->gameConfig.header.Wild); // 第 2~4 列同符号满 6 个变成 Wild
		win = (int32_t)computeLineWins_Defaults(&tempmxu, idVec, &inst->gameConfig, gameId); // 用变 Wild 后的盘算线奖
		info->FreeBetArray[index] = (uint32_t)win; // 记下本局赢分
		info->nFreeBet += (uint32_t)win; // 累加免费总倍数
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index])); // 清空本局中奖线
		for (col = 0; col < tempmxu.idVecSize && col < GE_MaxIDNum; ++col) // 拷贝有效中奖线
			info->FreeIDVec[index][col] = idVec[col]; // 写入一条中奖线
		Matrix_u_copy(&info->pFreeMxu[index], &mxu); // 存原盘，变 Wild 位置记在 WildPosArray
	}
}

void GameResult_3986_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{
	uint8_t sealed[GE_WheelChessMaxNum];	// 1 未开，0 已开
	uint8_t done[GE_WheelChessMaxNum];		// 格子是否已结算
	uint8_t grade[GE_WheelChessMaxNum];		// 0 普通档，1 升级档
	uint16_t face[GE_WheelChessMaxNum];		// 现金奖面值（档位×线数）
	uint8_t tag[GE_WheelChessMaxNum];		// 0 空，1 现金奖
	uint8_t tier[GE_WheelChessMaxNum];		// 面值档位
	uint8_t cash[GE_WheelChessMaxNum];		// 是否计入 nBonusBet
	uint8_t roundLock[GE_WheelChessMaxNum];	// 完成序号
	uint8_t meter[3];						// 三条收集条
	uint8_t i;								// 格子下标
	uint8_t cells;							// 盘面格数
	uint8_t lineCount;						// 线数，用来换算面值
	uint8_t order;							// 已完成格数
	int16_t pos;							// 当前要开的格子

	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格数
	lineCount = inst->gameConfig.header.lineCount; // 取线数

	memset(sealed, 1, sizeof(sealed));		// 默认全部未开
	memset(done, 0, sizeof(done));			// 清空结算
	memset(grade, 0, sizeof(grade));		// 清空档位
	memset(face, 0, sizeof(face));			// 清空面值
	memset(tag, 0, sizeof(tag));			// 清空类型
	memset(tier, 0, sizeof(tier));			// 清空档位编号
	memset(cash, 0, sizeof(cash));			// 清空兑付标记
	memset(roundLock, 0, sizeof(roundLock)); // 清空完成序号
	memset(meter, 0, sizeof(meter));		// 清空收集条
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 清空对外格子编码
	info->nChestEvt = 0;					// 清空开格过程
	memset(info->ChestEvt, 0, sizeof(info->ChestEvt));
	info->nBonusBet = 0;					// 宝藏总倍数清零
	order = 0;								// 还没完成任何格

	for (i = 0; i < cells; ++i)				// 触发盘上的奖金格先打开
	{
		if (bonusMxu->dataArray[i] != inst->gameConfig.header.Bonus) // 不是奖金图标
			continue;
		sealed[i] = 0;						// 打开该格
		grade[i] = PS_GRADE_NORMAL;			// 从普通档开始
	}

	while ((pos = PsNext(sealed, done, cells)) >= 0) // 还有已开未结算的格子
	{
		uint8_t guard = 0;					// 本格掷骰次数，防止死循环
		while (!done[pos])
		{
			uint32_t roll;					// 本格随机数 0~99
			uint8_t faceTier;				// 本次现金奖档位
			++guard;
			if (guard > PS_CELL_GUARD)		// 一个格子最多滚PS_CELL_GUARD次，后直接现金奖
			{
				faceTier = (grade[pos] == PS_GRADE_UP) ? kPsUpPrize[0] : kPsPrize[0];
				PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, NULL, done, face, tag, tier, cash, roundLock);
				break;
			}
			roll = JRandFrom(0, 99);		// 掷一次
			if (grade[pos] == PS_GRADE_UP)	// 升级档
			{
				if (roll <= PS_U_PRIZE)		// 现金奖
				{
					faceTier = kPsUpPrize[JRandFrom(0, 3)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, NULL, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_U_COLLECT) // 收集。普通宝藏开不出彩金，停在满格前
				{
					PsCollect(info, (uint8_t)pos, meter, &order, NULL, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_U_UP)	// 升级另一格或再开一格
				{
					PsDoUpgrade(info, (uint8_t)pos, sealed, done, grade, cells);
				}
				else if (roll <= PS_U_BONUS) // 再开一格普通档
				{
					if (!PsOpen(info, (uint8_t)pos, sealed, grade, cells, 0)) // 没有未开格子了，改落现金奖
						PsTryFinish((uint8_t)pos, kPsUpPrize[0], &order, lineCount, NULL, done, face, tag, tier, cash, roundLock);
				}
				else if (!PsApply2x(info, (uint8_t)pos, done, tag, cash, face, cells)) // 2 倍失败则落现金奖
				{
					faceTier = kPsUpPrize[JRandFrom(0, 3)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, NULL, done, face, tag, tier, cash, roundLock);
				}
			}
			else							// 普通档
			{
				if (roll <= PS_N_PRIZE)		// 现金奖
				{
					faceTier = kPsPrize[JRandFrom(0, 5)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, NULL, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_N_COLLECT) // 收集。普通宝藏开不出彩金，停在满格前
				{
					PsCollect(info, (uint8_t)pos, meter, &order, NULL, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_N_UP)	// 升级另一格或再开一格
				{
					PsDoUpgrade(info, (uint8_t)pos, sealed, done, grade, cells);
				}
				else if (!PsOpen(info, (uint8_t)pos, sealed, grade, cells, 0)) // 没有未开格，改落现金奖
				{
					faceTier = kPsPrize[JRandFrom(0, 5)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, NULL, done, face, tag, tier, cash, roundLock);
				}
			}
		}
	}

	info->nBonusBet = 0;					// 只累计现金奖
	for (i = 0; i < cells; ++i)
	{
		if (!done[i] || tag[i] == 0)		// 空格跳过
			continue;
		if (cash[i])						// 现金奖面值计入宝藏倍数
			info->nBonusBet += face[i];
		info->BonusData[i] = (uint16_t)(tag[i] * 10000u + roundLock[i] * 100u + tier[i]); // 编码：类型×10000+序号×100+档位
	}
	info->BlindSymbol = (int8_t)order;		// 回传完成格数
}

void GameResult_3986_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{
	uint8_t sealed[GE_WheelChessMaxNum];	// 1 未开，0 已开
	uint8_t done[GE_WheelChessMaxNum];		// 格子是否已结算
	uint8_t grade[GE_WheelChessMaxNum];		// 0 普通档，1 升级档
	uint16_t face[GE_WheelChessMaxNum];		// 现金奖面值；彩金格为 0
	uint8_t tag[GE_WheelChessMaxNum];		// 1 现金奖，3 彩金
	uint8_t tier[GE_WheelChessMaxNum];		// 现金档位，或彩金类型
	uint8_t cash[GE_WheelChessMaxNum];		// 是否计入 nBonusBet；真彩金为 0
	uint8_t roundLock[GE_WheelChessMaxNum];	// 完成序号
	uint8_t meter[3];						// 三条收集条，满了才锁对应彩金
	PsJpPlan_t plan;						// 本局彩金排程
	uint8_t i;								// 格子或彩金下标
	uint8_t cells;							// 盘面格数
	uint8_t lineCount;						// 线数，用来换算面值
	uint8_t order;							// 已完成格数
	int16_t pos;							// 当前要开的格子

	(void)betVal;							// 彩金金额已在 JPBetArray
	(void)gameId;							// 本函数不按 gameId 分支
	if (info == NULL || inst == NULL || jackpotMxu == NULL) return; // 参数无效直接返回

	cells = inst->gameConfig.header.wheelChessNum; // 取盘面格数
	if (cells > GE_WheelChessMaxNum)		// 超过存储上限则截断
		cells = GE_WheelChessMaxNum;
	lineCount = inst->gameConfig.header.lineCount; // 取线数

	memset(sealed, 1, sizeof(sealed));		// 默认全部未开
	memset(done, 0, sizeof(done));			// 清空结算
	memset(grade, 0, sizeof(grade));		// 清空档位
	memset(face, 0, sizeof(face));			// 清空面值
	memset(tag, 0, sizeof(tag));			// 清空类型
	memset(tier, 0, sizeof(tier));			// 清空档位/彩金类型
	memset(cash, 0, sizeof(cash));			// 清空兑付标记
	memset(roundLock, 0, sizeof(roundLock)); // 清空完成序号
	memset(meter, 0, sizeof(meter));		// 清空收集条
	memset(info->BonusData, 0, sizeof(info->BonusData)); // 清空对外格子编码
	info->nChestEvt = 0;					// 清空开格过程
	memset(info->ChestEvt, 0, sizeof(info->ChestEvt));
	info->nBonusBet = 0;					// 宝藏总倍数清零（不含彩金金额）
	order = 0;								// 还没完成任何格

	memset(&plan, 0, sizeof(plan));			// 清空排程
	plan.count = info->nJPCount;			// 与主流程判定的彩金个数对齐
	if (plan.count > GAME_Local_JP_MAX)		// 不超过本地彩金数组容量
		plan.count = GAME_Local_JP_MAX;
	if (plan.count > cells)					// 彩金个数不能超过盘面
		plan.count = cells;
	plan.prizeCap = (uint8_t)(cells - plan.count); // 现金奖最多占 cells-count 格
	plan.prizeNum = 0;						// 尚未占用
	for (i = 0; i < plan.count; ++i)		// 为每枚彩金排程
	{
		plan.type[i] = info->JPTypeArray[i];	// 记下类型，顺序不能打乱
		plan.orderAt[i] = (uint8_t)JRandFrom(1, PS_JP_PLAN); // 随机落在第 1~10 次开格
		plan.used[i] = 0;					// 还没落下
	}

	for (i = 0; i < cells; ++i)				// 触发盘上的奖金格先打开
	{
		if (jackpotMxu->dataArray[i] != inst->gameConfig.header.Bonus) // 不是奖金图标
			continue;
		sealed[i] = 0;						// 打开该格
		grade[i] = PS_GRADE_NORMAL;			// 从普通档开始
	}

	while ((pos = PsNext(sealed, done, cells)) >= 0) // 还有已开未结算的格子
	{
		uint8_t guard = 0;					// 本格掷骰次数，防止死循环
		uint8_t openLeft = PsOpenLeft(sealed, done, cells); // 已开未完成的格子
		uint8_t jpLeft = PsJpLeft(&plan);	// 尚未落下的彩金
		uint8_t force = 0;					// 空格不够或到第 10 次必须先落彩金
		int16_t due;
		if (jpLeft > 0 && (openLeft <= jpLeft || (uint8_t)(order + 1) >= PS_JP_PLAN))
			force = 1;
		due = PsDueJp(&plan, (uint8_t)(order + 1), force); // 本格是否该落彩金
		if (due >= 0)
		{
			++order;
			if (order > 99)
				order = 99;
			PsLockScheduledJp((uint8_t)pos, (uint8_t)due, order, &plan, done, face, tag, tier, cash, roundLock); // 锁成真彩金
			continue;
		}
		while (!done[pos])
		{
			uint32_t roll;					// 本格随机数 0~99
			uint8_t faceTier;				// 本次现金奖档位
			++guard;
			if (guard > PS_CELL_GUARD)		// 掷太多次，直接结算
			{
				faceTier = (grade[pos] == PS_GRADE_UP) ? kPsUpPrize[0] : kPsPrize[0];
				PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, &plan, done, face, tag, tier, cash, roundLock);
				break;
			}
			roll = JRandFrom(0, 99);		// 掷一次
			if (grade[pos] == PS_GRADE_UP)	// 升级档
			{
				if (roll <= PS_U_PRIZE)		// 现金奖，满额时改锁剩余彩金
				{
					faceTier = kPsUpPrize[JRandFrom(0, 3)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, &plan, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_U_COLLECT) // 收集。还剩同类型彩金才能收满并锁格
				{
					PsCollect(info, (uint8_t)pos, meter, &order, &plan, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_U_UP)	// 升级另一格或再开一格
				{
					PsDoUpgrade(info, (uint8_t)pos, sealed, done, grade, cells);
				}
				else if (roll <= PS_U_BONUS) // 再开一格普通档
				{
					if (!PsOpen(info, (uint8_t)pos, sealed, grade, cells, 0))
						PsTryFinish((uint8_t)pos, kPsUpPrize[0], &order, lineCount, &plan, done, face, tag, tier, cash, roundLock);
				}
				else if (!PsApply2x(info, (uint8_t)pos, done, tag, cash, face, cells)) // 2 倍失败则结算
				{
					faceTier = kPsUpPrize[JRandFrom(0, 3)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, &plan, done, face, tag, tier, cash, roundLock);
				}
			}
			else							// 普通档
			{
				if (roll <= PS_N_PRIZE)		// 现金奖，满额时改锁剩余彩金
				{
					faceTier = kPsPrize[JRandFrom(0, 5)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, &plan, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_N_COLLECT) // 收集。还剩同类型彩金才能收满并锁格
				{
					PsCollect(info, (uint8_t)pos, meter, &order, &plan, done, face, tag, tier, cash, roundLock);
				}
				else if (roll <= PS_N_UP)	// 升级另一格或再开一格
				{
					PsDoUpgrade(info, (uint8_t)pos, sealed, done, grade, cells);
				}
				else if (!PsOpen(info, (uint8_t)pos, sealed, grade, cells, 0)) // 没有未开格，改结算
				{
					faceTier = kPsPrize[JRandFrom(0, 5)];
					PsTryFinish((uint8_t)pos, faceTier, &order, lineCount, &plan, done, face, tag, tier, cash, roundLock);
				}
			}
		}
	}

	PsPlaceLeftJp(info, plan.used, done, face, tag, tier, cash, cells); // 没排进开格的彩金补到现金奖上

	info->nBonusBet = 0;					// 先清零，真彩金不计入
	for (i = 0; i < cells; ++i)
	{
		if (!done[i] || tag[i] == 0)		// 空格跳过
			continue;
		if (cash[i])						// 仅现金奖计入宝藏倍数
			info->nBonusBet += face[i];
		info->BonusData[i] = (uint16_t)(tag[i] * 10000u + roundLock[i] * 100u + tier[i]); // 编码：类型×10000+序号×100+档位/彩金类型
	}
	info->BlindSymbol = (int8_t)order;		// 回传完成格数
}

void GameResult_3986_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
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
		pRes->nTotalFreeTime = info->nFreeNum;	// 免费总次数
		pRes->matrix.idVecSize = Mxu->idVecSize;
		for (i = 0; i < GE_MaxFreeNum; ++i)
			pRes->FreeBetArray[i] = info->FreeBetArray[i];
	}
	else if (resType == RT_BonusWin)
	{
		pRes->nBonusBet = info->nBonusBet;		// 宝藏现金倍数，不含真彩金
		pRes->nBonusType = info->nBonusType;
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol; // 完成格数
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i];
		pRes->nChestEvt = info->nChestEvt;		// 开格过程条数
		for (i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];
		pRes->matrix.idVecSize = Mxu->idVecSize;
	}
	else if (resType == RT_Jackpot)
	{
		pRes->nBonusBet = info->nBonusBet;
		pRes->nBonusType = info->nBonusType;
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol; // 完成格数
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i];
		pRes->nChestEvt = info->nChestEvt;
		for (i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];
		pRes->matrix.idVecSize = Mxu->idVecSize;
		pRes->nJPCount = info->nJPCount;
		for (i = 0; i < GAME_Local_JP_MAX; ++i)
		{
			pRes->JPBetArray[i] = info->JPBetArray[i];
			pRes->JPTypeArray[i] = info->JPTypeArray[i];
		}
		pRes->nTotalJackpotBet = info->nTotalJackpotBet;
	}
}

void GameResult_3986_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
{
	uint8_t i;
	uint8_t lineNum = 0;

	if (pRes == NULL || info == NULL)
		return;
	if (freeIdx < 0 || freeIdx >= GE_MaxFreeNum)
		return;
	OutResult_reset(pRes);
	pRes->resType = (info->FreeBetArray[freeIdx] > 0) ? RT_Win : RT_Lose;
	Matrix_u_copy(&pRes->matrix, &info->pFreeMxu[freeIdx]); // 原盘，变 Wild 位置在 WildPosArray
	pRes->nMatrixBet = info->FreeBetArray[freeIdx];
	for (i = 0; i < GE_MaxIDNum; ++i)
	{
		pRes->IDVec[i] = info->FreeIDVec[freeIdx][i];
		if (pRes->IDVec[i] != 0)
			lineNum = (uint8_t)(i + 1);		// 最后一条非 0 即条数
	}
	pRes->matrix.idVecSize = lineNum;
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray));
}

int8_t* OutResToJson_3986(OutResult_t* outRes, GameInstance_t* inst)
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
	cells = (int8_t)inst->gameConfig.header.wheelChessNum; // 波塞冬 15 格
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
	if (outRes->resType == RT_BonusWin)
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
	if (outRes->resType == RT_Jackpot)
	{
		int8_t* bonusStr;
		int8_t* chestStr;
		int8_t* jpTypeStr;
		int8_t* jpBetStr;
		append_format(strRes, 2048, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		bonusStr = ArrayU16ToString(outRes->BonusData, cells, 1);
		append_format(strRes, 2048, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
		chestStr = ArrayToString((int32_t*)outRes->ChestEvt, outRes->nChestEvt, 1);
		append_format(strRes, 2048, &used, "\"ChestEvt\":%s,", chestStr ? (const char*)chestStr : "[]");
		free(chestStr);
		jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);
		jpBetStr = ArrayToString((int32_t*)outRes->JPBetArray, outRes->nJPCount, 1);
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

void OutResToSenv_3986(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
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
		res[pos++] = outRes->nJPCount;
		for (i = 0; i < GAME_Local_JP_MAX; ++i)
			res[pos++] = outRes->JPTypeArray[i];
		for (i = 0; i < GAME_Local_JP_MAX; ++i)
			res[pos++] = outRes->JPBetArray[i];
		res[pos++] = outRes->nTotalJackpotBet;
	}
}

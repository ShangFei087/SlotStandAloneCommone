#include "GameResultRegistry.h"
#include "../Matrix/Matrix_u_TriggersById.h"

#include <stdlib.h>
#include <string.h>

#define TH_FREE_NEED    3
#define TH_BONUS_NEED   6
#define TH_CELLS        15	// 普通、免费盘面
#define TH_ROWS         8	// 彩金列高
#define TH_COLS         5
#define TH_BONUS_CELLS  40	// 8 行 5 列
#define TH_SPIN_ROW0    5	// 只有底部 3 行会滚
#define TH_FREE_SPINS   10
#define TH_RESPINS      3	// 铺满一列后给出的重转次数，不因新图标重置
#define TH_PREFILL_MAX  24	// 还没铺满任何列时的停手上限。正文没写这一段怎么结束
#define TH_SPIN_MAX     40
#define TH_EVT_PRIZE    1	// 奖金图标落定
#define TH_EVT_BOOST    2	// 增值
#define TH_EVT_HAMMER   3	// 神锤开始，amount 是功能次数
#define TH_EVT_COLLECT  4	// 彩金收集。col 是档，amount 是本次之后的进度
#define TH_EVT_FULL     5	// 这一列铺满
#define TH_EVT_RESPIN   6	// 重转次数开始计数
#define TH_EVT_GEN      7	// 神锤生成的奖金图标
#define TH_EVT_CAP      48	// 过程条数上限。下发缓冲是 150 个 int32，40 格奖金加满事件后要留出余量

static const uint8_t kThStock[6] = { 24, 27, 30, 33, 36, 40 };
static const uint16_t kThFace[6] = { 5, 10, 15, 25, 50, 125 };	// 0.2/0.4/0.6/1/2/5 倍总押注，单位是线注
static const uint8_t kThFaceW[6] = { 30, 25, 20, 15, 8, 2 };
static const uint16_t kThBoost[3] = { 8, 13, 20 };				// 0.3/0.5/0.8 倍总押注，四舍五入到线注
static const uint8_t kThMeterNeed[3] = { 3, 4, 5 };				// 0 Mini，1 Minor，2 Major

/* 奖池类型换成收集条：0 Mini，1 Minor，2 Major。JT_Mini 是 2，要对调。 */
static uint8_t ThorMeterOf(uint8_t jpType)
{
	if (jpType == JT_Major) return 2;
	if (jpType == JT_Minor) return 1;
	return 0;
}

/* 记一条过程。满 48 条后不再记，结算继续。
   [7:0] 转次，0 是触发盘继承。[11:8] 事件。[15:12] 列。[19:16] 行。[31:20] 数值。 */
static void ThorEvt(RoundInfo_t* info, uint8_t spin, uint8_t evt, uint8_t col, uint8_t row, uint16_t amount)
{
	uint32_t v;
	if (info == NULL || info->nChestEvt >= TH_EVT_CAP) return;
	if (amount > 0x0FFF) amount = 0x0FFF;	// 数值只留 12 位
	v = (uint32_t)spin //转次
		| ((uint32_t)(evt & 15u) << 8)//事件
		| ((uint32_t)(col & 15u) << 12)//列
		| ((uint32_t)(row & 15u) << 16)//行
		| ((uint32_t)amount << 20);//数值
	info->ChestEvt[info->nChestEvt++] = v;
}

/* 新奖金图标的面值，单位是线注。策划没给初始面值，按总押注的 0.2/0.4/0.6/1/2/5 倍取。 */
static uint16_t ThorNewFace(void)
{
	uint32_t r = JRandFrom(0, 99);
	uint8_t i;
	uint8_t acc = 0;
	for (i = 0; i < 6; ++i)
	{
		acc = (uint8_t)(acc + kThFaceW[i]);
		if (r < acc) return kThFace[i];
	}
	return kThFace[0];
}

/* 底部空格掷一次：0 空，1 奖金，2 神锤，3 Mini，4 Minor，5 Major。权重是临时值。 */
static uint8_t ThorRollKind(void)
{
	uint32_t r = JRandFrom(0, 99);
	if (r < 60) return 0;	// 60% 不出
	if (r < 88) return 1;	// 28% 奖金
	if (r < 91) return 2;	// 3% 神锤
	if (r < 94) return 3;	// 3% Mini
	if (r < 97) return 4;	// 3% Minor
	return 5;				// 3% Major
}

/* 这档收集条是否还有一枚奖池彩金没落下。没有就不能收到满。 */
static uint8_t ThorPending(const RoundInfo_t* info, const uint8_t* used, uint8_t meter)
{
	uint8_t i;
	if (info == NULL || used == NULL) return 0;
	for (i = 0; i < info->nJPCount && i < GAME_Local_JP_MAX; ++i)
	{
		if (used[i]) continue;
		if (ThorMeterOf(info->JPTypeArray[i]) == meter) return 1;
	}
	return 0;
}

/* 收满后按 JPTypeArray 的顺序勾掉一枚同档彩金。金额仍在 JPBetArray，不进 BonusBet。 */
static void ThorMark(RoundInfo_t* info, uint8_t* used, uint8_t meter)
{
	uint8_t i;
	for (i = 0; i < info->nJPCount && i < GAME_Local_JP_MAX; ++i)
	{
		if (used[i]) continue;
		if (ThorMeterOf(info->JPTypeArray[i]) != meter) continue;
		used[i] = 1;
		return;
	}
}

/* 收集图标飞向对应彩金栏。Mini 满 3，Minor 满 4，Major 满 5。
   没有对应彩金时停在满格前；收满且还有下一枚时，槽先清空再计。 */
static void ThorCollect(RoundInfo_t* info, uint8_t spin, uint8_t meter, uint8_t* meters, uint8_t* used)
{
	uint8_t need;
	if (meter > 2 || meters == NULL) return;
	need = kThMeterNeed[meter];
	if (meters[meter] >= need)
	{
		if (!ThorPending(info, used, meter)) return;	// 这档已经没有待落彩金
		meters[meter] = 0;								// 收满后清空，才能再收一次
	}
	if ((uint8_t)(meters[meter] + 1) >= need && !ThorPending(info, used, meter))
		return;											// 再收一个就满，但本局不开这档彩金
	meters[meter]++;
	ThorEvt(info, spin, TH_EVT_COLLECT, meter, 0, meters[meter]);
	if (meters[meter] >= need)
		ThorMark(info, used, meter);
}

/* 在还没堆满 8 个的列里随机选一列。没有空列返回 0。 */
static int ThorPickRoom(const uint8_t* count, uint8_t* colOut)
{
	uint8_t slot[TH_COLS];
	uint8_t n = 0;
	uint8_t i;
	for (i = 0; i < TH_COLS; ++i)
	{
		if (count[i] < TH_ROWS)
			slot[n++] = i;
	}
	if (n == 0) return 0;
	*colOut = slot[JRandFrom(0, (uint32_t)(n - 1))];
	return 1;
}

/* 在已经落定的奖金图标里随机选一格，给增值用。盘上没有奖金图标返回 0。 */
static int ThorPickPrize(const uint8_t* count, uint8_t* colOut, uint8_t* rowOut)
{
	uint8_t cols[TH_BONUS_CELLS];
	uint8_t rows[TH_BONUS_CELLS];
	uint8_t n = 0;
	uint8_t c;
	uint8_t r;
	uint32_t pick;
	for (c = 0; c < TH_COLS; ++c)
	{
		for (r = 0; r < count[c]; ++r)
		{
			cols[n] = c;
			rows[n] = r;
			++n;
		}
	}
	if (n == 0) return 0;
	pick = JRandFrom(0, (uint32_t)(n - 1));
	*colOut = cols[pick];
	*rowOut = rows[pick];
	return 1;
}

/* 奖金图标落到该列当前最上面的空位。row 0 在最上，堆满 8 个就不再放。 */
static void ThorAddPrize(RoundInfo_t* info, uint8_t spin, uint8_t evt, uint8_t* count, uint16_t face[][TH_ROWS], uint8_t col, uint16_t value)
{
	uint8_t row;
	if (col >= TH_COLS || count[col] >= TH_ROWS) return;
	row = count[col];
	face[col][row] = value;
	count[col]++;
	ThorEvt(info, spin, evt, col, row, value);
}

/* 给一个已落位的奖金图标加上总押注的 0.3/0.5/0.8 倍，四舍五入成线注 8/13/20。 */
static void ThorBoost(RoundInfo_t* info, uint8_t spin, uint8_t* count, uint16_t face[][TH_ROWS])
{
	uint8_t col;
	uint8_t row;
	uint16_t add;
	uint32_t sum;
	if (!ThorPickPrize(count, &col, &row)) return;
	add = kThBoost[JRandFrom(0, 2)];
	sum = (uint32_t)face[col][row] + add;
	if (sum > 4095u) sum = 4095u;
	face[col][row] = (uint16_t)sum;
	ThorEvt(info, spin, TH_EVT_BOOST, col, row, add);
}

/* 神锤不占格。每次只触发 1 次功能，在生成和增值里二选一。 */
static void ThorHammer(RoundInfo_t* info, uint8_t spin, uint8_t* count, uint16_t face[][TH_ROWS])
{
	uint8_t times;
	uint8_t n;
	uint32_t roll;
	times = 1;								// 每次神锤只触发 1 次功能
	ThorEvt(info, spin, TH_EVT_HAMMER, 0, 0, times);
	for (n = 0; n < times; ++n)
	{
		uint8_t gen;
		uint8_t k;
		uint8_t col;
		int room = ThorPickRoom(count, &col);
		if (!room || JRandFrom(0, 1) == 1)	// 无空列强制增值，有空列时生成和增值各一半
		{
			ThorBoost(info, spin, count, face);
			continue;
		}
		roll = JRandFrom(0, 99);
		gen = (roll < 45) ? 1 : ((roll < 90) ? 2 : 3);	// 生成 1～2 个为主，3 个占 10%
		for (k = 0; k < gen; ++k)
		{
			if (!ThorPickRoom(count, &col))
			{
				ThorBoost(info, spin, count, face);	// 生成过程中空列用完，剩下的改成增值
				break;
			}
			ThorAddPrize(info, spin, TH_EVT_GEN, count, face, col, ThorNewFace());
		}
	}
}

/* 某列第一次堆到 8 个时记一条铺满。同一列只记一次。 */
static void ThorNoteFull(RoundInfo_t* info, uint8_t spin, const uint8_t* count, uint8_t* noted)
{
	uint8_t c;
	for (c = 0; c < TH_COLS; ++c)
	{
		if (count[c] >= TH_ROWS && !noted[c])
		{
			noted[c] = 1;
			ThorEvt(info, spin, TH_EVT_FULL, c, 0, TH_ROWS);
		}
	}
}

/* 是否已经有一列堆满。重转次数要等这时才出现。 */
static uint8_t ThorAnyFull(const uint8_t* count)
{
	uint8_t c;
	for (c = 0; c < TH_COLS; ++c)
	{
		if (count[c] >= TH_ROWS) return 1;
	}
	return 0;
}

/* 还差几个收集图标。同一档有多枚时，收满一枚后进度清零再计下一枚。 */
static uint8_t ThorNeedLeft(const RoundInfo_t* info, const uint8_t* meters, const uint8_t* used)
{
	uint8_t sim[3];
	uint8_t i;
	uint8_t left = 0;
	if (info == NULL || meters == NULL || used == NULL) return 0;
	sim[0] = meters[0];
	sim[1] = meters[1];
	sim[2] = meters[2];
	for (i = 0; i < info->nJPCount && i < GAME_Local_JP_MAX; ++i)
	{
		uint8_t meter;
		uint8_t need;
		if (used[i]) continue;
		meter = ThorMeterOf(info->JPTypeArray[i]);
		need = kThMeterNeed[meter];
		if (sim[meter] >= need)
			sim[meter] = 0;
		left = (uint8_t)(left + (uint8_t)(need - sim[meter]));
		sim[meter] = need;
	}
	return left;
}

/* 下一枚该收哪一档。found 为 0 表示没有待落彩金。 */
static uint8_t ThorNextMeter(const RoundInfo_t* info, const uint8_t* meters, const uint8_t* used, uint8_t* found)
{
	uint8_t sim[3];
	uint8_t i;
	*found = 0;
	if (info == NULL || meters == NULL || used == NULL) return 0;
	sim[0] = meters[0];
	sim[1] = meters[1];
	sim[2] = meters[2];
	for (i = 0; i < info->nJPCount && i < GAME_Local_JP_MAX; ++i)
	{
		uint8_t meter;
		uint8_t need;
		if (used[i]) continue;
		meter = ThorMeterOf(info->JPTypeArray[i]);
		need = kThMeterNeed[meter];
		if (sim[meter] >= need)
			sim[meter] = 0;
		if (sim[meter] < need)
		{
			*found = 1;
			return meter;
		}
	}
	return 0;
}

/* 底部 3 行里现在还能转的空格数。 */
static uint8_t ThorEmptyBottom(const uint8_t* count)
{
	uint8_t row;
	uint8_t col;
	uint8_t n = 0;
	for (row = TH_SPIN_ROW0; row < TH_ROWS; ++row)
	{
		for (col = 0; col < TH_COLS; ++col)
		{
			if (count[col] <= row)
				n++;
		}
	}
	return n;
}

/* 这一转末尾有几个空格必须出收集图标。次数还没出现时不强制，最后一转铺不满时除外。 */
static uint8_t ThorForceCount(const RoundInfo_t* info, const uint8_t* count, const uint8_t* meters, const uint8_t* used, int8_t respins, uint8_t spins)
{
	uint8_t need;
	uint8_t emptyNow;
	uint8_t leftSpins;
	uint8_t future;
	uint8_t must;
	need = ThorNeedLeft(info, meters, used);
	if (need == 0) return 0;
	if (respins > 0)
		leftSpins = (uint8_t)respins;					// 含这一转的剩余重转
	else if (respins < 0 && (uint8_t)(spins + 1) >= TH_PREFILL_MAX)
		leftSpins = 1;									// 铺不满，这一转就是最后一转
	else
		return 0;
	emptyNow = ThorEmptyBottom(count);
	if (emptyNow == 0) return 0;
	future = 0;
	if (leftSpins > 1)
		future = (uint8_t)(emptyNow * (uint8_t)(leftSpins - 1));
	if (need <= future) return 0;						// 后面的空格还够，这一转照常
	must = (uint8_t)(need - future);
	if (must > emptyNow) must = emptyNow;
	return must;
}

/* 只滚底部 3 行里还空着的格子。图标从上方堆，所以行号小于已堆个数的格子不再滚。
   神锤和收集图标不占格。forceN 是这一转最后几个空格，强制出收集图标，不出奖金和神锤。 */
static void ThorSpinBottom(RoundInfo_t* info, uint8_t spin, uint8_t* count, uint16_t face[][TH_ROWS], uint8_t* meters, uint8_t* used, uint8_t forceN)
{
	uint8_t rows[TH_CELLS];
	uint8_t cols[TH_CELLS];
	uint8_t nEmpty = 0;
	uint8_t forceFrom;
	uint8_t i;
	uint8_t row;
	uint8_t col;
	for (row = TH_SPIN_ROW0; row < TH_ROWS; ++row)
	{
		for (col = 0; col < TH_COLS; ++col)
		{
			if (count[col] > row) continue;	// 这一格已经被上面堆下来的图标占住
			rows[nEmpty] = row;
			cols[nEmpty] = col;
			nEmpty++;
		}
	}
	forceFrom = nEmpty;
	if (forceN > 0 && nEmpty > 0)
		forceFrom = (forceN >= nEmpty) ? 0 : (uint8_t)(nEmpty - forceN);
	for (i = 0; i < nEmpty; ++i)
	{
		uint8_t kind;
		row = rows[i];
		col = cols[i];
		if (count[col] > row) continue;		// 前面的神锤生成把这一格堆上了
		if (i >= forceFrom)
		{
			uint8_t found = 0;
			uint8_t meter = ThorNextMeter(info, meters, used, &found);
			if (found)
			{
				ThorCollect(info, spin, meter, meters, used);	// 强制收集，不占格
				continue;
			}
		}
		kind = ThorRollKind();
		if (kind == 1)
			ThorAddPrize(info, spin, TH_EVT_PRIZE, count, face, col, ThorNewFace());
		else if (kind == 2)
			ThorHammer(info, spin, count, face);
		else if (kind >= 3 && kind <= 5)
			ThorCollect(info, spin, (uint8_t)(kind - 3), meters, used);
	}
}

/* 空格不够、收集条仍没满时才用。补的是剩余进度，金额不加，主流程用 JPBetArray。 */
static void ThorForceJp(RoundInfo_t* info, uint8_t spin, uint8_t* meters, uint8_t* used)
{
	uint8_t i;
	if (info == NULL) return;
	for (i = 0; i < info->nJPCount && i < GAME_Local_JP_MAX; ++i)
	{
		uint8_t meter;
		uint8_t need;
		if (used[i]) continue;
		meter = ThorMeterOf(info->JPTypeArray[i]);
		need = kThMeterNeed[meter];
		if (meters[meter] >= need)
			meters[meter] = 0;
		while (meters[meter] < need)
		{
			meters[meter]++;
			ThorEvt(info, spin, TH_EVT_COLLECT, meter, 0, meters[meter]);
		}
		used[i] = 1;
	}
}

/* 先按普通连线算赔率，再乘这条线上的叠层倍数。stack 为 1 只当百搭，2 起才算倍数。同一条线上多个倍数相加。两个 2 倍是 4 倍。IDVec 仍是线号、连数、图标，不含倍数。 */
static int32_t ThorPayLines(Matrix_u* mxu, uint16_t* idVec, SlotGameConfig_t* gameConfig, GameInstanceId_t gameId, const uint8_t* stack)
{
	uint8_t i;
	uint8_t idVecCount = 0;
	uint64_t total = 0;

	(void)gameId;
	if (mxu == NULL || idVec == NULL || gameConfig == NULL) return 0;
	for (i = 0; i < GE_MaxIDNum; ++i) idVec[i] = 0;
	for (i = 0; i < gameConfig->header.lineCount; ++i)
	{
		CheckOnLineResult_t clr;
		uint32_t odds;
		uint32_t mul = 0;					// 这条线上的倍数和，没有倍数格时后面按 1 倍
		uint8_t k;
		CheckOnLineResult_Init(&clr);
		checkOnLine_Defaults(mxu, i, &clr, gameConfig);
		if (!clr.bIsEliminate) continue;
		odds = GET_BET_VALUE(gameConfig->header.id, clr.nAvailChessType, clr.nEliminateNum - 2);
		if (odds == 0) continue;
		for (k = 0; k < clr.nEliminateNum && k < 5; ++k)
		{
			uint8_t pos = clr.posVec[k];
			if (stack != NULL && pos < TH_CELLS && stack[pos] >= 2)	// 2 个叠一起是 2 倍，再叠一个加 1
				mul += stack[pos];			// 同一条线上的倍数相加，两个 2 倍是 4 倍
		}
		if (mul == 0)						// 这条线上没有倍数格
			mul = 1;
		total += (uint64_t)odds * mul;
		if (idVecCount < GE_MaxIDNum)
			idVec[idVecCount++] = (uint16_t)((uint32_t)i * 1000u + (uint32_t)clr.nEliminateNum * 100u + clr.nAvailChessType);
		mxu->resultType = RT_Win;
	}
	mxu->idVecSize = idVecCount;
	if (total > 2000000000ull) total = 2000000000ull;
	return (int32_t)total;
}

void GameResult_3984_GenNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Normal(info, inst, mxu, betVal, matrixBet, idVec, gameId);
}

void GameResult_3984_GenLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId)
{
	GameResult_Generic_Lose(inst, loseMxu, idVec, gameId);
}

void GameResult_3984_ApplyDebugMode(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId)
{
#ifdef _DebugControlMode
	if (inst == NULL) return;
	GameResult_DebugApplyFeature(info, inst, mxu, betVal, matrixBet, idVec, gameId, inst->gameConfig.header.Scatter, TH_FREE_NEED, inst->gameConfig.header.Bonus, TH_BONUS_NEED);
#else
	(void)info; (void)inst; (void)mxu; (void)betVal; (void)matrixBet; (void)idVec; (void)gameId;
#endif
}

void GameResult_3984_GenFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId)
{												
	uint8_t stock;								// 转盘抽出的百搭总个数
	uint8_t remain;								// 还没派出去的百搭个数
	uint8_t index;								// 当前生成到第几转，从 0 起


	if (info == NULL || inst == NULL) return;	
	info->nFreeNum = TH_FREE_SPINS;				
	info->nFreeBet = 0;							
	stock = kThStock[JRandFrom(0, 5)];			// 六档等概率：24/27/30/33/36/40
	info->nGoldBullCount[0] = stock;			// 存库存，下发时写成 WildStock
	remain = stock;								// 一开始全部还没派

	for (index = 0; index < info->nFreeNum; ++index)	
	{											
		Matrix_u mxu;							// 原矩阵
		uint8_t stack[TH_CELLS];				// 15 格各自叠了几个百搭
		uint8_t place = 0;						// 要派出去的百搭个数
		uint8_t spinsLeft;						// 含这一转在内还剩几转
		uint8_t n;								// 派发和写盘的循环下标
		uint16_t idVec[GE_MaxIDNum];			// 中奖线
		int32_t win;							// 乘完倍数后的线奖

		NatureAlg_GenRndMxu(inst->gameConfig.header.freeRollTableId, &mxu, inst->gameConfig.header.rowCount); 
		memset(stack, 0, sizeof(stack));		// 这一转的叠层先清掉
		spinsLeft = (uint8_t)(info->nFreeNum - index);	
		if (spinsLeft == 0) spinsLeft = 1;		
		// 每个还没派的百搭单独抽一次落不落在这一局
		for (n = 0; n < remain; ++n)			
		{										
			if (JRandFrom(0, (uint32_t)(spinsLeft - 1)) == 0)	// 抽中 0 就落在这一转，概率是 1/剩余转数
				place++;						// 这一转多派一个
		}										
		if (place > remain) place = remain;		// 派发个数不能超过剩余库存
		remain = (uint8_t)(remain - place);		// 扣掉这一转派走的，最后一转会把剩下的全部派完
		// 把这一局选中的百搭逐个丢到盘上
		for (n = 0; n < place; ++n)			
		{										
			uint8_t cell = (uint8_t)JRandFrom(0, TH_CELLS - 1);	// 15 格里随机一格，允许重叠
			if (stack[cell] < 120) stack[cell]++;	// 该格叠层加 1，上限只为防止溢出
		}
		// 把叠层写进结果，并改结算盘
		for (n = 0; n < TH_CELLS; ++n)			
		{										
			info->WildPosArray[index][n] = (int8_t)stack[n];	// 0 没派到，1 单个百搭，2 起是倍数
			if (stack[n] > 0)					
				mxu.dataArray[n] = inst->gameConfig.header.Wild;	// 换成百搭，原符号不再参与连线
		}										
		win = ThorPayLines(&mxu, idVec, &inst->gameConfig, gameId, stack);	// 连线赔率再乘这条线上的叠层倍数
		info->FreeBetArray[index] = (uint32_t)win;
		info->nFreeBet += (uint32_t)win;		
		memset(info->FreeIDVec[index], 0, sizeof(info->FreeIDVec[index]));	
		for (n = 0; n < mxu.idVecSize && n < GE_MaxIDNum; ++n)	
			info->FreeIDVec[index][n] = idVec[n];	
		Matrix_u_copy(&info->pFreeMxu[index], &mxu);	
	}										
}											

void GameResult_3984_GenBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId)
{												
	uint8_t count[TH_COLS];						// 每列已经堆了几个奖金图标，最多 8
	uint16_t face[TH_COLS][TH_ROWS];			// 每格面值，单位是线注
	uint8_t meters[3];							// 0 Mini、1 Minor、2 Major 的当前进度
	uint8_t used[GAME_Local_JP_MAX];			// 保持全 0。本函数没有待落彩金，收集条因此停在满格前
	uint8_t noted[TH_COLS];						// 这一列是否已经记过铺满，避免重复记
	uint8_t col;								// 当前列，0 到 4
	uint8_t row;								// 当前行，0 在最上
	uint8_t i;									// 扫描触发盘 15 格的下标
	uint8_t spins = 0;							// 已经滚过的次数
	int8_t respins = -1;						// -1 表示重转次数还没出现
	uint8_t fullCols = 0;						// 最后铺满的列数

	memset(count, 0, sizeof(count));			
	memset(face, 0, sizeof(face));				
	memset(meters, 0, sizeof(meters));			
	memset(used, 0, sizeof(used));				
	memset(noted, 0, sizeof(noted));			
	memset(info->BonusData, 0, sizeof(info->BonusData));	
	info->nChestEvt = 0;						
	memset(info->ChestEvt, 0, sizeof(info->ChestEvt));	
	info->nBonusBet = 0;				

	// 扫触发盘 15 格，把奖金图标继承进来
	for (i = 0; i < TH_CELLS; ++i)				
	{											
		if (bonusMxu->dataArray[i] != inst->gameConfig.header.Bonus) continue;	
		col = (uint8_t)(i % TH_COLS);			
		row = count[col];						
		face[col][row] = ThorNewFace();			// 随机一个初始面值
		count[col]++;							
		ThorEvt(info, 0, TH_EVT_PRIZE, col, row, face[col][row]);	
	}			

	// 总转数有上限，避免一直不铺满时转不停
	while (spins < TH_SPIN_MAX)				
	{										
		if (respins == 0) break;				
		spins++;								
		ThorSpinBottom(info, spins, count, face, meters, used, 0);	// 普通局不强制收集
		ThorNoteFull(info, spins, count, noted);	// 这一转里新铺满的列记一条
		if (respins > 0)						
		{										
			respins--;						
			if (respins == 0) break;			
		}		
		// 次数还没出现，并且现在有列铺满
		if (respins < 0 && ThorAnyFull(count))
		{										
			respins = TH_RESPINS;				
			ThorEvt(info, spins, TH_EVT_RESPIN, 0, 0, TH_RESPINS);	
		}									
		else if (respins < 0 && spins >= TH_PREFILL_MAX)	
		{									
			break;								
		}										
	}											

	for (col = 0; col < TH_COLS; ++col)			
	{											
		if (count[col] < TH_ROWS) continue;		// 没堆满 8 个的列不结算，BonusData 保持 0
		fullCols++;								
		for (row = 0; row < TH_ROWS; ++row)		
		{										
			uint8_t idx = (uint8_t)(row * TH_COLS + col);
			info->BonusData[idx] = face[col][row];	
			info->nBonusBet += face[col][row];	
		}										
	}											
	info->BlindSymbol = (int8_t)fullCols;		
}												

void GameResult_3984_GenJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* jackpotMxu, GameInstanceId_t gameId)
{												
	uint8_t count[TH_COLS];						// 每列已经堆了几个奖金图标，最多 8
	uint16_t face[TH_COLS][TH_ROWS];			// 每格面值，单位是线注。彩金金额不写在这里
	uint8_t meters[3];							// 0 Mini、1 Minor、2 Major 的当前进度
	uint8_t used[GAME_Local_JP_MAX];			// 奖池抽出的每一枚彩金是否已经落下
	uint8_t noted[TH_COLS];						// 这一列是否已经记过铺满，避免重复记
	uint8_t col;								// 当前列，0 到 4
	uint8_t row;								// 当前行，0 在最上
	uint8_t i;									// 扫描触发盘 15 格的下标
	uint8_t spins = 0;							// 已经滚过的次数
	int8_t respins = -1;						// -1 表示重转次数还没出现
	uint8_t fullCols = 0;						// 最后铺满的列数


	memset(count, 0, sizeof(count));			
	memset(face, 0, sizeof(face));				
	memset(meters, 0, sizeof(meters));			
	memset(used, 0, sizeof(used));				
	memset(noted, 0, sizeof(noted));			
	memset(info->BonusData, 0, sizeof(info->BonusData));	
	info->nChestEvt = 0;						
	memset(info->ChestEvt, 0, sizeof(info->ChestEvt));	
	info->nBonusBet = 0;		

	// 扫触发盘 15 格，把奖金图标继承进来
	for (i = 0; i < TH_CELLS; ++i)				
	{										
		if (jackpotMxu->dataArray[i] != inst->gameConfig.header.Bonus) continue;	
		col = (uint8_t)(i % TH_COLS);			// 格子所在列
		if (count[col] >= TH_ROWS) continue;	// 这一列已经堆满 8 个，不再放
		row = count[col];						
		face[col][row] = ThorNewFace();			
		count[col]++;							
		ThorEvt(info, 0, TH_EVT_PRIZE, col, row, face[col][row]);	// 转次 0 表示继承，还没开始重转
	}											

	while (spins < TH_SPIN_MAX)					// 总转数有上限，避免一直不铺满时转不停
	{											
		if (respins == 0) break;				
		spins++;
		{
			uint8_t forceN = ThorForceCount(info, count, meters, used, respins, (uint8_t)(spins - 1));	// 后面空格不够时，这一转末尾强制出收集 
			ThorSpinBottom(info, spins, count, face, meters, used, forceN);
		}
		ThorNoteFull(info, spins, count, noted);	// 这一转里新铺满的列记一条
		// 重转次数已经出现，这一转要扣次数
		if (respins > 0)						
		{										
			respins--;							
			if (respins == 0) break;			
		}										
		// 次数还没出现，并且现在有列铺满
		if (respins < 0 && ThorAnyFull(count))	
		{										
			respins = TH_RESPINS;			
			ThorEvt(info, spins, TH_EVT_RESPIN, 0, 0, TH_RESPINS);	// 记下重转开始
		}										
		else if (respins < 0 && spins >= TH_PREFILL_MAX)	// 还没有任何列铺满
		{									
			break;								
		}										
	}											

	ThorForceJp(info, spins, meters, used);		// 空格仍不够时，才把剩下的进度补满

	for (col = 0; col < TH_COLS; ++col)			
	{											
		if (count[col] < TH_ROWS) continue;		// 没堆满 8 个的列不结算
		fullCols++;								
		for (row = 0; row < TH_ROWS; ++row)		
		{									
			uint8_t idx = (uint8_t)(row * TH_COLS + col);	
			info->BonusData[idx] = face[col][row];	
			info->nBonusBet += face[col][row];	
		}										
	}											
	info->BlindSymbol = (int8_t)fullCols;		// 铺满列数，下发时写成 FullCols
}											

void GameResult_3984_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec)
{
	uint8_t i;
	if (pRes == NULL || info == NULL || Mxu == NULL || idVec == NULL) return;
	pRes->resType = resType;
	Matrix_u_copy(&pRes->matrix, Mxu);
	for (i = 0; i < Mxu->idVecSize && i < GE_MaxIDNum; ++i)
		pRes->IDVec[i] = idVec[i];

	if (resType == RT_FreeWin)
	{
		pRes->nTotalFreeBet = (int32_t)info->nFreeBet;
		pRes->nTotalFreeTime = info->nFreeNum;
		pRes->nGoldBullCount = info->nGoldBullCount[0];	// 百搭库存，JSON 字段 WildStock
		pRes->matrix.idVecSize = Mxu->idVecSize;
		for (i = 0; i < GE_MaxFreeNum; ++i)
			pRes->FreeBetArray[i] = (int32_t)info->FreeBetArray[i];
	}
	else if (resType == RT_BonusWin)
	{
		pRes->nBonusBet = (int32_t)info->nBonusBet;
		pRes->nBonusType = info->nBonusType;
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol;	// 铺满列数，JSON 字段 FullCols
		for (i = 0; i < GE_BonusDataMaxNum; ++i)
			pRes->BonusData[i] = info->BonusData[i];	// 只用前 40 格，下标 = 行 * 5 + 列
		pRes->nChestEvt = info->nChestEvt;
		for (i = 0; i < GE_ChestEvtMax; ++i)
			pRes->ChestEvt[i] = info->ChestEvt[i];
		pRes->matrix.idVecSize = Mxu->idVecSize;
	}
	else if (resType == RT_Jackpot)
	{
		pRes->nBonusBet = (int32_t)info->nBonusBet;
		pRes->nBonusType = info->nBonusType;
		pRes->BlindSymbol = (uint8_t)info->BlindSymbol;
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

void GameResult_3984_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx)
{
	uint8_t i;
	uint8_t lineNum = 0;
	if (pRes == NULL || info == NULL) return;
	if (freeIdx < 0 || freeIdx >= GE_MaxFreeNum) return;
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
	memcpy(pRes->WildPosArray, info->WildPosArray[freeIdx], sizeof(pRes->WildPosArray)); // 赠送局下发 WildPos
}

int8_t* OutResToJson_3984(OutResult_t* outRes, GameInstance_t* inst)
{
	char* strRes;
	size_t used = 0;
	int8_t* idVecStr = NULL;
	int8_t* matrixStr = NULL;
	int8_t cells;

	if (outRes == NULL || inst == NULL) return NULL;
	strRes = (char*)malloc(4096);
	if (strRes == NULL) return NULL;
	cells = (int8_t)inst->gameConfig.header.wheelChessNum;
	strRes[0] = '\0';
	append_format(strRes, 4096, &used, "{");
	append_format(strRes, 4096, &used, "\"OpenType\":%d,", outRes->openType);
	append_format(strRes, 4096, &used, "\"ResultType\":%d,", outRes->resType);
	idVecStr = ArrayU16ToString(outRes->IDVec, GE_MaxIDNum, 0);
	append_format(strRes, 4096, &used, "\"IDVec\":%s,", idVecStr ? (const char*)idVecStr : "[]");
	matrixStr = ByteArrayToString(outRes->matrix.dataArray, cells);
	append_format(strRes, 4096, &used, "\"Matrix\":%s,", matrixStr ? (const char*)matrixStr : "[]");

	if (outRes->resType == RT_FreeWin)
	{
		int8_t* freeBetStr;
		append_format(strRes, 4096, &used, "\"TotalFreeBet\":%d,", outRes->nTotalFreeBet);
		append_format(strRes, 4096, &used, "\"TotalFreeTime\":%d,", outRes->nTotalFreeTime);
		append_format(strRes, 4096, &used, "\"WildStock\":%d,", outRes->nGoldBullCount);
		freeBetStr = ArrayToString((int32_t*)outRes->FreeBetArray, outRes->nTotalFreeTime, 1);
		append_format(strRes, 4096, &used, "\"FreeBetArray\":%s,", freeBetStr ? (const char*)freeBetStr : "[]");
		free(freeBetStr);
	}
	if (outRes->openType == OT_Give)
	{
		int32_t wilds[TH_CELLS];
		int8_t* wildStr;
		uint8_t i;
		for (i = 0; i < TH_CELLS; ++i)
			wilds[i] = outRes->WildPosArray[i];
		wildStr = ArrayToString(wilds, TH_CELLS, 1);
		append_format(strRes, 4096, &used, "\"WildPos\":%s,", wildStr ? (const char*)wildStr : "[]");
		free(wildStr);
	}
	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot)
	{
		int8_t* bonusStr;
		int8_t* chestStr;
		append_format(strRes, 4096, &used, "\"BonusBet\":%d,", outRes->nBonusBet);
		append_format(strRes, 4096, &used, "\"FullCols\":%d,", outRes->BlindSymbol);
		bonusStr = ArrayU16ToString(outRes->BonusData, TH_BONUS_CELLS, 1);
		append_format(strRes, 4096, &used, "\"BonusData\":%s,", bonusStr ? (const char*)bonusStr : "[]");
		free(bonusStr);
		chestStr = ArrayToString((int32_t*)outRes->ChestEvt, outRes->nChestEvt, 1);
		append_format(strRes, 4096, &used, "\"ChestEvt\":%s,", chestStr ? (const char*)chestStr : "[]");
		free(chestStr);
	}
	if (outRes->resType == RT_Jackpot)
	{
		int8_t* jpTypeStr;
		int8_t* jpBetStr;
		jpTypeStr = ByteArrayToString((int8_t*)outRes->JPTypeArray, (int8_t)outRes->nJPCount);
		jpBetStr = ArrayToString((int32_t*)outRes->JPBetArray, outRes->nJPCount, 1);
		append_format(strRes, 4096, &used, "\"JPCount\":%d,", outRes->nJPCount);
		append_format(strRes, 4096, &used, "\"JPTypeArray\":%s,", jpTypeStr ? (const char*)jpTypeStr : "[]");
		append_format(strRes, 4096, &used, "\"JPBetArray\":%s,", jpBetStr ? (const char*)jpBetStr : "[]");
		append_format(strRes, 4096, &used, "\"TotalJackpotBet\":%d,", outRes->nTotalJackpotBet);
		free(jpTypeStr);
		free(jpBetStr);
	}
	append_format(strRes, 4096, &used, "\"TotalBet\":%d", outRes->nMatrixBet);
	append_format(strRes, 4096, &used, "}");
	free(idVecStr);
	free(matrixStr);
	return (int8_t*)strRes;
}

void OutResToSenv_3984(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId)
{
	int32_t pos = 0;
	int32_t i;
	uint8_t cells;
	if (outRes == NULL || inst == NULL || res == NULL) return;
	cells = inst->gameConfig.header.wheelChessNum;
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

	if (outRes->resType == RT_FreeWin)
	{
		res[pos++] = outRes->nTotalFreeTime;
		res[pos++] = outRes->nTotalFreeBet;
		for (i = 0; i < outRes->nTotalFreeTime && i < GE_MaxFreeNum; ++i)
			res[pos++] = outRes->FreeBetArray[i];
		res[pos++] = outRes->nGoldBullCount;	// WildStock
	}
	if (outRes->openType == OT_Give)			// 15 个叠层，0 表示这格没派到
	{
		for (i = 0; i < TH_CELLS; ++i)
			res[pos++] = outRes->WildPosArray[i];
	}
	if (outRes->resType == RT_BonusWin || outRes->resType == RT_Jackpot)
	{
		res[pos++] = outRes->nBonusBet;
		res[pos++] = outRes->BlindSymbol;
		for (i = 0; i < TH_BONUS_CELLS; ++i)
			res[pos++] = outRes->BonusData[i];
		res[pos++] = outRes->nChestEvt;
		for (i = 0; i < outRes->nChestEvt && i < GE_ChestEvtMax; ++i)
			res[pos++] = (int32_t)outRes->ChestEvt[i];
	}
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

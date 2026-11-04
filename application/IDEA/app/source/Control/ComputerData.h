#ifndef _ComputerData_H_
#define _ComputerData_H_

#include "qs.h"

typedef uint32_t GameInstanceId_t;			// 游戏实例 ID（取值范围）
#define GAME_ID_INVALID 0					// 游戏 ID 无效值
#define PAY_WAY_LINE 0						//9 10 15 30 50   payway line
#define PAY_WAY_WAY 1						//243 1024 2048	  payway way
#define GAME_INSTANCE_ID_MAX 2				// 最大支持的游戏实例数量
#define GAME_Local_JP_MAX 3					// 本地 JP 档位最大值
#define RollTabel_MAX  7					// 滚轮表数量上限
#define ROW_MAX 4							// 行数（与盘面行数对应）
#define COL_MAX 5							// 列数
#define ROLLTABEL_COL_MAX  100				// 每局滚轮表列数上限
#define Score_Scale  1000					// 分数缩放系数
#define DEBUG_WINLOSE_MAX_TRY 100			//debug循环 
// 调试模式枚举
#define DCM_Normal 0
#define DCM_PointResData 1

// 展会模式模式枚举
#define ExhibitionMode_Open 0
#define ExhibitionMode_Close 1


// 全局常量参数
#define GE_WheelChessMaxNum 15 // 转盘格子总数
#define GE_BonusDataMaxNum 40  // 奖金格上限。3990 皇家宝库 8 行 40 格，普通盘面仍是 15
#define GE_ChestEvtMax 80      // 过程事件条数上限。3985 宝箱、3986 开格过程，每条 1 个 int32。15 格×每格最多 4 次，留余量
#define GE_WheelChess3x5Num 15 // 3x5 转盘格子数
#define GE_WheelChess4X5Num 20  // 4x5 转盘格子数
#define GE_MaxIDNum 50
#define GE_Line9Num   9   // 9 条线
#define GE_Line15Num  15  // 15 条线
#define GE_Line20Num  20  // 20 条线
#define GE_Line25Num  25  // 25 条线
#define GE_Line30Num  30  // 30 条线
#define GE_Line50Num  50  // 50 条线
#define GE_MaxFreeNum  25 // 最大免费局次数。


// 结果类型（RT）
#define RT_Lose 0
#define RT_Win 1
#define RT_FreeWin 2
#define RT_BonusWin 3
#define RT_Jackpot  4 
#define RT_JackpotOnline  5

// 打开类型（OT）
#define OT_Normal 0
#define OT_Give   1

// JP 类型（JT）
#define JT_None -1
#define JT_Major 0
#define JT_Minor 1
#define JT_Mini 2

void append_raw(char* buffer, size_t buffer_size, size_t* used, const char* src);
void append_char(char* buffer, size_t buffer_size, size_t* used, char c);
void append_uint64_dec(char* buffer, size_t buffer_size, size_t* used, uint64_t value);
void append_int64_dec(char* buffer, size_t buffer_size, size_t* used, int64_t value);
void append_format(char* buffer, size_t buffer_size, size_t* used, const char* format, ...);

// JP 参数
extern  int32_t JPWeight[4];// JP 权重：d0=总JP，d1=Major，d2=Minor，d3=Mini
extern  int32_t JPDrawRateUnit[8];// JP 抽取率单位表（对应倍率档位）
extern  int32_t CenterJPDrawRate[8];// 中心奖池抽取率单位表（对应倍率档位）

//---------------------------------------下注表------------------------------------------------//
//3985 美杜莎，header.id = 0
static const uint16_t gMeiDuSha_3985_BetArray[12][4] = {
	{0, 2, 5, 20}, // 0 J
	{0, 3, 10, 40}, // 1 Q
	{0, 5, 15, 60}, // 2 K
	{0, 7, 20, 100}, // 3 A
	{0, 10, 30, 160}, // 4 蛇戒指
	{0, 15, 40, 200}, // 5 蛇鳞手镯
	{0, 20, 60, 300}, // 6 宝石项链
	{0, 25, 80, 400}, // 7 圣杯
	{0, 50, 200, 1000}, // 8 美杜莎
	{0, 0, 0, 0}, // 9 Wild
	{0, 0, 0, 0}, // 10 Scatter
	{0, 0, 0, 0}, // 11 Bonus
};
// 3986 波塞冬，header.id = 1
static const uint16_t gBoSaiDong_3986_BetArray[12][4] = {
	{0, 2, 5, 20}, // 0 J
	{0, 3, 10, 40}, // 1 Q
	{0, 5, 15, 60}, // 2 K
	{0, 7, 20, 100}, // 3 A
	{0, 10, 30, 160}, // 4 海星
	{0, 15, 40, 200}, // 5 水母
	{0, 20, 60, 300}, // 6 章鱼
	{0, 25, 80, 400}, // 7 海豚
	{0, 50, 200, 1000}, // 8 波塞冬
	{0, 0, 0, 0}, // 9 Wild
	{0, 0, 0, 0}, // 10 Scatter
	{0, 0, 0, 0}, // 11 Bonus
};
static const uint16_t(*gBetArray[GAME_INSTANCE_ID_MAX])[4] = {
	gMeiDuSha_3985_BetArray,
	gBoSaiDong_3986_BetArray,
};
#define GET_BET_VALUE(game_id, row, col) (gBetArray[game_id][row][col])
//---------------------------------------线检查表------------------------------------------------//
static const uint8_t gMeiDuSha_3985_Line25[GE_Line25Num * COL_MAX] = {
	1,1,1,1,1,//1
	0,0,0,0,0,//2
	2,2,2,2,2,//3
	0,1,2,1,0,//4
	2,1,0,1,2,//5

	0,0,1,2,2,//6
	2,2,1,1,0,//7
	1,0,1,2,1,//8
	1,2,1,0,1,//9
	0,1,1,1,0,//10

	2,1,1,1,2,//11
	1,0,0,1,2,//12
	1,2,2,1,0,//13
	1,1,0,1,2,//14
	1,1,2,1,0,//15

	0,0,1,2,1,//16
	0,0,1,0,1,//17
	1,0,1,2,2,//18
	1,2,1,0,0,//19
	0,0,0,1,2,//20

	2,2,2,1,0,//21
	0,1,2,2,2,//22
	2,1,0,0,0,//23
	0,1,0,1,0,//24
	2,1,2,1,2,//25
};
static const uint8_t gBoSaiDong_3986_Line25[GE_Line25Num * COL_MAX] = {
	1,1,1,1,1,//1
	0,0,0,0,0,//2
	2,2,2,2,2,//3
	0,1,2,1,0,//4
	2,1,0,1,2,//5

	0,0,1,2,2,//6
	2,2,1,1,0,//7
	1,0,1,2,1,//8
	1,2,1,0,1,//9
	0,1,1,1,0,//10

	2,1,1,1,2,//11
	1,0,0,1,2,//12
	1,2,2,1,0,//13
	1,1,0,1,2,//14
	1,1,2,1,0,//15

	0,0,1,2,1,//16
	0,0,1,0,1,//17
	1,0,1,2,2,//18
	1,2,1,0,0,//19
	0,0,0,1,2,//20

	2,2,2,1,0,//21
	0,1,2,2,2,//22
	2,1,0,0,0,//23
	0,1,0,1,0,//24
	2,1,2,1,2,//25
};
static const uint8_t* gLineCheckArray[GAME_INSTANCE_ID_MAX] = {
	gMeiDuSha_3985_Line25,
	gBoSaiDong_3986_Line25,
};
#define GET_LINE_VALUE(game, line, col) (gLineCheckArray[game][(line) * COL_MAX + (col)] * COL_MAX + col)
//---------------------------------------免费时长------------------------------------------------//
// 3/4/5 个 Scatter。下标 = 个数 - 3
static const uint8_t gMeiDuSha_3985_FreeTime[6] = { 8, 10, 12, 0, 0, 0 };
static const uint8_t gBoSaiDong_3986_FreeTime[6] = { 10, 15, 25, 0, 0, 0 };
static const uint8_t* gFreeTime[GAME_INSTANCE_ID_MAX] = {
	gMeiDuSha_3985_FreeTime,
	gBoSaiDong_3986_FreeTime,
};
#define GET_FREE_TIME(game_id, level)   (gFreeTime[game_id][level])
//---------------------------------------滚轮表------------------------------------------------//
// 3985 普通。9 Wild、10 Scatter、11 Bonus。免费轴不出 Bonus。列长 58/67/53/70/62
static const uint8_t gMeiDuSha_3985_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{3,5,0,9,1,7,3,0,2,2,7,1,2,5,6,4,8,11,3,6,5,5,3,11,4,6,7,1,8,8,8,5,0,2,9,0,6,3,9,4,4,1,3,1,1,7,6,7,11,6,5,2,2,4,4,10,0,0},
	{6,2,11,2,0,6,3,10,6,11,1,4,5,2,7,3,1,3,6,6,7,2,0,6,0,1,1,9,7,5,8,7,8,7,9,8,0,3,3,3,5,2,1,3,11,4,4,8,6,1,7,4,0,0,4,9,2,5,1,8,5,2,0,4,5,5,4},
	{0,9,7,5,3,1,0,10,6,6,7,1,4,2,6,3,7,0,11,1,2,10,0,2,5,3,8,4,9,4,3,7,8,8,4,1,4,11,8,9,6,1,0,3,11,0,7,6,2,2,5,5,5},
	{9,3,0,7,3,0,0,8,7,1,4,5,0,2,5,6,3,2,0,4,1,10,7,0,1,6,10,7,6,3,9,5,8,7,8,3,4,6,5,4,1,11,11,6,2,1,6,11,2,3,7,5,4,0,1,3,2,2,6,5,9,5,8,4,1,2,9,4,7,8},
	{0,7,7,5,1,2,2,5,10,11,2,0,0,5,5,0,4,4,0,1,6,2,0,3,8,4,10,1,11,8,8,3,9,11,5,4,7,7,3,1,6,1,0,9,7,4,4,1,6,9,8,6,3,3,6,8,6,2,3,2,7,5},
};
// 3985 免费。9 Wild、10 Scatter。加次由 WildPosArray 标记。列长 64/56/69/51/61
static const uint8_t gMeiDuSha_3985_Free_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{8,1,6,3,2,9,6,4,8,10,8,7,4,0,3,3,7,0,1,10,0,8,3,2,5,4,0,3,5,4,9,5,1,10,0,4,1,1,1,7,1,9,0,3,7,5,2,5,6,8,10,2,2,0,7,6,6,2,2,6,10,7,4,5},
	{1,2,3,10,4,5,0,0,1,3,4,7,3,5,2,0,10,3,2,0,6,2,6,9,7,3,0,9,7,1,8,0,7,10,9,5,8,7,4,1,1,4,6,4,2,8,1,6,3,2,6,5,4,10,5,8},
	{6,5,7,1,4,4,3,1,5,7,3,7,2,6,4,8,6,4,10,6,10,0,3,3,5,6,1,3,5,9,0,3,10,4,4,10,5,7,2,1,10,6,0,4,9,6,1,0,7,9,0,3,2,8,2,1,8,0,2,0,2,7,8,2,7,5,5,1,8},
	{0,2,6,7,4,5,6,10,10,9,4,6,1,10,3,1,2,9,0,9,6,5,3,2,7,1,4,6,3,7,5,8,5,4,1,2,5,3,7,7,4,2,0,1,0,8,3,0,8,8,10},
	{2,8,3,8,4,5,3,3,7,8,7,2,1,6,10,5,9,8,6,1,7,6,1,8,3,9,2,10,1,6,5,6,4,1,5,2,3,0,7,10,5,2,5,3,4,6,7,0,10,10,0,7,0,2,4,4,1,4,9,0,0},
};
// 3986 普通。9 Wild、10 Scatter、11 Bonus。列长 60/68/54/66/57
static const uint8_t gBoSaiDong_3986_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{4,2,10,9,6,8,0,6,3,2,7,3,1,4,1,0,11,7,8,8,0,1,7,4,3,4,4,8,0,10,1,9,3,5,7,6,5,8,4,9,2,5,7,6,2,7,2,3,1,5,5,10,5,2,6,0,6,1,3,0},
	{3,7,1,4,7,6,5,5,7,4,4,5,10,3,2,0,1,9,8,1,7,7,6,8,3,2,5,0,5,2,7,8,3,6,0,11,2,0,6,1,0,10,0,3,4,8,3,1,5,9,2,2,2,10,0,7,3,8,4,4,4,6,9,1,6,5,1,6},
	{4,4,8,3,1,3,6,2,10,4,7,1,8,10,7,5,1,6,0,4,1,3,7,4,0,8,9,8,0,0,9,2,5,1,2,10,6,3,5,11,7,2,0,0,9,2,1,2,3,5,5,7,6,6},
	{4,2,6,6,3,8,2,11,9,3,4,7,8,9,5,10,10,5,0,6,7,9,7,0,1,2,1,4,7,2,4,0,0,3,5,4,3,0,2,6,1,3,2,1,5,8,0,1,1,11,10,8,1,6,5,6,4,4,3,0,2,7,3,5,7,8},
	{2,4,0,2,3,8,7,0,0,7,5,7,8,2,9,6,8,5,5,7,4,3,0,3,6,1,10,3,10,3,10,1,5,9,11,9,2,0,4,5,3,1,6,4,6,5,2,2,1,1,6,0,8,7,4,4,1},
};
// 3986 免费。第 1、5 列打乱。第 2~4 列成组，只打乱组序。列长 63/70/65/59/52
static const uint8_t gBoSaiDong_3986_Free_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{9,1,4,5,2,5,8,9,6,3,2,2,3,3,0,8,8,9,0,0,3,6,4,1,5,9,3,4,0,5,9,5,7,1,7,0,4,7,0,2,4,5,3,2,1,4,2,8,7,6,2,1,6,6,0,8,8,6,7,7,1,1,9},
	{7,7,7,7,7,7,7,7,7,7,7,7,7,7,0,0,0,0,0,0,0,0,0,0,0,4,4,4,4,4,4,4,9,9,9,9,9,9,9,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,8,8,8,8,8,8},
	{9,9,9,9,9,9,4,4,4,4,4,4,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,7,7,7,7,7,4,4,4,4,4,4,0,0,0,0,0,0,0,0,8,8,8,8,8,8,8},
	{4,4,4,4,4,4,4,4,4,4,4,4,9,9,9,9,9,9,0,0,0,0,0,0,0,0,0,0,0,7,7,7,7,7,7,7,7,7,7,7,7,0,0,0,0,0,0,8,8,8,8,8,8,0,0,0,0,0,0},
	{1,3,2,0,0,8,7,0,6,2,3,7,8,0,1,4,9,4,7,5,9,3,6,1,9,1,8,1,5,4,3,1,0,5,4,9,2,2,7,2,8,5,6,5,6,3,9,6,0,7,4,8},
};

static const uint8_t(*RollTable[RollTabel_MAX])[ROLLTABEL_COL_MAX] = {
	gMeiDuSha_3985_RollTable,
	gMeiDuSha_3985_Free_RollTable,
	gBoSaiDong_3986_RollTable,
	gBoSaiDong_3986_Free_RollTable,
};
#define GET_ROLL_VALUE(table_idx, col, row) (RollTable[table_idx][col][row])
//---------------------------------------RT 尺寸表。下标与 RollTable 一致：0/1 美杜莎普通/免费，2/3 波塞冬普通/免费------------------------------------------------//
static const uint8_t gMeiDuSha_3985_RollSize[COL_MAX] = { 58, 67, 53, 70, 62 };
static const uint8_t gMeiDuSha_3985_Free_RollSize[COL_MAX] = { 64, 56, 69, 51, 61 };
static const uint8_t gBoSaiDong_3986_RollSize[COL_MAX] = { 60, 68, 54, 66, 57 };
static const uint8_t gBoSaiDong_3986_Free_RollSize[COL_MAX] = { 63, 70, 65, 59, 52 };
static const uint8_t* gRTSizes[RollTabel_MAX] = {
	gMeiDuSha_3985_RollSize,
	gMeiDuSha_3985_Free_RollSize,
	gBoSaiDong_3986_RollSize,
	gBoSaiDong_3986_Free_RollSize,
	gMeiDuSha_3985_RollSize,
	gMeiDuSha_3985_Free_RollSize,
	gBoSaiDong_3986_RollSize,
};
#define GET_ROLLTABLE_SIZE(game_id, level) (gRTSizes[game_id][level])

#endif

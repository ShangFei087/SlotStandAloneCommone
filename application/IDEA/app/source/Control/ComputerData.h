#ifndef _ComputerData_H_
#define _ComputerData_H_

#include "qs.h"

typedef uint32_t GameInstanceId_t;			// 游戏实例 ID（取值范围）
#define GAME_ID_INVALID 0					// 游戏 ID 无效值
#define PAY_WAY_LINE 0						//9 10 15 30 50   payway line
#define PAY_WAY_WAY 1						//243 1024 2048	  payway way
#define GAME_INSTANCE_ID_MAX 3				// 最大支持的游戏实例数量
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
#define GE_WheelChess3x5Num 15 // 3x5 转盘格子数
#define GE_WheelChess4X5Num 20  // 4x5 转盘格子数
#define GE_MaxIDNum 50
#define GE_Line9Num   9   // 9 条线
#define GE_Line15Num  15  // 15 条线
#define GE_Line20Num  20  // 20 条线
#define GE_Line25Num  25  // 25 条线
#define GE_Line30Num  30  // 30 条线
#define GE_Line50Num  50  // 50 条线
#define GE_MaxFreeNum  20 // 最大免费局次数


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
// 美猴王 3983，header.id = 0
static const uint16_t gMeiHouWang_3983_BetArray[12][4] = {
	{0, 2, 5, 20}, // 0 J
	{0, 3, 10, 40}, // 1 Q
	{0, 5, 15, 60}, // 2 K
	{0, 7, 20, 100}, // 3 A
	{0, 10, 30, 160}, // 4 猴儿酒
	{0, 15, 40, 200}, // 5 仙丹
	{0, 20, 80, 400}, // 6 筋斗云
	{0, 30, 100, 600}, // 7 帅旗
	{0, 50, 200, 1000}, // 8 齐天大圣
	{0, 0, 0, 0}, // 9 Wild
	{0, 0, 0, 0}, // 10 Scatter
	{0, 0, 0, 0}, // 11 Bonus

};
// 中国古道 3990，header.id = 1
static const uint16_t gZhongGuoGuDao_3990_BetArray[15][4] = {
	{0, 2, 5, 20}, // 0 J
	{0, 3, 10, 40}, // 1 Q
	{0, 5, 15, 60}, // 2 K
	{0, 7, 20, 100}, // 3 A
	{0, 10, 30, 160}, // 4 牡丹
	{0, 15, 40, 200}, // 5 玉简
	{0, 20, 80, 400}, // 6 扇子
	{0, 30, 100, 600}, // 7 发钗
	{0, 50, 200, 1000}, // 8 女帝
	{0, 0, 0, 0}, // 9 Wild
	{0, 0, 0, 0}, // 10 Scatter
	{0, 0, 0, 0}, // 11 Bonus
};
// 财神发发发2 3992，header.id = 2
static const uint16_t gCaiShenFaFaFa2_3992_BetArray[11][4] = {
	{0, 2, 5, 20}, // 0 炮仗
	{0, 3, 10, 40}, // 1 红包
	{0, 5, 15, 60}, // 2 鼓
	{0, 7, 20, 100}, // 3 玉佩
	{0, 10, 30, 160}, // 4 男孩
	{0, 15, 40, 200}, // 5 女孩
	{0, 20, 80, 400}, // 6 禄星
	{0, 50, 200, 1000}, // 7 财神
	{0, 0, 0, 0}, // 8 Wild
	{0, 0, 0, 0}, // 9 Scatter
	{0, 0, 0, 0}, // 10 Bonus

};
static const uint16_t(*gBetArray[GAME_INSTANCE_ID_MAX])[4] = {
	gMeiHouWang_3983_BetArray,
	gZhongGuoGuDao_3990_BetArray,
	gCaiShenFaFaFa2_3992_BetArray,
};
#define GET_BET_VALUE(game_id, row, col) (gBetArray[game_id][row][col])
//---------------------------------------线检查表------------------------------------------------//
static const uint8_t gMeiHouWang_3983_LineCheckIDArray[GE_Line25Num * COL_MAX] = {
	1,1,1,1,1,//1
	0,0,0,0,0,//2
	2,2,2,2,2,//3
	0,1,2,1,0,//4
	2,1,0,1,2,//5
	0,0,1,2,2,//6
	2,2,1,0,0,//7
	1,0,1,2,1,//8
	1,2,1,0,1,//9
	0,1,1,1,0,//10
	2,1,1,1,1,//11
	1,0,0,1,2,//12
	1,2,2,1,0,//13
	1,1,0,1,2,//14
	1,1,2,1,0,//15
	0,0,1,2,1,//16
	0,0,1,0,1,//17
	1,0,1,2,2,//18
	1,2,1,0,0,//19
	0,0,0,1,2,//20
	2,2,2,1,1,//21
	0,1,2,2,2,//22
	2,1,0,0,0,//23
	0,1,0,1,0,//24
	2,1,2,1,2,//25
};
static const uint8_t gZhongGuoGuDao_3990_LineCheckIDArray[GE_Line50Num * COL_MAX] = {
	0,0,0,0,0,//1
	1,1,1,1,1,//2
	2,2,2,2,2,//3
	0,1,2,1,0,//4
	2,1,0,1,2,//5

	0,1,0,1,0,//6
	2,1,2,1,2,//7
	1,0,1,2,1,//8
	1,2,1,0,1,//9
	1,0,1,0,1,//10

	1,2,1,2,1,//11
	0,0,0,0,1,//12
	0,0,0,1,1,//13
	0,0,1,1,1,//14
	0,1,1,1,1,//15

	1,0,0,0,0,//16
	1,1,0,0,0,//17
	1,1,1,2,2,//18
	1,1,1,1,2,//19
	1,1,1,1,0,//20

	2,1,1,2,2,//21
	1,1,2,2,2,//22
	1,2,2,2,2,//23
	2,1,1,1,1,//24
	2,2,1,1,1,//25

	2,2,2,1,1,//26
	2,2,2,2,1,//27
	0,0,0,1,0,//28
	0,0,0,1,2,//29
	0,0,1,0,0,//30

	0,0,1,1,0,//31
	0,0,1,1,2,//32
	1,0,1,2,2,//33
	0,1,0,0,0,//34
	0,1,1,0,0,//35

	0,1,1,1,0,//36
	0,1,1,1,2,//37
	0,1,1,2,2,//38
	0,1,2,2,2,//39
	1,0,0,0,1,//40

	1,0,0,1,1,//41
	1,0,1,1,1,//42
	1,1,0,0,1,//43
	1,1,0,1,1,//44
	1,1,1,0,1,//45

	1,1,1,2,1,//46
	1,1,2,1,1,//47
	1,1,2,2,1,//48
	1,2,1,1,1,//49
	1,2,2,1,1,//50
};
static const uint8_t gCaiShenFaFaFa2_3992_LineCheckIDArray[GE_Line9Num * COL_MAX] = {
	0,0,0,0,0,//1
	1,1,1,1,1,//2
	2,2,2,2,2,//3
	0,1,2,1,0,//4
	2,1,0,1,2,//5
	0,0,1,0,0,//6
	2,2,1,2,2,//7
	1,0,0,0,1,//8
	1,2,2,2,1,//9
};
static const uint8_t* gLineCheckArray[GAME_INSTANCE_ID_MAX] = {
	gMeiHouWang_3983_LineCheckIDArray,
	gZhongGuoGuDao_3990_LineCheckIDArray,
	gCaiShenFaFaFa2_3992_LineCheckIDArray,
};
#define GET_LINE_VALUE(game, line, col) (gLineCheckArray[game][(line) * COL_MAX + (col)] * COL_MAX + col)
//---------------------------------------免费时长------------------------------------------------//
// 3983 只认 3 个 Scatter，次数在 GenFree 里写死为 10。
static const uint8_t gMeiHouWang_3983_FreeTime[6] = { 10, 0, 0, 0, 0, 0 };
// 3990 五档选项 20/15/10/7/5。运行时在 GenFree 里等概率抽取，不走这张表。
static const uint8_t gZhongGuoGuDao_3990_FreeTime[6] = { 20, 15, 10, 7, 5, 0 };
// 3992：3/4/5 个 Scatter -> 5/10/20
static const uint8_t gCaiShenFaFaFa2_3992_FreeTime[6] = { 5, 10, 20, 0, 0, 0 };
static const uint8_t* gFreeTime[GAME_INSTANCE_ID_MAX] = {
	gMeiHouWang_3983_FreeTime,
	gZhongGuoGuDao_3990_FreeTime,
	gCaiShenFaFaFa2_3992_FreeTime,
};
#define GET_FREE_TIME(game_id, level)   (gFreeTime[game_id][level])
//---------------------------------------滚轮表（占位，长度 40，RTP 未调）------------------------------------------------//
// 3983 普通。9 Wild、10 Scatter、11 Bonus。Scatter 和 Bonus 只在第 1、3、5 列
static const uint8_t gMeiHouWang_3983_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{1,9,8,7,11,0,2,3,9,0,4,3,10,11,0,2,7,4,6,5,8,9,3,7,5,5,2,3,7,8,0,9,6,4,1,8,2,10,4,1},
	{2,7,5,9,0,2,3,8,0,3,6,1,9,7,6,1,3,0,4,7,4,8,5,0,1,2,6,3,5,9,8,4,6,2,4,9,7,5,8,1},
	{10,5,7,5,4,2,1,0,4,11,9,4,1,6,4,1,10,3,1,3,6,5,8,7,0,6,2,7,3,9,2,8,9,8,0,5,11,9,3,2},
	{0,5,4,1,7,0,2,6,6,9,4,7,8,7,2,5,1,3,1,8,6,0,6,2,5,3,4,0,9,4,3,9,2,1,5,8,7,9,8,3},
	{3,2,1,8,7,4,8,9,2,3,2,1,9,10,7,4,11,0,4,5,0,0,6,11,6,5,5,9,7,3,1,7,9,5,10,6,6,8,3,4},
};
// 3983 免费。9 Wild、10 Scatter、11 Bonus。Scatter 和 Bonus 只在第 1、3、5 列，第 1 列无 Wild。
static const uint8_t gMeiHouWang_3983_Free_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{1,6,8,7,11,0,2,3,6,0,4,3,10,11,0,2,7,4,6,5,8,1,3,7,5,5,2,3,7,8,0,5,6,4,1,8,2,10,4,1},
	{2,7,5,9,0,2,3,8,0,3,6,1,9,7,6,1,3,0,4,7,4,8,5,0,1,2,6,3,5,9,8,4,6,2,4,9,7,5,8,1},
	{10,5,7,5,4,2,1,0,4,11,9,4,1,6,4,1,10,3,1,3,6,5,8,7,0,6,2,7,3,9,2,8,9,8,0,5,11,9,3,2},
	{0,5,4,1,7,0,2,6,6,9,4,7,8,7,2,5,1,3,1,8,6,0,6,2,5,3,4,0,9,4,3,9,2,1,5,8,7,9,8,3},
	{3,2,1,8,7,4,8,9,2,3,2,1,9,10,7,4,11,0,4,5,0,0,6,11,6,5,5,9,7,3,1,7,9,5,10,6,6,8,3,4},
};
// 3990 普通。9 Wild、10 Scatter、11 Bonus。Scatter 只在第 1、3、5 列。
static const uint8_t gZhongGuoGuDao_3990_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{7,10,2,0,4,11,3,6,9,1,8,10,5,7,2,11,0,4,9,3,6,10,1,8,5,11,7,2,0,4,6,10,1,3,5,8,7,2,0,4},
	{6,1,8,0,11,2,5,3,9,7,4,0,1,6,11,11,8,5,3,7,4,0,9,1,6,2,5,3,11,7,4,0,1,8,6,2,5,3,7,4},
	{2,6,0,10,4,1,8,11,5,3,9,7,2,10,0,6,4,11,1,11,9,5,3,10,7,2,0,6,4,11,1,8,5,10,3,7,2,0,6,4},
	{3,8,9,1,5,0,11,2,7,4,6,1,3,8,0,5,2,7,11,4,6,1,3,8,9,0,5,2,7,4,6,1,11,3,11,0,5,2,7,4},
	{4,7,10,1,11,3,11,0,5,9,2,6,10,4,1,8,11,3,0,9,5,2,7,6,10,4,1,8,3,0,11,5,2,7,6,4,10,1,8,3},
};
// 3990 免费。只有普通图标和 Wild。
static const uint8_t gZhongGuoGuDao_3990_Free_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{8,2,6,0,9,4,1,7,3,5,0,8,2,9,6,4,1,3,7,5,9,0,8,4,2,6,1,7,3,5,2,0,9,6,4,8,1,7,5,3},
	{6,1,9,3,7,0,4,8,2,5,1,6,9,4,0,7,3,8,5,2,9,1,6,0,4,8,7,3,2,5,1,9,6,4,0,7,8,3,5,2},
	{2,8,0,5,9,3,7,1,4,6,8,2,0,9,5,7,3,1,6,4,9,8,2,5,0,3,7,1,4,6,2,8,9,5,0,7,3,1,6,4},
	{7,0,4,9,2,6,1,8,5,3,0,7,4,2,9,6,8,1,3,5,4,0,7,9,6,2,1,8,5,3,7,0,4,9,2,6,8,1,3,5},
	{0,6,3,9,8,1,5,2,7,4,6,0,9,3,1,8,5,7,2,4,3,6,0,9,8,5,1,2,7,4,6,0,3,9,1,8,5,2,7,4},
};
// 3992 普通。8 银色 Wild、9 Scatter、10 Bonus。
static const uint8_t gCaiShenFaFaFa2_3992_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{1,9,3,4,8,6,3,2,7,0,7,5,7,1,10,5,2,5,1,6,10,0,6,2,9,2,4,8,1,0,4,7,0,5,3,8,6,3,4,0},
	{7,0,5,3,1,4,8,6,7,5,7,0,4,5,9,2,1,2,10,3,1,0,10,1,3,2,5,7,0,6,9,4,8,6,1,6,4,2,3,8},
	{5,0,5,8,2,0,2,7,9,3,6,1,6,4,7,0,10,9,6,2,10,8,3,2,4,8,7,4,0,3,4,5,1,2,1,5,6,7,1,3},
	{0,1,6,4,0,4,2,4,2,7,5,3,8,6,4,2,3,5,0,7,6,3,1,0,7,5,1,8,7,2,6,3,9,8,5,3,10,1,10,9},
	{5,6,9,8,1,6,0,5,3,5,1,4,2,5,7,4,3,10,2,8,7,8,1,0,3,2,4,7,10,0,6,4,9,4,0,7,1,2,6,3},
};
// 3992 免费。8 扩展 Wild，只出现在第 1 行。9 Scatter、10 Bonus。
static const uint8_t gCaiShenFaFaFa2_3992_Free_RollTable[COL_MAX][ROLLTABEL_COL_MAX] = {
	{9,2,10,4,7,9,7,3,10,3,8,3,2,1,7,0,8,1,0,6,1,2,1,3,0,8,6,5,7,5,4,1,2,6,5,4,5,8,2,0},
	{0,8,9,1,10,6,3,9,4,3,0,10,1,5,6,5,3,7,4,2,8,4,6,1,7,8,2,7,2,1,6,4,1,5,3,1,2,8,0,3},
	{9,1,7,10,5,9,8,2,8,2,1,5,10,4,8,6,2,6,7,5,0,4,7,4,2,8,3,2,3,5,1,4,3,6,3,2,7,4,6,3},
	{4,8,9,2,10,6,9,8,4,10,4,8,1,3,7,1,2,0,3,6,3,6,2,1,5,4,5,1,3,5,3,8,7,0,2,5,3,6,5,7},
	{9,8,6,5,10,4,1,4,9,0,4,10,1,7,4,2,3,1,3,4,5,2,3,7,8,4,1,6,2,6,0,5,8,5,8,7,6,2,7,0},
};

static const uint8_t(*RollTable[RollTabel_MAX])[ROLLTABEL_COL_MAX] = {
	gMeiHouWang_3983_RollTable,
	gMeiHouWang_3983_Free_RollTable,
	gZhongGuoGuDao_3990_RollTable,
	gZhongGuoGuDao_3990_Free_RollTable,
	gCaiShenFaFaFa2_3992_RollTable,
	gCaiShenFaFaFa2_3992_Free_RollTable,
	gMeiHouWang_3983_RollTable,
};
#define GET_ROLL_VALUE(table_idx, col, row) (RollTable[table_idx][col][row])
//---------------------------------------RT 尺寸表------------------------------------------------//
static const uint8_t gCnStyle_RollSize40[COL_MAX] = { 40, 40, 40, 40, 40 };
static const uint8_t* gRTSizes[RollTabel_MAX] = {
	gCnStyle_RollSize40,
	gCnStyle_RollSize40,
	gCnStyle_RollSize40,
	gCnStyle_RollSize40,
	gCnStyle_RollSize40,
	gCnStyle_RollSize40,
	gCnStyle_RollSize40,
};
#define GET_ROLLTABLE_SIZE(game_id, level) (gRTSizes[game_id][level])

#endif

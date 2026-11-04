#ifndef _CommonStruct_H_
#define _CommonStruct_H_

#include "ComputerData.h"
#include "GameConfig.h"
//-------------------------------------------------------------------------------------
typedef struct {
	uint8_t bIsEliminate;            // 是否发生消除
	uint8_t bHasWild;                // 是否包含 Wild
	uint8_t chessTypeVec[5];         // 消除线中可用棋子类型（5 个）
	uint8_t posVec[5];               // 消除线中各位置索引（对应 5 列）
	uint8_t nWildNum;                // Wild 数量
	uint8_t nAvailChessType;         // 可用棋子类型（Wild/Scatter/Bonus）
	uint8_t nEliminateNum;           // 消除数量
	uint8_t nEliminateLineId;        // 消除对应的线/行 ID
} CheckOnLineResult_t;

// 初始化 CheckOnLineResult_t
void CheckOnLineResult_Init(CheckOnLineResult_t* pResult);
//-------------------------------------------------------------------------------------
// Matrix_u 线判断结果结构
typedef struct {
	uint8_t resultType;
	uint8_t idVecSize;
	uint8_t dataArray[GE_WheelChessMaxNum];
} Matrix_u;

// 展会模式矩阵缓存（一次性消费）
// 设置并缓存前端矩阵；成功返回0，失败返回负值错误码。
int32_t ExhibitionMode_SetMatrix(const int32_t* pMatrixData, uint32_t dataLen, SlotGameConfig_t* pGameConfig, int32_t* pAppliedLen);
// 尝试消费一份缓存矩阵；成功返回1并复制到输出缓冲区，失败返回0。
uint8_t ExhibitionMode_TryConsumeMatrix(uint8_t* pOutMatrixData, uint32_t expectedLen);
// 主动清空缓存矩阵与待消费状态。
void ExhibitionMode_Clear(void);
// 查询是否存在待消费矩阵（1:有，0:无）。
uint8_t ExhibitionMode_HasPending(void);

// Matrix_u 生成/统计连线相关接口
uint8_t Matrix_u_getIntData(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t pos); // 读取指定格子的图标类型
void Matrix_u_setIntData(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t* pData); // 用外部数组整体写入盘面
uint8_t Matrix_u_getTypeNum(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t type); // 统计盘面上某类图标数量
void Matrix_u_reset(Matrix_u* pMatrix); // 清空盘面并重置为输局状态
void Matrix_u_copy(Matrix_u* pDest, Matrix_u* pSrc); // 复制整盘矩阵（含结果类型）
void Matrix_u_insertCol(Matrix_u* pMatrix, uint8_t type, uint8_t col); // 在指定列整列写入同一图标
void Matrix_u_insertSymbolEx(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t type, uint8_t num, uint8_t skipExisting); //随机插入 num 个指定图标,skipExisting重复或者不重复
void Matrix_u_insertSymbol(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t type, uint8_t num); // 随机不重复位置插入 num 个指定图标
void Matrix_u_insertScatter(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t num); // 随机插入 num 个 Scatter
void Matrix_u_insertBonus(Matrix_u* pMatrix, SlotGameConfig_t slotgameconfig, uint8_t num); // 随机插入 num 个 Bonus
void Matrix_u_GenerateAnyResult(Matrix_u* pMatrix, uint8_t hasWild, uint8_t hasScatter, uint8_t hasBonus); // 按开关生成任意合法盘面（可含 Wild/Scatter/Bonus）
void Matrix_u_GenerateLooseResult(Matrix_u* pMatrix, uint8_t hasWild, uint8_t hasScatter, uint8_t hasBonus, uint8_t hasBoost); // 按开关生成输局盘面（可附带特殊图标约束）

uint8_t Matrix_u_computerMatrix_243(Matrix_u* pMatri, uint16_t* idVec); // 计算 243 条线组合结果
//-------------------------------------------------------------------------------------
// ComboResultInfo_t 连线/组合结果信息
typedef struct {
	uint16_t IDVec[GE_MaxIDNum];
	uint16_t nMatrixBet;  // 当前局下注金额
	Matrix_u matrix; // 当前局矩阵数据
} ComboResultInfo_t;
// ComboResultInfo_t 初始化/重置
void ComboResultInfo_t_Init(ComboResultInfo_t* obj);
void ComboResultInfo_t_Reset(ComboResultInfo_t* obj);
//-------------------------------------------------------------------------------------
// RoundInfo_t 轮次结算信息（普通/免费/Bonus）
typedef struct {
	int8_t resType;
	int32_t nMatrixBet;      // 本局下注金额
	uint8_t nPlayBetValue;   // 当前下注/返还下注值（按协议使用）
	Matrix_u extraMxu;      // 扩展信息（附加 mxu）

	// 当前局的组合结果缓存
	ComboResultInfo_t* pCurCri;
    Matrix_u pFreeMxu[GE_MaxFreeNum];
	uint32_t FreeBetArray[GE_MaxFreeNum];
	uint16_t FreeIDVec[GE_MaxFreeNum][GE_MaxIDNum];
	uint8_t nFreeNum;
	uint32_t nFreeBet;
	//Matrix_u LooseMxus[GE_MaxFreeNum];
	uint16_t nGoldBullCount[GE_MaxFreeNum];			// 金牛图标数量
	int8_t WildPosArray[GE_MaxFreeNum][GE_WheelChessMaxNum];
	// Bonus 结果
	uint32_t nBonusBet;
	int8_t nBonusType;
	int8_t BlindSymbol;  //3993如果为1则标识普通游戏特殊奖
	uint16_t BonusData[GE_BonusDataMaxNum]; /* 奖金格编码。3990：万位类型，千百次数，个十档位 */
	uint8_t nChestEvt;                      /* 过程事件条数。3985 宝箱，3986 开格 */
	uint32_t ChestEvt[GE_ChestEvtMax];      /* 3985 见 MdPackChestEvt；3986 见 PsPushEvt */
	uint8_t nBonusIDVecSize;                // 变化后盘中奖线数量（Wild/神秘，存于 FreeIDVec[0]）

	uint8_t nJPCount;                       // 本局命中的本地彩金数量（候选）
	uint8_t JPTypeArray[GAME_Local_JP_MAX]; // 本局彩金类型（1~N）
	int32_t JPBetArray[GAME_Local_JP_MAX];  // 本局彩金金额（候选）
	int32_t nTotalJackpotBet;               // 本局本地彩金总金额（候选）
} RoundInfo_t;
// RoundInfo_t 初始化/重置/复制
void RoundInfo_t_Init(RoundInfo_t* obj);
void RoundInfo_t_Reset(RoundInfo_t* obj);
void RoundInfo_t_ResetexceptJp(RoundInfo_t* obj);
void RoundInfo_t_Copy(RoundInfo_t* dest, const RoundInfo_t* src);
int32_t Matrix_u_computerMatrixById(Matrix_u* pMatrix, uint16_t* idVec, SlotGameConfig_t* gameConfig, uint32_t gameId, RoundInfo_t* info);// 根据组合 ID 生成矩阵
//-------------------------------------------------------------------------------------
// FreeGameInfo_t 免费游戏状态
typedef struct {
	RoundInfo_t roundInfo;
	uint16_t nBetVal;
	uint8_t nCurFreeIdx;
	uint8_t nTotalFreeTime;
	int32_t nRemainFreeBet;
	uint16_t nFreeTotalWin;
	int32_t nMatrixBet;      /* 触发局线奖倍数，等免费结束再入账 */
	uint8_t triggerAcked;    /* 0：触发局尚未被 20102 确认，下一次 20101 原样重发 */
	Matrix_u triggerMxu;     /* 触发盘，未确认时原样重发 */
	uint16_t triggerIDVec[GE_MaxIDNum]; /* 触发局中奖线 */
} FreeGameInfo_t;

// FreeGameInfo_t 初始化/重置
void FreeGameInfo_t_Init(FreeGameInfo_t* obj);
void FreeGameInfo_t_Reset(FreeGameInfo_t* obj);
//-------------------------------------------------------------------------------------
// JackpotOnlineInfo_t Jackpot 在线信息
typedef struct {
	uint16_t nBetVal;
	uint8_t nJpOnlineType;
	uint32_t nJpOnlineWin;
}JackpotOnlineInfo_t;

// JackpotOnlineInfo_t 初始化/重置
void JackpotOnlineInfo_t_Init(JackpotOnlineInfo_t* obj);
void JackpotOnlineInfo_t_Reset(JackpotOnlineInfo_t* obj);
//-------------------------------------------------------------------------------------
// OutResult_t 输出结果的序列化数据
typedef struct {
	uint8_t  openType;                      // 打开类型：普通/赠送
	uint8_t  resType;                       // 结果类型
	uint16_t  IDVec[GE_MaxIDNum];            // 中奖 ID 列表
	int32_t  nMatrixBet;                    // 下注金额
	Matrix_u matrix;                        // 矩阵数据

	/* 当 resType 为 RT_FreeWin 时，下列字段生效 */
	int32_t nTotalFreeBet;                  // 免费局赢取金额（预留）
	uint8_t nTotalFreeTime;                 // 免费局次数（预留）
	int32_t FreeBetArray[GE_MaxFreeNum];
	int8_t WildPosArray[GE_WheelChessMaxNum];
	uint16_t nGoldBullCount;			// 金牛图标数量
	/* 当 resType 为 RT_BonusWin 时，下列字段生效 */
	int32_t nBonusBet;
	uint8_t BlindSymbol;                   // 盲符号/转轮等级
	uint16_t BonusData[GE_BonusDataMaxNum];   // 奖金格编码。3990 用满 40 格，其余游戏只用前 15 格
	uint8_t nChestEvt;                      /* 过程事件条数。3985 宝箱，3986 开格 */
	uint32_t ChestEvt[GE_ChestEvtMax];      /* 3985 见 MdPackChestEvt；3986 见 PsPushEvt */
	uint16_t BonusPosArray[GE_MaxFreeNum][GE_WheelChessMaxNum];
	uint8_t nBonusType;
	uint16_t BonusIDVec[GE_MaxIDNum];      // 变化后盘中奖线（Wild/神秘）
	uint8_t nBonusIDVecSize;               // BonusIDVec 有效长度
	//Jp仅在bonus将中开出
	uint8_t nJPCount;                       // 本局命中的本地彩金数量
	uint8_t JPTypeArray[GAME_Local_JP_MAX]; // 本局彩金类型（1~N）
	int32_t JPBetArray[GAME_Local_JP_MAX];  // 本局彩金金额
	int32_t nTotalJackpotBet;               // 本局本地彩金总金额
} OutResult_t;

// OutResult_t 初始化/重置
void OutResult_Init(OutResult_t* pResult);
void OutResult_reset(OutResult_t* pResult);
/** 本局本地彩金金额合计（依 nJPCount 与 JPBetArray）。 */
int32_t OutResult_GetLocalJPBetTotal(const OutResult_t* pResult);
//-------------------------------------------------------------------------------------
// DebugControlMode_t 调试控制模式结构
typedef struct {
	uint8_t mode;       // 调试模式
	uint8_t resType;    // 目标结果类型
	uint8_t bonusType;  // 目标 Bonus 类型
	uint8_t jpType;     // 目标 Jackpot 类型
} DebugControlMode_t;

void DebugControlMode_Init(DebugControlMode_t* pMode);
void  DLL_SetControlDebugMode(DebugControlMode_t* pDebugMode);
extern DebugControlMode_t gDebugControlMode;
//-------------------------------------------------------------------------------------
// DebugInfo 调试统计信息
typedef struct {
	uint32_t dwFlag;
	uint32_t dwPlayScore;				// 游戏总下注分
	uint32_t dwWinScore;					// 游戏总赢分
	uint32_t dwTotalPlayTime;			// 总游戏时长/次数
	uint32_t dwNormalOpenTime;			// 普通开局次数/时间
	uint32_t dwGiveOpenTime;				// 赠送开局次数/时间
	uint32_t dwNormalWinTime;			// 普通赢局次数/时间
	uint32_t dwBonusTime;				// Bonus 发生次数/时间
	uint32_t dwFreeGameTime;				// 免费游戏次数/时间
	uint32_t dwLooseTime;				// 输局次数/时间
	uint32_t dwJackpotTime;				// Jackpot 发生次数/时间
	uint32_t dwJackpotOnlineTime;		// Jackpot 在线发生次数/时间
	uint32_t dwBaseWinScore;				// 基础赢分
	uint32_t dwFreeWinScore;				// 免费赢分
	uint32_t dwBonusWinScore;			// Bonus 赢分
	uint32_t dwJackpotWinScore;			// Jackpot 赢分
	uint32_t dwJackpotOnlineWinScore;    // Jackpot 在线赢分
	uint32_t dwFreeGameBetError;			// 免费游戏下注错误计数
} DebugInfo;

void DebugInfo_reset(DebugInfo* pInfo);
void DebugInfo_accum(DebugInfo* pDest, DebugInfo* pSrc);
int8_t* DebugInfo_toJason(DebugInfo* pInfo);// DebugInfo 转 JSON 字符串；调用方需释放返回值
#endif // _CommonStruct_H_


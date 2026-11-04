#ifndef _GameResultRegistry_H_
#define _GameResultRegistry_H_

#include "Control/CommonStruct.h"
#include "Control/GameManager.h"
#include "Control/NatureAlg.h"
#include "Control/Test.h"
//------------------------------------------外部调用------------------------------------------//
void GenerationResult_GenerateNormal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GenerationResult_GenerateFree(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* freeMxu, GameInstanceId_t gameId);
void GenerationResult_GenerateBonus(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId);
void GenerationResult_GenerateJackpot(RoundInfo_t* info, int32_t betVal, GameInstance_t* inst, Matrix_u* bonusMxu, GameInstanceId_t gameId);
void GenerationResult_GenerateLose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId);
void GenerationResult_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec, GameInstanceId_t gameId);
void GenerationResult_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx, GameInstanceId_t gameId);
int8_t* GenerationResult_OutResToJson(OutResult_t* outRes, GameInstance_t* inst, GameInstanceId_t gameId);
void GenerationResult_OutResToSenv(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);
//--------------------------------------------公共--------------------------------------------//
void GameResult_Generic_Normal(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_Generic_Lose(GameInstance_t* inst, Matrix_u* loseMxu, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_Generic_NormalWin(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_Generic_NormalLose(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
void GameResult_Generic_ApplyMatrixToOutResByRound(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec);
void GameResult_Generic_ApplyMatrixToOutResForFree(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx);
int8_t* ArrayToString(int32_t* pArray, int32_t length, int32_t keepZero);
int8_t* ArrayU16ToString(uint16_t* pArray, int32_t length, uint16_t keepZero);
int8_t* ByteArrayToString(int8_t* pArray, int8_t length);
int8_t* OutResToJson_Common(OutResult_t* outRes, GameInstance_t* inst);
void OutResToSenv_Common(OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);

typedef void (*GenNormalFn)(RoundInfo_t* info,GameInstance_t* inst,Matrix_u* mxu,int32_t betVal,int32_t* matrixBet,uint16_t* idVec,GameInstanceId_t gameId);
typedef void (*GenNormalWinFn)(RoundInfo_t* info,GameInstance_t* inst,Matrix_u* mxu,int32_t betVal,int32_t* matrixBet,uint16_t* idVec,GameInstanceId_t gameId);
typedef void (*GenNormalLoseFn)(RoundInfo_t* info,GameInstance_t* inst,Matrix_u* mxu,int32_t betVal,int32_t* matrixBet,uint16_t* idVec,GameInstanceId_t gameId);
typedef void (*GenFreeFn)(RoundInfo_t* info,int32_t betVal,GameInstance_t* inst,Matrix_u* freeMxu,GameInstanceId_t gameId);
typedef void (*GenBonusFn)(RoundInfo_t* info,int32_t betVal,GameInstance_t* inst,Matrix_u* bonusMxu,GameInstanceId_t gameId);
typedef void (*GenJackpotFn)(RoundInfo_t* info,int32_t betVal,GameInstance_t* inst,Matrix_u* jackpotMxu,GameInstanceId_t gameId);
typedef void (*GenLoseFn)(GameInstance_t* inst,Matrix_u* loseMxu,uint16_t* idVec,GameInstanceId_t gameId);
typedef void (*ApplyOutResForFreeFn)(OutResult_t* pRes, RoundInfo_t* info, int8_t freeIdx);
typedef void (*ApplyOutResByRoundFn)(OutResult_t* pRes, int8_t resType, RoundInfo_t* info, Matrix_u* Mxu, uint16_t* idVec);
typedef int8_t* (*OutResToJsonFn)(OutResult_t* outRes, GameInstance_t* inst);
typedef void (*OutResToSenvFn) (OutResult_t* outRes, GameInstance_t* inst, int32_t* res, GameInstanceId_t gameId);
typedef void (*ApplyDebugModeFn)(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId);
typedef struct

{
	GenNormalFn genNormal;
	GenNormalWinFn genNormalWin;
	GenNormalLoseFn genNormalLose;
	GenFreeFn genFree;
	GenBonusFn genBonus;
	GenJackpotFn genJackpot;
	GenLoseFn genLose;
	ApplyOutResForFreeFn applyFree;
	ApplyOutResByRoundFn applyRound;
	OutResToJsonFn outResJson;
	OutResToSenvFn  outResSenv;
	ApplyDebugModeFn applyDebug;
} GameResultOps_t;

#ifdef _DebugControlMode
void GameResult_DebugClearJp(RoundInfo_t* info);
void GameResult_DebugApplyFeature(RoundInfo_t* info, GameInstance_t* inst, Matrix_u* mxu, int32_t betVal, int32_t* matrixBet, uint16_t* idVec, GameInstanceId_t gameId, uint8_t freeSymbol, uint8_t freeNeed, uint8_t featureSymbol, uint8_t featureNeed);
#endif

int8_t GameResultRegistry_Register(GameInstanceId_t gameId, const GameResultOps_t* ops);
const GameResultOps_t* GameResultRegistry_Get(GameInstanceId_t gameId);

// 初始化内置游戏
void GameResultRegistry_InitDefaults(void);

#endif // _GameResultRegistry_H_


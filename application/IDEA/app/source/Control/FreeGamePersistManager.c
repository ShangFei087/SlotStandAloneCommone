#include "FreeGamePersistManager.h"
#include "Test.h"

#include "idea_qs.h"
#include <string.h>

FreeGamePersistManager g_FreeGamePersistManager = {0};

void freegame_persist_reset_blob(void)
{
    memset(&g_FreeGamePersistManager, 0, sizeof(g_FreeGamePersistManager));
    g_FreeGamePersistManager.blobMagic = FREE_GAME_PERSIST_BLOB_MAGIC;
    g_FreeGamePersistManager.version = FREE_GAME_PERSIST_VERSION;
}

int8_t freegame_persist_is_active(const FreeGameInfo_t* f)
{
    if (!f) return 0;
    return (f->nTotalFreeTime > 0 && f->nCurFreeIdx < f->nTotalFreeTime) ? 1 : 0;
}

int8_t freegame_persist_has_snapshot(const FreeGameInfo_t* f)
{
    if (!f) return 0;
    /* 含最后一局已发出、等 20102 确认入账的状态 */
    return (f->nTotalFreeTime > 0 && f->nCurFreeIdx <= f->nTotalFreeTime) ? 1 : 0;
}

int8_t freegame_persist_slot_is_active(const FreeGamePersistSlot_t* s)
{
    if (!s) return 0;
    return (s->nTotalFreeTime > 0 && s->nCurFreeIdx <= s->nTotalFreeTime) ? 1 : 0;
}

void freegame_persist_slot_pack(FreeGamePersistSlot_t* s, const GameInstance_t* inst)
{
    const RoundInfo_t* ri = &inst->freeGameInfo.roundInfo;

    s->slotMagic = FREE_GAME_PERSIST_SLOT_MAGIC;
    s->gameId = inst->id;
    s->nBetVal = inst->freeGameInfo.nBetVal;
    s->nCurFreeIdx = inst->freeGameInfo.nCurFreeIdx;
    s->nTotalFreeTime = inst->freeGameInfo.nTotalFreeTime;
    s->nRemainFreeBet = inst->freeGameInfo.nRemainFreeBet;
    s->nFreeTotalWin = inst->freeGameInfo.nFreeTotalWin;
    s->nMatrixBet = inst->freeGameInfo.nMatrixBet;
    memcpy(s->pFreeMxu, ri->pFreeMxu, sizeof(s->pFreeMxu));
    memcpy(s->FreeBetArray, ri->FreeBetArray, sizeof(s->FreeBetArray));
    memcpy(s->FreeIDVec, ri->FreeIDVec, sizeof(s->FreeIDVec));
    s->nFreeBet = ri->nFreeBet;
    memcpy(s->WildPosArray, ri->WildPosArray, sizeof(s->WildPosArray));
    memcpy(s->nGoldBullCount, ri->nGoldBullCount, sizeof(s->nGoldBullCount));
    s->triggerAcked = inst->freeGameInfo.triggerAcked;
    memcpy(&s->triggerMxu, &inst->freeGameInfo.triggerMxu, sizeof(s->triggerMxu));
    memcpy(s->triggerIDVec, inst->freeGameInfo.triggerIDVec, sizeof(s->triggerIDVec));
    s->BlindSymbol = ri->BlindSymbol;
    memcpy(s->BonusData, ri->BonusData, sizeof(s->BonusData));
}

void freegame_persist_slot_unpack(GameInstance_t* inst, const FreeGamePersistSlot_t* s)
{
    RoundInfo_t_Init(&inst->freeGameInfo.roundInfo);
    RoundInfo_t* ri = &inst->freeGameInfo.roundInfo;

    inst->freeGameInfo.nBetVal = s->nBetVal;
    inst->freeGameInfo.nCurFreeIdx = s->nCurFreeIdx;
    inst->freeGameInfo.nTotalFreeTime = s->nTotalFreeTime;
    inst->freeGameInfo.nRemainFreeBet = s->nRemainFreeBet;
    inst->freeGameInfo.nFreeTotalWin = s->nFreeTotalWin;
    inst->freeGameInfo.nMatrixBet = s->nMatrixBet;
    memcpy(ri->pFreeMxu, s->pFreeMxu, sizeof(s->pFreeMxu));
    memcpy(ri->FreeBetArray, s->FreeBetArray, sizeof(s->FreeBetArray));
    memcpy(ri->FreeIDVec, s->FreeIDVec, sizeof(s->FreeIDVec));
    ri->nFreeBet = s->nFreeBet;
    ri->nFreeNum = inst->freeGameInfo.nTotalFreeTime;
    memcpy(ri->WildPosArray, s->WildPosArray, sizeof(s->WildPosArray));
    memcpy(ri->nGoldBullCount, s->nGoldBullCount, sizeof(ri->nGoldBullCount));
    inst->freeGameInfo.triggerAcked = s->triggerAcked;
    memcpy(&inst->freeGameInfo.triggerMxu, &s->triggerMxu, sizeof(inst->freeGameInfo.triggerMxu));
    memcpy(inst->freeGameInfo.triggerIDVec, s->triggerIDVec, sizeof(inst->freeGameInfo.triggerIDVec));
    ri->BlindSymbol = s->BlindSymbol;
    memcpy(ri->BonusData, s->BonusData, sizeof(ri->BonusData));
    ri->pCurCri = NULL;
}

int32_t freegame_persist_find_slot_for_game(GameInstanceId_t gameId)
{
    const FreeGamePersistSlot_t* s = &g_FreeGamePersistManager.slots[0];
    if (s->slotMagic == FREE_GAME_PERSIST_SLOT_MAGIC && s->gameId == gameId) {
        return 0;
    }
    return -1;
}

int32_t freegame_persist_find_empty_slot(void)
{
    if (g_FreeGamePersistManager.slots[0].slotMagic != FREE_GAME_PERSIST_SLOT_MAGIC) {
        return 0;
    }
    return -1;
}

void FreeGamePersist_Init(void)
{
    (void)idea_database_connect(&g_FreeGamePersistManager, sizeof(g_FreeGamePersistManager));
    if (g_FreeGamePersistManager.blobMagic != FREE_GAME_PERSIST_BLOB_MAGIC ||
        g_FreeGamePersistManager.version != FREE_GAME_PERSIST_VERSION) {
        freegame_persist_reset_blob();
        QS_LOG("\r\n [GM] FreeGame persist blob init/reinit version=%u", (unsigned)FREE_GAME_PERSIST_VERSION);
    }
    else
    {
        QS_LOG("\r\n [GM]FreeGame persist blob init: flag=%u (expect=%u), keep persisted debug data", g_FreeGamePersistManager.blobMagic, FREE_GAME_PERSIST_VERSION);
        QS_LOG("\r\n gameId : %d", g_FreeGamePersistManager.slots[0].gameId);
        QS_LOG("\r\n nBetVal : %d", g_FreeGamePersistManager.slots[0].nBetVal);
        QS_LOG("\r\n nCurFreeIdx : %d", g_FreeGamePersistManager.slots[0].nCurFreeIdx);
        QS_LOG("\r\n nRemainFreeBet : %d", g_FreeGamePersistManager.slots[0].nRemainFreeBet);
        QS_LOG("\r\n nFreeBet : %d", g_FreeGamePersistManager.slots[0].nFreeBet);
        QS_LOG("\r\n nMatrixBet : %d", g_FreeGamePersistManager.slots[0].nMatrixBet);
    }
}

void FreeGamePersist_ClearByGameId(GameInstanceId_t gameId)
{
    if (gameId == GAME_ID_INVALID) return;
    int32_t idx = freegame_persist_find_slot_for_game(gameId);
    if (idx >= 0) {
        memset(&g_FreeGamePersistManager.slots[idx], 0, sizeof(FreeGamePersistSlot_t));
    }
}

void FreeGamePersist_Save(GameInstance_t* inst)
{
    FreeGamePersistSlot_t* s = &g_FreeGamePersistManager.slots[0];

    if (!inst || inst->id == GAME_ID_INVALID) return;

    if (!freegame_persist_has_snapshot(&inst->freeGameInfo)) {
        /* 只清本游戏的快照，避免普通局把另一路未完成的免费冲掉 */
        FreeGamePersist_ClearByGameId(inst->id);
        return;
    }

    memset(s, 0, sizeof(FreeGamePersistSlot_t));
    freegame_persist_slot_pack(s, inst);
}

void FreeGamePersist_TryRestore(GameInstance_t* inst)
{
#ifdef _LocalDebug
    (void)inst;
    return;
#else
    if (!inst || inst->id == GAME_ID_INVALID) return;
    if (freegame_persist_find_slot_for_game(inst->id) < 0) return;

    FreeGamePersistSlot_t* s = &g_FreeGamePersistManager.slots[0];
    if (!freegame_persist_slot_is_active(s)) {
        memset(s, 0, sizeof(FreeGamePersistSlot_t));
        return;
    }

    freegame_persist_slot_unpack(inst, s);
#endif
}

void FreeGamePersist_SyncLastAck(GameInstance_t* inst, int32_t lastAck)
{
    FreeGameInfo_t* f;
    int32_t target;

    if (!inst) return;
    f = &inst->freeGameInfo;
    if (!freegame_persist_has_snapshot(f)) return;

    if (lastAck < -1) lastAck = -1;
    target = lastAck;
    if (target < 0) target = 0;
    if (target > (int32_t)f->nTotalFreeTime) target = (int32_t)f->nTotalFreeTime;

    /* 只回退：算法已加游标但前端没收到时，重发漏包那局 */
    while ((int32_t)f->nCurFreeIdx > target && f->nCurFreeIdx > 0) {
        f->nCurFreeIdx--;
        f->nRemainFreeBet += (int32_t)f->roundInfo.FreeBetArray[f->nCurFreeIdx];
    }

    QS_LOG("\r\n [GM] FreeGame SyncLastAck gameId=%u lastAck=%d idx=%d/%d",
        (unsigned)inst->id, lastAck, (int)f->nCurFreeIdx, (int)f->nTotalFreeTime);
    FreeGamePersist_Save(inst);
}

#include "GameConfig.h"

#include "GameManager.h"
void GameConfig_Init(SlotGameConfig_t* slotConfig)
{
    if (slotConfig == NULL) return;
    memset(slotConfig, 0, sizeof(SlotGameConfig_t));
}

void GameConfig_Copy(SlotGameConfig_t* pDest, SlotGameConfig_t* pSrc)
{
    memcpy(&pDest->header, &pSrc->header, sizeof(GameConfigHeader_t));
    memcpy(&pDest->paytable, &pSrc->paytable, sizeof(PaytableConfig_t));

}


int8_t RegisterGameWithConfig(const int8_t* gameName, GameInstanceId_t gameId, const SlotGameConfig_t* config)
{
    GameInstanceId_t registeredGameId = GAME_ID_INVALID;
    GameInstance_t* instance = NULL;

    if (gameName == NULL || config == NULL)
    {
        return 0;
    }

    registeredGameId = GameManager_RegisterGame(gameName, gameId);
    if (registeredGameId == GAME_ID_INVALID)
    {
        return 0;
    }

    instance = GameManager_GetInstance(registeredGameId);
    if (instance == NULL)
    {
        return 0;
    }

    GameConfig_Copy(&instance->gameConfig, (SlotGameConfig_t*)config);
    return 1;
}

static void FillHeader(SlotGameConfig_t* cfg, uint8_t slot, uint8_t chessType, uint8_t chessNor, uint8_t lines, uint8_t freeMax, uint8_t wild, uint8_t scatter, uint8_t bonus, uint8_t normalRoll, uint8_t freeRoll)
{
    GameConfig_Init(cfg);
    cfg->header.id = slot;
    cfg->header.ChessTypeNum = chessType;
    cfg->header.ChessNorTypeNum = chessNor;
    cfg->header.lineCount = lines;
    cfg->header.colCount = 5;
    cfg->header.rowCount = 3;
    cfg->header.wheelChessNum = 15;
    cfg->header.MaxIDNyn = lines;
    cfg->header.freeGameMax = freeMax;
    cfg->header.Wild = wild;
    cfg->header.Scatter = scatter;
    cfg->header.Bonus = bonus;
    cfg->header.normalRollTableId = normalRoll;
    cfg->header.freeRollTableId = freeRoll;
    cfg->header.localJpMaxCount = 3;
}

void GameConfigRegistry_InitDefaults()
{
    SlotGameConfig_t tempConfig;
    FillHeader(&tempConfig, 0, 12, 9, 25, 40, 9, 10, 11, 0, 1);
    if (!RegisterGameWithConfig("MeiDuShaBaoZang_3985", 3985, &tempConfig))
        return;

    FillHeader(&tempConfig, 1, 12, 9, 25, 25, 9, 10, 11, 2, 3);
    if (!RegisterGameWithConfig("BoSaiDong_3986", 3986, &tempConfig))
        return;

    FillHeader(&tempConfig, 2, 12, 9, 25, 10, 9, 10, 11, 4, 5);
    if (!RegisterGameWithConfig("LeiShenSuoEr_3984", 3984, &tempConfig))
        return;

    FillHeader(&tempConfig, 3, 15, 9, 25, 25, 9, 10, 11, 6, 7);
    if (!RegisterGameWithConfig("ZhouSi_3980", 3980, &tempConfig))
        return;
}

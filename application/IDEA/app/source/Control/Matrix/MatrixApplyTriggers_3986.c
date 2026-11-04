#include "Matrix_u_TriggersById.h"

#define PS_FREE_NEED  3
#define PS_BONUS_NEED 4

/* 3986 波塞冬：任意位置 3 个 Scatter 进免费，4 个及以上 Bonus 进深海珍宝。已有本地彩金时走彩金。 */
void MatrixApplyTriggers_3986(Matrix_u* pMatrix, SlotGameConfig_t* gameConfig, uint32_t gameId, uint32_t* pLocalWinBet, RoundInfo_t* info)
{
	uint8_t scatterCount = 0;
	uint8_t bonusCount = 0;
	uint8_t i;

	(void)gameId;
	(void)pLocalWinBet;
	if (pMatrix == NULL || gameConfig == NULL) return;

	for (i = 0; i < gameConfig->header.wheelChessNum; ++i)
	{
		if (pMatrix->dataArray[i] == gameConfig->header.Scatter)
			++scatterCount;
		if (pMatrix->dataArray[i] == gameConfig->header.Bonus)
			++bonusCount;
	}
	if (scatterCount >= PS_FREE_NEED)
		pMatrix->resultType = RT_FreeWin;
	if (bonusCount >= PS_BONUS_NEED)
	{
		if (info != NULL && info->nJPCount > 0)
			pMatrix->resultType = RT_Jackpot;
		else
			pMatrix->resultType = RT_BonusWin;
	}
}

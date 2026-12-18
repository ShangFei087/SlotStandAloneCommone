#include "Matrix_u_TriggersById.h"

#define ZS_FREE_NEED  3
#define ZS_BONUS_NEED 3

/* 3980 宙斯：任意位置 3 个及以上 Scatter 进免费，固定 6 次。3 个及以上 Bonus 进神殿宝藏。已有本地彩金时走彩金。宝藏优先于免费。 */
void MatrixApplyTriggers_3980(Matrix_u* pMatrix, SlotGameConfig_t* gameConfig, uint32_t gameId, uint32_t* pLocalWinBet, RoundInfo_t* info)
{
	uint8_t scatterCount = 0;
	uint8_t bonusCount = 0;
	uint8_t i;

	(void)gameId;
	(void)pLocalWinBet;
	if (pMatrix == NULL || gameConfig == NULL)
		return;

	for (i = 0; i < gameConfig->header.wheelChessNum; ++i)
	{
		if (pMatrix->dataArray[i] == gameConfig->header.Scatter)
			++scatterCount;
		if (pMatrix->dataArray[i] == gameConfig->header.Bonus)
			++bonusCount;
	}
	if (scatterCount >= ZS_FREE_NEED)
		pMatrix->resultType = RT_FreeWin;
	if (bonusCount >= ZS_BONUS_NEED)
	{
		if (info != NULL && info->nJPCount > 0)
			pMatrix->resultType = RT_Jackpot;
		else
			pMatrix->resultType = RT_BonusWin;
	}
}

#include "Matrix_u_TriggersById.h"

/* 3992 财神发发发2：3 个及以上 Scatter 进免费，3 个及以上 Bonus 进财神宝盆。已有本地彩金时走彩金。 */
void MatrixApplyTriggers_3992(Matrix_u* pMatrix, SlotGameConfig_t* gameConfig, uint32_t gameId, uint32_t* pLocalWinBet, RoundInfo_t* info)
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
	if (scatterCount >= 3)
		pMatrix->resultType = RT_FreeWin;
	if (bonusCount >= 3)
	{
		if (info != NULL && info->nJPCount > 0)
			pMatrix->resultType = RT_Jackpot;
		else
			pMatrix->resultType = RT_BonusWin;
	}
}

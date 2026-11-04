#include "Matrix_u_TriggersById.h"

#define GUDAO_PRIZE 11
#define GUDAO_MINI  12
#define GUDAO_MINOR 13
#define GUDAO_MAJOR 14

/* 3990 中国古道：3 个及以上 Scatter 进免费；奖金合计 4 个及以上进皇家宝库。已有本地彩金时走彩金。 */
void MatrixApplyTriggers_3990(Matrix_u* pMatrix, SlotGameConfig_t* gameConfig, uint32_t gameId, uint32_t* pLocalWinBet, RoundInfo_t* info)
{
	uint8_t scatterCount = 0;
	uint8_t bonusCount = 0;
	uint8_t i;
	uint8_t sym;

	(void)gameId;
	(void)pLocalWinBet;
	if (pMatrix == NULL || gameConfig == NULL) return;

	for (i = 0; i < gameConfig->header.wheelChessNum; ++i)
	{
		sym = pMatrix->dataArray[i];
		if (sym == gameConfig->header.Scatter)
			++scatterCount;
		if (sym == GUDAO_PRIZE || sym == GUDAO_MINI || sym == GUDAO_MINOR || sym == GUDAO_MAJOR)
			++bonusCount;
	}
	if (scatterCount >= 3)
		pMatrix->resultType = RT_FreeWin;
	if (bonusCount >= 4)
	{
		if (info != NULL && info->nJPCount > 0)
			pMatrix->resultType = RT_Jackpot;
		else
			pMatrix->resultType = RT_BonusWin;
	}
}

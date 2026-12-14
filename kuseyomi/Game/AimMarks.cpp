#include <DxLib.h>
#include <cmath>
#include "AimMarks.h"
#include "Enemy.h"
#include "LearnMap.h"	// マスの大きさ（LearnMap::kCellSize）

namespace
{
	constexpr float kAimMarkRadius = 14.0f;	// 照準マークの円の半径
	constexpr float kAimPulseSpeed = 0.3f;	// 照準の点滅の速さ（大きいほど速い）
	constexpr int kAimLineAlpha = 90;		// 敵から照準への線の濃さ
	constexpr float kArrowHeadSize = 12.0f;	// 回避学習型の矢印の、先っぽの三角の大きさ
}

void AimMarks::Draw(const EnemyManager::Enemies_t& enemies, int frame)
{
	// 照準をゆっくり点滅させて目立たせる（sin は -1〜1 なので、0〜1 に直す）
	float pulse = 0.5f + 0.5f * sinf(frame * kAimPulseSpeed);

	for (const auto& enemy : enemies)
	{
		if (!enemy->HasAim()) continue;	// 狙う場所を決めていない敵は描かない

		float aimX = enemy->GetAimX();
		float aimY = enemy->GetAimY();
		float enemyX = enemy->GetX() + enemy->GetSize() / 2.0f;
		float enemyY = enemy->GetY() + enemy->GetSize() / 2.0f;
		AimStyle style = enemy->GetAimStyle();

		// 色：狙撃型（マスを読む）は赤、回避学習型（よけ方を読む）は緑
		unsigned int color = (style == AimStyle::Cell) ? GetColor(255, 70, 70) : GetColor(80, 255, 140);

		if (style == AimStyle::Cell)
		{
			// 狙うマスを光らせる（「よくいる場所を覚えられている」が見える）
			int left = static_cast<int>(aimX) / LearnMap::kCellSize * LearnMap::kCellSize;	// マスの左上
			int top = static_cast<int>(aimY) / LearnMap::kCellSize * LearnMap::kCellSize;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 40 + static_cast<int>(50 * pulse));
			DrawBox(left, top, left + LearnMap::kCellSize, top + LearnMap::kCellSize, color, true);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			DrawBox(left, top, left + LearnMap::kCellSize, top + LearnMap::kCellSize, color, false);
		}
		else if (style == AimStyle::Lead)
		{
			// 構えたときの自機から、「よけた先」への矢印（「よける向きを読まれている」が見える）
			// 「止まる」を読まれたときは長さ0なので、矢印は出ずに自機に照準だけが出る
			DrawArrow(enemy->GetAimFromX(), enemy->GetAimFromY(), aimX, aimY, color);
		}

		// 敵から狙う場所への細い線（どの敵が狙っているか）
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kAimLineAlpha);
		DrawLineAA(enemyX, enemyY, aimX, aimY, color, 1.0f);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		// 照準マーク（円 ＋ 上下左右の短い線）
		float r = kAimMarkRadius + 4.0f * pulse;
		DrawCircleAA(aimX, aimY, r, 24, color, false, 2.0f);
		DrawLineAA(aimX - r - 6.0f, aimY, aimX - r + 6.0f, aimY, color, 2.0f);	// 左
		DrawLineAA(aimX + r - 6.0f, aimY, aimX + r + 6.0f, aimY, color, 2.0f);	// 右
		DrawLineAA(aimX, aimY - r - 6.0f, aimX, aimY - r + 6.0f, color, 2.0f);	// 上
		DrawLineAA(aimX, aimY + r - 6.0f, aimX, aimY + r + 6.0f, color, 2.0f);	// 下
	}
}

void AimMarks::DrawArrow(float x1, float y1, float x2, float y2, unsigned int color)
{
	float dx = x2 - x1;
	float dy = y2 - y1;
	float len = sqrtf(dx * dx + dy * dy);
	if (len < 1.0f) return;	// ほとんど長さがない（＝「止まる」を読まれた）ときは描かない

	// 向き（長さ1）と、それに直角な向き
	float nx = dx / len;
	float ny = dy / len;
	float px = -ny;
	float py = nx;

	DrawLineAA(x1, y1, x2, y2, color, 3.0f);	// 棒
	// 先っぽの三角（矢の先から少し戻ったところを、左右に広げる）
	float baseX = x2 - nx * kArrowHeadSize;
	float baseY = y2 - ny * kArrowHeadSize;
	DrawTriangleAA(x2, y2,
		baseX + px * kArrowHeadSize * 0.6f, baseY + py * kArrowHeadSize * 0.6f,
		baseX - px * kArrowHeadSize * 0.6f, baseY - py * kArrowHeadSize * 0.6f,
		color, true);
}

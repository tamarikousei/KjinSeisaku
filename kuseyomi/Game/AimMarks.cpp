#include <DxLib.h>
#include <cmath>
#include "AimMarks.h"
#include "Enemy.h"
#include "LearnMap.h"	// kCellSize

namespace
{
	constexpr float kAimMarkRadius = 14.0f;	// 照準の半径
	constexpr float kAimPulseSpeed = 0.3f;	// 点滅の速さ
	constexpr int kAimLineAlpha = 90;		// 敵→照準の線の濃さ
	constexpr float kArrowHeadSize = 12.0f;	// 矢印の先の大きさ
}

void AimMarks::Draw(const EnemyManager::Enemies_t& enemies, int frame)
{
	float pulse = 0.5f + 0.5f * sinf(frame * kAimPulseSpeed);	// 0〜1 で点滅

	for (const auto& enemy : enemies)
	{
		if (!enemy->HasAim()) continue;

		float aimX = enemy->GetAimX();
		float aimY = enemy->GetAimY();
		float enemyX = enemy->GetX() + enemy->GetSize() / 2.0f;
		float enemyY = enemy->GetY() + enemy->GetSize() / 2.0f;
		AimStyle style = enemy->GetAimStyle();

		// 狙撃型は赤、回避学習型は緑
		unsigned int color = (style == AimStyle::Cell) ? GetColor(255, 70, 70) : GetColor(80, 255, 140);

		if (style == AimStyle::Cell)
		{
			// 狙うマスを光らせる
			int left = static_cast<int>(aimX) / LearnMap::kCellSize * LearnMap::kCellSize;
			int top = static_cast<int>(aimY) / LearnMap::kCellSize * LearnMap::kCellSize;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 40 + static_cast<int>(50 * pulse));
			DrawBox(left, top, left + LearnMap::kCellSize, top + LearnMap::kCellSize, color, true);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			DrawBox(left, top, left + LearnMap::kCellSize, top + LearnMap::kCellSize, color, false);
		}
		else if (style == AimStyle::Lead)
		{
			// 自機 →「よけた先」の矢印
			DrawArrow(enemy->GetAimFromX(), enemy->GetAimFromY(), aimX, aimY, color);
		}

		// 敵 → 狙う場所の線
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kAimLineAlpha);
		DrawLineAA(enemyX, enemyY, aimX, aimY, color, 1.0f);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		// 照準マーク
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
	if (len < 1.0f) return;	// 長さほぼ0（「止まる」）

	// 向きと、それに直角な向き
	float nx = dx / len;
	float ny = dy / len;
	float px = -ny;
	float py = nx;

	DrawLineAA(x1, y1, x2, y2, color, 3.0f);	// 棒
	// 先っぽの三角
	float baseX = x2 - nx * kArrowHeadSize;
	float baseY = y2 - ny * kArrowHeadSize;
	DrawTriangleAA(x2, y2,
		baseX + px * kArrowHeadSize * 0.6f, baseY + py * kArrowHeadSize * 0.6f,
		baseX - px * kArrowHeadSize * 0.6f, baseY - py * kArrowHeadSize * 0.6f,
		color, true);
}

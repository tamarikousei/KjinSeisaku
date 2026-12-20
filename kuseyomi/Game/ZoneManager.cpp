#include <DxLib.h>
#include <cmath>
#include "ZoneManager.h"
#include "LearnMap.h"	// kCellSize

namespace
{
	constexpr int kWarnFrame = 50;		// 予告の長さ（約0.8秒）
	constexpr int kBlastFrame = 12;		// 爆発してから当たる長さ
	constexpr float kSize = static_cast<float>(LearnMap::kCellSize);	// 1マスまるごと

	constexpr int kBlinkInterval = 6;	// 予告の点滅の間隔
	constexpr int kWarnAlpha = 70;		// 予告の塗りの濃さ

	// ---- 爆発の見た目 ----
	constexpr int kAnimFrameSize = 48;	// 絵の1コマ（px）
	constexpr int kAnimInterval = 3;	// 1コマを何フレーム出すか（8コマ × 3 ＝ 24フレーム）
	constexpr double kAnimScale = 2.0;	// 2倍で描く（96px。マスより少しはみ出す）
	constexpr int kFlashFrame = 2;		// 最初だけマスを真っ白にする
	constexpr int kScorchFrame = 90;	// 焦げ跡が消えるまで（1.5秒）
	constexpr int kScorchAlpha = 170;	// 焦げ跡の一番濃いとき
	constexpr double kScorchScale = 2.0;	// 40px × 2 ＝ 80px（1マス）

	// 出てから消えるまで（予告 ＋ 焦げ跡）
	constexpr int kLifeFrame = kWarnFrame + kScorchFrame;
}

ZoneManager::ZoneManager() :
	scorchHandle_(LoadGraph(L"date/Effect/Explosion/scorch.png"))
{
	LoadDivGraph(L"date/Effect/Explosion/explosion.png", kAnimNum, kAnimNum, 1,
		kAnimFrameSize, kAnimFrameSize, animHandles_);
	Init();
}

ZoneManager::~ZoneManager()
{
	for (int handle : animHandles_)
	{
		DeleteGraph(handle);
	}
	DeleteGraph(scorchHandle_);
}

void ZoneManager::Init()
{
	for (Zone& zone : zones_)
	{
		zone.isExist = false;
	}
}

void ZoneManager::Add(float x, float y)
{
	// 空いている場所に入れる（いっぱいなら出さない）
	for (Zone& zone : zones_)
	{
		if (zone.isExist) continue;
		zone.x = x;
		zone.y = y;
		zone.timer = 0;
		zone.isExist = true;
		return;
	}
}

int ZoneManager::Update()
{
	int blastCount = 0;
	for (Zone& zone : zones_)
	{
		if (!zone.isExist) continue;
		zone.timer++;
		if (zone.timer == kWarnFrame) blastCount++;	// 今ちょうど爆発した
		if (zone.timer >= kLifeFrame)
		{
			zone.isExist = false;	// 焦げ跡が消えたら終わり
		}
	}
	return blastCount;
}

bool ZoneManager::IsBlasting(const Zone& zone) const
{
	return zone.isExist && zone.timer >= kWarnFrame && zone.timer < kWarnFrame + kBlastFrame;
}

bool ZoneManager::IsHit(float centerX, float centerY, float radius) const
{
	for (const Zone& zone : zones_)
	{
		if (!IsBlasting(zone)) continue;

		// 円と四角：四角の中で円の中心に一番近い点を探して、その距離で判定
		float nearX = centerX;
		if (nearX < zone.x) nearX = zone.x;
		if (nearX > zone.x + kSize) nearX = zone.x + kSize;
		float nearY = centerY;
		if (nearY < zone.y) nearY = zone.y;
		if (nearY > zone.y + kSize) nearY = zone.y + kSize;

		float dx = centerX - nearX;
		float dy = centerY - nearY;
		if (dx * dx + dy * dy < radius * radius) return true;
	}
	return false;
}

void ZoneManager::DrawUnder(int frame) const
{
	for (const Zone& zone : zones_)
	{
		if (!zone.isExist) continue;

		if (zone.timer < kWarnFrame)
		{
			DrawWarning(zone, frame);
			continue;
		}

		// 焦げ跡（だんだん薄く）
		int elapsed = zone.timer - kWarnFrame;	// 爆発してからのフレーム数
		int alpha = kScorchAlpha * (kScorchFrame - elapsed) / kScorchFrame;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawRotaGraph(static_cast<int>(zone.x + kSize / 2.0f), static_cast<int>(zone.y + kSize / 2.0f),
			kScorchScale, 0.0, scorchHandle_, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void ZoneManager::DrawOver() const
{
	for (const Zone& zone : zones_)
	{
		if (!zone.isExist || zone.timer < kWarnFrame) continue;

		int elapsed = zone.timer - kWarnFrame;

		// 最初の数フレームはマスを真っ白に（光った瞬間）
		if (elapsed < kFlashFrame)
		{
			int left = static_cast<int>(zone.x);
			int top = static_cast<int>(zone.y);
			DrawBox(left, top, left + static_cast<int>(kSize), top + static_cast<int>(kSize), GetColor(255, 250, 235), true);
		}

		// 爆発のアニメ（コマが終わったら焦げ跡だけ残る）
		int animIndex = elapsed / kAnimInterval;
		if (animIndex < kAnimNum)
		{
			DrawRotaGraph(static_cast<int>(zone.x + kSize / 2.0f), static_cast<int>(zone.y + kSize / 2.0f),
				kAnimScale, 0.0, animHandles_[animIndex], true);
		}
	}
}

void ZoneManager::DrawWarning(const Zone& zone, int frame) const
{
	int left = static_cast<int>(zone.x);
	int top = static_cast<int>(zone.y);
	int right = left + static_cast<int>(kSize);
	int bottom = top + static_cast<int>(kSize);

	// 薄い赤＋真ん中から広がる四角（広がりきったら爆発）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kWarnAlpha);
	DrawBox(left, top, right, bottom, GetColor(255, 60, 60), true);

	float rate = static_cast<float>(zone.timer) / kWarnFrame;	// 0 → 1
	int half = static_cast<int>(kSize / 2.0f * rate);
	int cx = left + static_cast<int>(kSize / 2.0f);
	int cy = top + static_cast<int>(kSize / 2.0f);
	DrawBox(cx - half, cy - half, cx + half, cy + half, GetColor(255, 60, 60), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 枠は点滅
	if ((frame / kBlinkInterval) % 2 == 0)
	{
		DrawBox(left, top, right, bottom, GetColor(255, 80, 80), false);
		DrawBox(left + 1, top + 1, right - 1, bottom - 1, GetColor(255, 80, 80), false);
	}
}

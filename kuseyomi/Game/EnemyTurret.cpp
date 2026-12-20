#include "EnemyTurret.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include "../ImageManager.h"

namespace
{
	constexpr int kSize = 48;				// 当たり判定
	constexpr int kHp = 6;					// 動かないぶん固め
	constexpr double kDrawScale = 0.6;		// 128px × 0.6 ≒ 77px
	constexpr int kDeployFrame = 60;		// 設置中（撃たない）
	constexpr int kFirstShotDelay = 30;		// 設置後、最初に撃つまで
	constexpr int kRadialNum = 8;			// 8方向
	constexpr int kShotZoneNum = 1;			// 撃つたびに爆撃するマスの数
	constexpr int kWarnFrame = 20;			// 撃つ前に光らせる時間
	constexpr int kBlinkInterval = 6;		// 設置中の点滅
	constexpr int kDeathFrame = 36;			// Enemy.cpp と同じ
	constexpr int kOpaque = 255;
}

EnemyTurret::EnemyTurret(float x, float y) :
	Enemy(x, y, kSize, kHp, GetColor(255, 170, 60), 0.0f),	// オレンジ・動かない
	handle_(-1),
	deployTimer_(kDeployFrame)
{
	handle_ = ImageManager::GetInstance().Load(L"date/Enemy/Turret/turret.png");

	shotTimer_ = kDeployFrame + kFirstShotDelay;	// 設置中は撃たない
}

EnemyTurret::~EnemyTurret()
{
}

void EnemyTurret::Update()
{
	if (isDead_) return;

	if (deployTimer_ > 0)
	{
		deployTimer_--;
	}
}

// 全方向なので使わない（念のため自機を返す）
void EnemyTurret::GetAimPos(const AimInfo& info, float& outX, float& outY) const
{
	outX = info.playerX_;
	outY = info.playerY_;
}

int EnemyTurret::GetRadialNum() const
{
	return kRadialNum;
}

int EnemyTurret::GetShotZoneNum() const
{
	return kShotZoneNum;
}

void EnemyTurret::Draw() const
{
	if (isDead_) return;

	int centerX = static_cast<int>(x_ + size_ / 2);
	int centerY = static_cast<int>(y_ + size_ / 2);

	// ---- 透明度 ----
	int alpha = kOpaque;
	if (isDying_)
	{
		// やられ中：後半だけ薄く
		alpha = (std::min)(kOpaque, static_cast<int>(kOpaque * deathTimer_ * 2 / static_cast<float>(kDeathFrame)));
	}
	else if (deployTimer_ > 0)
	{
		// 設置中：点滅
		alpha = ((deployTimer_ / kBlinkInterval) % 2 == 0) ? 90 : 170;
	}

	// ---- 撃つ直前は赤く光る ----
	bool isWarning = !isDying_ && deployTimer_ <= 0 && shotTimer_ <= kWarnFrame;
	if (isWarning)
	{
		SetDrawBright(255, 120, 120);
	}
	else
	{
		int r, g, b;
		GetColor2(color_, &r, &g, &b);
		SetDrawBright(r, g, b);
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	if (handle_ != -1)
	{
		DrawRotaGraph(centerX, centerY, kDrawScale, 0.0, handle_, true);
	}
	else
	{
		DrawBox(static_cast<int>(x_), static_cast<int>(y_),
			static_cast<int>(x_) + size_, static_cast<int>(y_) + size_, color_, true);
	}
	SetDrawBright(255, 255, 255);	// 必ず戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 撃つ直前：広がる輪
	if (isWarning)
	{
		float rate = 1.0f - static_cast<float>(shotTimer_) / kWarnFrame;	// 0 → 1
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(200 * rate));
		DrawCircleAA(static_cast<float>(centerX), static_cast<float>(centerY),
			20.0f + 40.0f * rate, 32, GetColor(255, 90, 90), false, 2.0f);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// 設置中：「HOTSPOT LOCKED」
	if (deployTimer_ > 0 && !isDying_)
	{
		const wchar_t* text = L"HOTSPOT LOCKED";
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		DrawString(centerX - textW / 2, centerY + 40, text, GetColor(255, 120, 80));
	}
}

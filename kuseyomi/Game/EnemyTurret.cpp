#include "EnemyTurret.h"
#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include "../ImageManager.h"

namespace
{
	constexpr int kSize = 48;				// 当たり判定の大きさ（動かないぶん、ほかの敵 43 より少し大きく）
	constexpr int kHp = 6;					// 体力（ほかの敵の2倍。動かないので、そのぶん固くする）
	constexpr double kDrawScale = 0.6;		// 絵（128×128）を何倍で描くか。0.6 で約77px
	constexpr int kDeployFrame = 60;		// 設置にかかるフレーム数（1秒）。この間は点滅して撃たない
	constexpr int kFirstShotDelay = 30;		// 設置が終わってから最初に撃つまで（0.5秒）
	constexpr int kRadialNum = 8;			// 1回に撃つ弾の数（8方向）
	constexpr int kWarnFrame = 20;			// 撃つ何フレーム前から光らせるか（撃つ予告）
	constexpr int kBlinkInterval = 6;		// 設置中の点滅の間隔
	constexpr int kDeathFrame = 36;			// やられのフレーム数（Enemy.cpp と同じ値。フェードアウトに使う）
	constexpr int kOpaque = 255;
}

EnemyTurret::EnemyTurret(float x, float y) :
	Enemy(x, y, kSize, kHp, GetColor(255, 170, 60), 0.0f),	// 色はオレンジ（全方向に撃つ）・速さ0（動かない）
	handle_(-1),
	deployTimer_(kDeployFrame)
{
	handle_ = ImageManager::GetInstance().Load(L"date/Enemy/Turret/turret.png");

	// 最初に撃つまでの時間：親が決めたランダムな値ではなく「設置 ＋ 少し待つ」にする
	// （設置中に撃たれると、予告の意味がないため）
	shotTimer_ = kDeployFrame + kFirstShotDelay;
}

EnemyTurret::~EnemyTurret()
{
}

void EnemyTurret::Update()
{
	if (isDead_) return;

	// 動かない。設置のタイマーを進めるだけ
	if (deployTimer_ > 0)
	{
		deployTimer_--;
	}
}

// 全方向に撃つので、狙う場所は使わない（GameScene は GetRadialNum が 0 より大きい敵には FireAngle で撃つ）
// 念のため、自機の真ん中を返しておく
void EnemyTurret::GetAimPos(const AimInfo& info, float& outX, float& outY) const
{
	outX = info.playerX_;
	outY = info.playerY_;
}

int EnemyTurret::GetRadialNum() const
{
	return kRadialNum;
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
		// やられ中は、だんだん消える（ほかの敵と同じく後半だけ薄くする）
		alpha = (std::min)(kOpaque, static_cast<int>(kOpaque * deathTimer_ * 2 / static_cast<float>(kDeathFrame)));
	}
	else if (deployTimer_ > 0)
	{
		// 設置中は点滅（半透明 ⇔ 少し濃い）して「まだ設置中」を見せる
		alpha = ((deployTimer_ / kBlinkInterval) % 2 == 0) ? 90 : 170;
	}

	// ---- 撃つ前の光り（予告）：撃つ直前だけ、赤く明るくする ----
	// ふだんは敵の色（オレンジ）を掛ける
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
	SetDrawBright(255, 255, 255);	// 必ず元に戻す！
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 撃つ直前は、まわりに広がる輪も出す（全方向に来る、とわかるように）
	if (isWarning)
	{
		float rate = 1.0f - static_cast<float>(shotTimer_) / kWarnFrame;	// 0 → 1 に増える
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(200 * rate));
		DrawCircleAA(static_cast<float>(centerX), static_cast<float>(centerY),
			20.0f + 40.0f * rate, 32, GetColor(255, 90, 90), false, 2.0f);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// 設置中は、足元に「HOTSPOT LOCKED」（よくいる場所を押さえられた、の表示）
	if (deployTimer_ > 0 && !isDying_)
	{
		const wchar_t* text = L"HOTSPOT LOCKED";
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		DrawString(centerX - textW / 2, centerY + 40, text, GetColor(255, 120, 80));
	}
}

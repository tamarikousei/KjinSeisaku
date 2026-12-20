#include <DxLib.h>
#include <cmath>
#include "Shot.h"
#include "../Game.h"

namespace
{
	constexpr int kSize = 16;	// 当たり判定
	constexpr double kDrawScale = 2.0;	// 描く倍率

	// 絵がないときの丸
	constexpr float kGlowRadius = 12.0f;	// 光の半径
	constexpr int kGlowAlpha = 90;			// 光の濃さ
	constexpr float kCoreRadius = 4.0f;		// 白い芯
	constexpr int kCircleDiv = 16;			// 丸の角数
}

Shot::Shot():
	x_(0.0f),
	y_(0.0f),
	speed_(8.0f),
	vx_(0.0f),
	vy_(0.0f),
	color_(0),
	isExist_(false),
	isRead_(false)
{
}

Shot::~Shot()
{
}

void Shot::Init()
{
	isExist_ = false;
}

void Shot::End()
{

}

void Shot::Fire(float x, float y)
{
	x_ = x;
	y_ = y;
	vx_ = 0.0f;
	vy_ = -speed_;	// 真上
	color_ = GetColor(255, 255, 0);
	isExist_ = true;
}

void Shot::FireAngle(float x, float y, float angle, float speed, unsigned int color)
{
	x_ = x;
	y_ = y;

	// 1フレームに進む量
	vx_ = cosf(angle) * speed;
	vy_ = sinf(angle) * speed;

	color_ = color;
	isExist_ = true;
	isRead_ = false;	// 読んだ弾なら撃ったあとに SetRead する
}

void Shot::FireTo(float x, float y, float targetX, float targetY, float speed, unsigned int color)
{
	float angle = atan2f(targetY - y, targetX - x);	// 目標への角度
	FireAngle(x, y, angle, speed, color);
}

void Shot::Erase()
{
	isExist_ = false;
}

void Shot::Update()
{
	if (!isExist_) return;

	x_ += vx_;
	y_ += vy_;

	// 画面外で消える
	if (x_ < -kSize || x_ > Game::kScreenWidth ||
		y_ < -kSize || y_ > Game::kScreenHeight)
	{
		isExist_ = false;
	}

}

void Shot::Draw(int handle, double angleOffset)
{
	if (!isExist_) return;

	if (handle == -1)
	{
		// 絵がないとき：光 ＋ 色の丸 ＋ 白い芯
		float centerX = x_ + kSize / 2.0f;
		float centerY = y_ + kSize / 2.0f;

		SetDrawBlendMode(DX_BLENDMODE_ADD, kGlowAlpha);
		DrawCircleAA(centerX, centerY, kGlowRadius, kCircleDiv, color_, true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 必ず戻す

		DrawCircleAA(centerX, centerY, kSize / 2.0f, kCircleDiv, color_, true);
		DrawCircleAA(centerX, centerY, kCoreRadius, kCircleDiv, GetColor(255, 255, 255), true);
		return;
	}

	double angle = atan2(vy_, vx_) + angleOffset;	// 進む向きに回す

	// 弾の色を掛ける
	int r, g, b;
	GetColor2(color_, &r, &g, &b);
	SetDrawBright(r, g, b);

	DrawRotaGraph(static_cast<int>(x_ + kSize / 2), static_cast<int>(y_ + kSize / 2),
		kDrawScale, angle, handle, true);

	SetDrawBright(255, 255, 255);	// 戻す
}

void Shot::DrawOrb(int bodyHandle, int shineHandle)
{
	if (!isExist_) return;

	int centerX = static_cast<int>(x_ + kSize / 2);
	int centerY = static_cast<int>(y_ + kSize / 2);

	// 体：色を掛ける
	int r, g, b;
	GetColor2(color_, &r, &g, &b);
	SetDrawBright(r, g, b);
	DrawRotaGraph(centerX, centerY, kDrawScale, 0.0, bodyHandle, true);
	SetDrawBright(255, 255, 255);	// 必ず戻す

	// 光：そのまま重ねる
	DrawRotaGraph(centerX, centerY, kDrawScale, 0.0, shineHandle, true);
}

int Shot::GetSize() const
{
	return kSize;
}


#include <DxLib.h>
#include <cmath>
#include "Shot.h"
#include "../Game.h"

namespace
{
	constexpr int kSize = 16;	// 弾のサイズ（当たり判定。キャラを2倍にしたので 8 → 16）
	constexpr double kDrawScale = 2.0;	// 弾の絵を何倍で描くか（自機の弾 8×8 → 16×16、敵の弾 10×4 → 20×8）
}

Shot::Shot():
	x_(0.0f),
	y_(0.0f),
	speed_(8.0f),
	vx_(0.0f),
	vy_(0.0f),
	color_(0),
	isExist_(false)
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
	vx_ = 0.0f;		// 横には動かない
	vy_ = -speed_;	// 上に動く
	color_ = GetColor(255, 255, 0);	// 黄色
	isExist_ = true;//撃った時に画面出る
}

void Shot::FireAngle(float x, float y, float angle, float speed, unsigned int color)
{
	x_ = x;
	y_ = y;

	// cos が X 方向、sin が Y 方向の進み具合（どちらも -1 ～ 1）
	// それに速さをかけると、1フレームに進む量になる
	vx_ = cosf(angle) * speed;
	vy_ = sinf(angle) * speed;

	color_ = color;
	isExist_ = true;
}

void Shot::FireTo(float x, float y, float targetX, float targetY, float speed, unsigned int color)
{
	// 目標の方向の角度を求めて、その角度で撃つ
	float angle = atan2f(targetY - y, targetX - x);
	FireAngle(x, y, angle, speed, color);
}

void Shot::Erase()
{
	isExist_ = false;
}

void Shot::Update()
{
	if (!isExist_) return;

	// 決めた方向に進む
	x_ += vx_;
	y_ += vy_;

	// 画面外に出たら消える（上下左右どこから出ても消す）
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
		// 絵がないとき（読み込み失敗など）は、今までどおり四角を描く
		DrawBox(static_cast<int>(x_), static_cast<int>(y_), static_cast<int>(x_) + kSize, static_cast<int>(y_) + kSize, color_, true);
		return;
	}

	// 飛んでいる向き（vx_, vy_）の角度に、絵の向きのずれを足して回す
	double angle = atan2(vy_, vx_) + angleOffset;

	// color_ を R・G・B に分けて、絵に色を掛ける（白い絵なら、その色になる）
	// 例：color_ が黄色(255,255,0) なら、白い弾が黄色になる
	int r, g, b;
	GetColor2(color_, &r, &g, &b);
	SetDrawBright(r, g, b);

	// x_, y_ は左上なので、真ん中（＋半分）に絵の真ん中を合わせて描く
	DrawRotaGraph(static_cast<int>(x_ + kSize / 2), static_cast<int>(y_ + kSize / 2),
		kDrawScale, angle, handle, true);

	SetDrawBright(255, 255, 255);	// 元に戻す（戻さないと、このあと描くもの全部に色が付く）
}

int Shot::GetSize() const
{
	return kSize;
}


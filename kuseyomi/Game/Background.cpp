#include "Background.h"
#include <DxLib.h>
#include <cmath>
#include "../Game.h"
#include "../ImageManager.h"

namespace
{
	constexpr int kStarsSize = 256;	// 星空画像の大きさ

	// 星は2枚重ね（奥は遅く暗く、手前は速く明るく）
	constexpr float kBackStarSpeed = 0.1f;	// 奥の速さ
	constexpr float kFrontStarSpeed = 0.25f;	// 手前の速さ
	constexpr int kBackStarAlpha = 50;	// 奥の濃さ
	constexpr int kFrontStarAlpha = 110;	// 手前の濃さ
	constexpr int kBackStarOffset = kStarsSize / 2;	// 奥を半分ずらす

	constexpr int kPlanetAlpha = 70;	// 惑星の濃さ
	// 惑星の位置（画像の真ん中）
	constexpr int kPlanetBigX = 1170;	// 右下
	constexpr int kPlanetBigY = 640;
	constexpr double kPlanetBigScale = 1.6;
	constexpr int kPlanetSmallX = 330;	// 左下
	constexpr int kPlanetSmallY = 560;
	constexpr double kPlanetSmallScale = 0.9;
}

Background::Background() :
	starsHandle_(-1),
	planetBigHandle_(-1),
	planetSmallHandle_(-1),
	scroll_(0.0f)
{
}

void Background::Init()
{
	// 失敗したら -1（描かれないだけ）
	starsHandle_ = ImageManager::GetInstance().Load(L"date/Background/Stars.png");
	planetBigHandle_ = ImageManager::GetInstance().Load(L"date/Background/Planet_3.png");
	planetSmallHandle_ = ImageManager::GetInstance().Load(L"date/Background/Planet_1.png");
	scroll_ = 0.0f;
}

void Background::Update()
{
	scroll_ += 1.0f;
}

void Background::Draw() const
{
	// 紺色で塗る
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, GetColor(20, 24, 40), true);

	// 星と惑星は一旦止めている（戻すときは /* */ を消す）
	/*
	// 星（奥 → 手前）
	DrawStars(scroll_ * kBackStarSpeed, kBackStarOffset, kBackStarAlpha);
	DrawStars(scroll_ * kFrontStarSpeed, 0, kFrontStarAlpha);

	// 惑星（半透明）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPlanetAlpha);
	if (planetSmallHandle_ != -1)
	{
		DrawRotaGraph(kPlanetSmallX, kPlanetSmallY, kPlanetSmallScale, 0.0, planetSmallHandle_, true);
	}
	if (planetBigHandle_ != -1)
	{
		DrawRotaGraph(kPlanetBigX, kPlanetBigY, kPlanetBigScale, 0.0, planetBigHandle_, true);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 必ず戻す
	*/
}

void Background::DrawStars(float scroll, int offset, int alpha) const
{
	if (starsHandle_ == -1) return;

	int shift = static_cast<int>(fmodf(scroll, static_cast<float>(kStarsSize)));	// 0〜256 に収める

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	// 画面を埋めるまで敷き詰める
	for (int y = -offset; y < Game::kScreenHeight; y += kStarsSize)
	{
		for (int x = -shift - offset; x < Game::kScreenWidth; x += kStarsSize)
		{
			DrawGraph(x, y, starsHandle_, true);
		}
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 必ず戻す
}

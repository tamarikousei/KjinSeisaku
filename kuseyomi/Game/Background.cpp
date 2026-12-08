#include "Background.h"
#include <DxLib.h>
#include <cmath>
#include "../Game.h"
#include "../ImageManager.h"

namespace
{
	constexpr int kStarsSize = 256;	// 星空の画像の大きさ（縦横どちらも 256）

	// 星は2枚重ねる。奥の星はゆっくり・暗く、手前の星は少し速く・明るく流す（奥行きが出る）
	constexpr float kBackStarSpeed = 0.1f;	// 奥の星が1フレームに流れる距離（px）
	constexpr float kFrontStarSpeed = 0.25f;	// 手前の星が1フレームに流れる距離（px）
	// 濃さは、最初の 90 / 200 だと弾や敵が見えにくかったので下げた
	constexpr int kBackStarAlpha = 50;	// 奥の星の濃さ（0〜255）
	constexpr int kFrontStarAlpha = 110;	// 手前の星の濃さ
	constexpr int kBackStarOffset = kStarsSize / 2;	// 奥の星を半分ずらす（同じ並びが重ならないように）

	// 惑星は目立ちすぎないように半透明で描く（弾や敵が見えにくくならないように）
	constexpr int kPlanetAlpha = 70;	// 最初の 130 は濃すぎたので下げた
	// 位置は「画像の真ん中」の座標。惑星は画像の真ん中からずれて描かれているので、見ながら決めた値
	constexpr int kPlanetBigX = 1170;	// 右下（少し画面からはみ出させる）
	constexpr int kPlanetBigY = 640;
	constexpr double kPlanetBigScale = 1.6;
	constexpr int kPlanetSmallX = 330;	// 左下寄り（左上は HP バーがあるので避ける）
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
	// 読み込みは ImageManager にまかせる（失敗したら -1 が返ってきて、その絵は描かれないだけ）
	starsHandle_ = ImageManager::GetInstance().Load(L"date/Background/Stars.png");
	planetBigHandle_ = ImageManager::GetInstance().Load(L"date/Background/Planet_3.png");
	planetSmallHandle_ = ImageManager::GetInstance().Load(L"date/Background/Planet_1.png");
	scroll_ = 0.0f;
}

void Background::Update()
{
	scroll_ += 1.0f;	// 1フレームに1ずつ増やす（実際に流れる距離は、これに星ごとの速さをかけて決める）
}

void Background::Draw() const
{
	// 一番下：暗い紺色で塗る（真っ黒だと、紺色の敵が背景に溶けて見えにくいため）
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, GetColor(20, 24, 40), true);

	// いったん止めている：星と惑星（戻すときは /* と */ の2行を消す）
	/*
	// 星（奥 → 手前の順に描く）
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
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 必ず元に戻す！
	*/
}

void Background::DrawStars(float scroll, int offset, int alpha) const
{
	if (starsHandle_ == -1) return;

	// 流れた距離を 0〜256 に収める（256 流れたら、ちょうど1枚ぶんずれて元と同じ見た目になる）
	int shift = static_cast<int>(fmodf(scroll, static_cast<float>(kStarsSize)));

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	// 左に流すので、左端は「-shift」から始める。画面の右端・下端を超えるまで敷き詰める
	for (int y = -offset; y < Game::kScreenHeight; y += kStarsSize)
	{
		for (int x = -shift - offset; x < Game::kScreenWidth; x += kStarsSize)
		{
			DrawGraph(x, y, starsHandle_, true);
		}
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 必ず元に戻す！
}

#include <DxLib.h>
#include <memory>

#include "../Input.h"

#include "SceneController.h"
#include "TitleScene.h"
#include "GameScene.h"
#include "../Game.h"
#include "../ImageManager.h"
#include "../Random.h"

namespace
{
	constexpr int kFadeInterval = 30;	// フェードの長さ
	constexpr int kBlinkInterval = 30;	// スタート文字の点滅
	constexpr bool kShowLogo = false;	// 【一旦オフ】ロゴ
	constexpr int kLogoY = 90;
	constexpr int kStartTextY = 500;

	// ---- スキャンライン（光の線がロゴをなぞる） ----
	constexpr int kScanInterval = 180;		// 3秒に1回
	constexpr int kScanSweepFrame = 70;		// 通り過ぎる時間
	constexpr int kScanMargin = 12;			// ロゴの上下にはみ出す量
	constexpr int kScanLineH = 2;			// 線の太さ
	constexpr int kScanLineOver = 24;		// 線を左右にはみ出す量
	constexpr int kScanTrailH = 28;			// 線の後ろの光の高さ
	constexpr int kScanTrailStep = 4;		// 光の帯の高さ
	constexpr int kScanLineAlpha = 220;
	constexpr int kScanTrailAlpha = 60;
	constexpr int kScanGlowAlpha = 120;		// ロゴを明るくする量

	// ---- スタート演出（光る＋グリッチ） ----
	constexpr int kStartFrame = 30;			// 演出の長さ
	constexpr int kGlitchMax = 18;			// 最大のずれ（px）
	constexpr int kGlitchReroll = 3;		// ずれを選び直す間隔
	constexpr int kStartBlinkInterval = 3;	// 演出中の速い点滅

	unsigned int ScanColor() { return GetColor(203, 219, 252); }	// ロゴと同じ色
}

// ================ Update（状態ごと） ================

void TitleScene::FadeInUpdate(Input&)
{
	if (--frame_ <= 0)
	{
		update_ = &TitleScene::NormalUpdate;
		draw_ = &TitleScene::NormalDraw;
		frame_ = 0;
	}
}

void TitleScene::NormalUpdate(Input& input)
{
	frame_++;

	// 決定でスタート演出へ
	if (input.IsTriggered("ok"))
	{
		update_ = &TitleScene::StartUpdate;
		draw_ = &TitleScene::StartDraw;
		frame_ = 0;
	}
}

void TitleScene::StartUpdate(Input&)
{
	frame_++;

	// ずれを選び直す（だんだん小さく）
	if ((frame_ - 1) % kGlitchReroll == 0)
	{
		int amp = kGlitchMax * (kStartFrame - frame_) / kStartFrame;
		for (int i = 0; i < kGlitchBandNum; ++i)
		{
			glitchOffset_[i] = Random::Int(-amp, amp);
		}
	}

	if (frame_ >= kStartFrame)
	{
		update_ = &TitleScene::FadeOutUpdate;
		draw_ = &TitleScene::FadeDraw;
		frame_ = 0;
	}
}

void TitleScene::FadeOutUpdate(Input&)
{
	if (++frame_ >= kFadeInterval)
	{
		controller_.ChangeScene(std::make_shared<GameScene>(controller_));
		return;	// このシーンはもう消えている
	}
}

// ================ Draw（状態ごと） ================

void TitleScene::FadeDraw()
{
	NormalDraw();

	float rate = static_cast<float>(frame_) / static_cast<float>(kFadeInterval);
	DrawFadeCover(rate);
}

void TitleScene::NormalDraw()
{
	int logoW = 0;
	int logoH = 0;
	GetGraphSize(logoHandle_, &logoW, &logoH);
	DrawLogo((Game::kScreenWidth - logoW) / 2, kLogoY, logoW, logoH);

	// 通常のときだけ点滅（0 で点滅なし）
	DrawStartText(update_ == &TitleScene::NormalUpdate ? kBlinkInterval : 0);
//	DrawString(470, 460, L"WASD:移動  マウス:狙う  左クリック:撃つ", GetColor(200, 200, 200));
}

void TitleScene::StartDraw()
{
	int logoW = 0;
	int logoH = 0;
	GetGraphSize(logoHandle_, &logoW, &logoH);
	int x = (Game::kScreenWidth - logoW) / 2;
	int y = kLogoY;

	// ロゴを横の帯に切って、帯ごとにずらして描く
	int bandH = logoH / kGlitchBandNum;
	auto drawBands = [&]()
	{
		if (!kShowLogo) return;

		for (int i = 0; i < kGlitchBandNum; ++i)
		{
			int srcY = i * bandH;
			int h = (i == kGlitchBandNum - 1) ? logoH - srcY : bandH;	// 最後の帯にあまりを入れる
			DrawRectGraph(x + glitchOffset_[i], y + srcY, 0, srcY, logoW, h, logoHandle_, true);
		}
	};

	drawBands();

	// 加算で重ねて光らせる（だんだん暗く）
	int flash = 255 * (kStartFrame - frame_) / kStartFrame;
	SetDrawBlendMode(DX_BLENDMODE_ADD, flash);
	drawBands();
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	DrawStartText(kStartBlinkInterval);
}

// ================ 描画の部品 ================

void TitleScene::DrawLogo(int x, int y, int w, int h)
{
	if (!kShowLogo) return;

	DrawGraph(x, y, logoHandle_, true);

	// ---- スキャンライン ----
	int t = animFrame_ % kScanInterval;
	if (t >= kScanSweepFrame) return;	// 休み

	int top = y - kScanMargin;
	int range = h + kScanMargin * 2;
	int lineY = top + range * t / kScanSweepFrame;

	// (1) 線が通ったところのロゴを明るく
	SetDrawArea(x, lineY - kScanTrailH, x + w, lineY + kScanLineH);
	SetDrawBlendMode(DX_BLENDMODE_ADD, kScanGlowAlpha);
	DrawGraph(x, y, logoHandle_, true);
	SetDrawArea(0, 0, Game::kScreenWidth, Game::kScreenHeight);	// 戻す

	// (2) 線の後ろの光（離れるほど薄く）
	int stepNum = kScanTrailH / kScanTrailStep;
	for (int i = 0; i < stepNum; ++i)
	{
		int alpha = kScanTrailAlpha * (stepNum - i) / stepNum;
		SetDrawBlendMode(DX_BLENDMODE_ADD, alpha);
		DrawBox(x, lineY - (i + 1) * kScanTrailStep, x + w, lineY - i * kScanTrailStep, ScanColor(), true);
	}

	// (3) 線
	SetDrawBlendMode(DX_BLENDMODE_ADD, kScanLineAlpha);
	DrawBox(x - kScanLineOver, lineY, x + w + kScanLineOver, lineY + kScanLineH, ScanColor(), true);

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 戻す
}

void TitleScene::DrawStartText(int blinkInterval)
{
	if (blinkInterval > 0 && (frame_ / blinkInterval) % 2 != 0) return;	// 点滅

	const wchar_t* text = L"クリックでスタート";
	int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
	DrawString((Game::kScreenWidth - textW) / 2, kStartTextY, text, GetColor(203, 219, 252));
}

// ================ 外から呼ばれる関数 ================

TitleScene::TitleScene(SceneController& ctrl) :
	Scene(ctrl),
	frame_(kFadeInterval),
	animFrame_(0),
	logoHandle_(-1),
	update_(&TitleScene::FadeInUpdate),	// 最初はフェードイン
	draw_(&TitleScene::FadeDraw)
{
	for (int i = 0; i < kGlitchBandNum; ++i)
	{
		glitchOffset_[i] = 0;
	}

	logoHandle_ = ImageManager::GetInstance().Load(L"date/UI/title_logo.png");
}

TitleScene::~TitleScene()
{
}

void TitleScene::Update(Input& input)
{
	animFrame_++;	// スキャンライン用（ずっと増える）

	(this->*update_)(input);
}

void TitleScene::Draw()
{
	(this->*draw_)();
}

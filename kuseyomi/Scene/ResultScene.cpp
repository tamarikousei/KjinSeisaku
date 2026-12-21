#include <DxLib.h>
#include <memory>
#include <algorithm>

#include "../Input.h"
#include "../Game.h"
#include "../Random.h"
#include "../Game/WaveManager.h"	// 区画の名前

#include "SceneController.h"
#include "ResultScene.h"
#include "TitleScene.h"
#include "GameScene.h"
#include "ButtonGuide.h"

namespace
{
	constexpr bool kUseEffect = false;		// 演出（false：最初から全部出す。ベータで true に）
	constexpr bool kShowDetail = false;		// 成績・ランク（false：見出しだけ真ん中に出す。ベータで true に）

	// ---- 演出の時間割（出てからのフレーム数） ----
	constexpr int kDarkFrame = 20;			// 後ろのゲームを暗くする
	constexpr float kDarkRate = 0.8f;		// 一番暗いとき
	constexpr int kBandAlpha = 170;			// 成績の列の後ろの暗い帯
	constexpr int kBandPad = 50;			// 帯を列より広げる量
	constexpr int kTitleStart = 10;			// 見出しが出始める
	constexpr int kGlitchFrame = 24;		// 見出しのグリッチの長さ
	constexpr int kGlitchReroll = 3;		// ずれを選び直す間隔
	constexpr int kGlitchMax = 24;			// 最大のずれ（px）
	constexpr int kRowStart = 45;			// 成績の1行目が出始める
	constexpr int kRowInterval = 12;		// 行と行の出る間隔
	constexpr int kRowSlideFrame = 12;		// 1行が横から入ってくる時間
	constexpr int kRowSlideDist = 60;		// 入ってくる距離（px）
	constexpr int kCountUpFrame = 30;		// 数字が増えていく時間
	constexpr int kRankStart = 120;			// ランクのスタンプ
	constexpr int kRankDropFrame = 8;		// 大きいところから落ちてくる時間
	constexpr double kRankStartScale = 3.0;
	constexpr int kShakeFrame = 12;			// スタンプのあとの揺れ
	constexpr int kShakePower = 8;
	constexpr int kFlashFrame = 6;			// スタンプの瞬間の白
	constexpr int kGuideStart = 140;		// ボタン案内が出る
	constexpr int kGuideFadeFrame = 15;
	constexpr int kAllShownFrame = 160;		// ここで全部出そろう（決定で飛ばせる）
	constexpr int kInputLockFrame = 30;		// 最初はボタンを受けつけない（撃っていた指で飛ばさないように）
	constexpr int kFadeOutFrame = 30;

	// ---- レイアウト（左に成績、右にランク） ----
	constexpr int kLeftX = 140;				// 左の列の左端
	constexpr int kTitleY = 100;
	constexpr int kTitleSize = 64;
	constexpr int kSubY = kTitleY + kTitleSize + 8;
	constexpr int kRowY = 260;				// 1行目
	constexpr int kRowH = 70;
	constexpr int kValueRightX = 680;		// 数字の右端
	constexpr int kValueSize = 36;
	constexpr int kRankCenterX = 950;
	constexpr int kRankCenterY = 380;
	constexpr int kRankSize = 160;
	constexpr int kSmallSize = 18;
	constexpr int kGuideRightX = Game::kScreenWidth - 60;
	constexpr int kGuideY = Game::kScreenHeight - 60;

	// ---- ランクの点数（到達した区画 × 15 ＋ クリア 25 ＋ 読まれなかったぶん最大 30） ----
	constexpr int kAreaPoint = 15;
	constexpr int kClearPoint = 25;
	constexpr int kReadBonusMax = 30;		// 読まれた率 0% なら 30 点、30% 以上なら 0 点
	constexpr int kRankS = 110;
	constexpr int kRankA = 85;
	constexpr int kRankB = 55;

	unsigned int Light() { return GetColor(203, 219, 252); }
	unsigned int Mid() { return GetColor(57, 76, 98); }
	unsigned int Gray() { return GetColor(120, 140, 170); }
	unsigned int Clear() { return GetColor(100, 230, 190); }
	unsigned int Lost() { return GetColor(235, 70, 70); }

	unsigned int RankColor(char rank)
	{
		switch (rank)
		{
		case 'S': return GetColor(255, 214, 90);	// 金
		case 'A': return GetColor(100, 230, 190);	// 青緑
		case 'B': return GetColor(203, 219, 252);	// 水色
		default:  return GetColor(150, 150, 170);	// 灰
		}
	}

	// 0 → 1 の進み具合（start から length フレームかけて）
	float Progress(int frame, int start, int length)
	{
		if (frame <= start) return 0.0f;
		if (frame >= start + length) return 1.0f;
		return static_cast<float>(frame - start) / length;
	}

	// だんだんゆっくり止まる動き（1 - (1-t)^3）
	float EaseOut(float t)
	{
		float u = 1.0f - t;
		return 1.0f - u * u * u;
	}
}

char ResultScene::CalcRank() const
{
	int point = result_.area * kAreaPoint;
	if (result_.isClear) point += kClearPoint;
	if (result_.readShot > 0)
	{
		point += (std::max)(0, kReadBonusMax - GetReadRate(result_.readShot, result_.readHit));
	}

	if (point >= kRankS) return 'S';
	if (point >= kRankA) return 'A';
	if (point >= kRankB) return 'B';
	return 'C';
}

void ResultScene::Update(Input& input)
{
	isPad_ = input.IsUsingPad();

	// ---- 出ていくところ ----
	if (fadeFrame_ >= 0)
	{
		if (++fadeFrame_ < kFadeOutFrame) return;

		// 下のゲームごと捨てて、新しいシーン1つにする
		if (isToTitle_)
		{
			controller_.ResetScene(std::make_shared<TitleScene>(controller_));
		}
		else if (result_.isClear)
		{
			controller_.ResetScene(std::make_shared<GameScene>(controller_));	// クリア：最初から
		}
		else
		{
			controller_.ResetScene(std::make_shared<GameScene>(controller_, result_.retry));	// やられ：区画の最初から
		}
		return;	// このシーンはもう消えている
	}

	frame_++;

	// 見出しのグリッチ：ずれを選び直す（だんだん小さく）
	int glitchElapsed = frame_ - kTitleStart;
	if (glitchElapsed >= 0 && glitchElapsed < kGlitchFrame && glitchElapsed % kGlitchReroll == 0)
	{
		int amp = kGlitchMax * (kGlitchFrame - glitchElapsed) / kGlitchFrame;
		glitchX_ = Random::Int(-amp, amp);
	}
	else if (glitchElapsed >= kGlitchFrame)
	{
		glitchX_ = 0;
	}

	if (frame_ < kInputLockFrame) return;

	// 演出の途中で決定：最後まで飛ばす（家庭用ゲームでよくある形）
	if (frame_ < kAllShownFrame)
	{
		if (input.IsTriggered("ok") || input.IsTriggered("back"))
		{
			frame_ = kAllShownFrame;
		}
		return;
	}

	if (input.IsTriggered("ok"))
	{
		isToTitle_ = false;
		fadeFrame_ = 0;
	}
	else if (input.IsTriggered("back"))
	{
		isToTitle_ = true;
		fadeFrame_ = 0;
	}
}

void ResultScene::Draw()
{
	// 後ろの止まったゲーム画面を暗く
	float dark = Progress(frame_, 0, kDarkFrame);
	DrawFadeCover(kDarkRate * dark);

	// 成績の列の後ろに、上から下まで暗い帯（後ろの敵や弾が文字と重ならないように）
	if (kShowDetail)
	{
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(kBandAlpha * dark));
		DrawBox(kLeftX - kBandPad, 0, kValueRightX + kBandPad, Game::kScreenHeight, GetColor(0, 0, 0), true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		DrawBox(kValueRightX + kBandPad, 0, kValueRightX + kBandPad + 2, Game::kScreenHeight,
			Mid(), true);	// 帯の右のふち
	}

	// スタンプのあとは、結果の文字ごと揺らす
	int ox = 0;
	int oy = 0;
	int shakeElapsed = frame_ - kRankStart - kRankDropFrame;
	if (shakeElapsed >= 0 && shakeElapsed < kShakeFrame)
	{
		int power = kShakePower * (kShakeFrame - shakeElapsed) / kShakeFrame;
		ox = Random::Int(-power, power);
		oy = Random::Int(-power, power);
	}

	DrawTitle(ox, oy);
	if (kShowDetail)
	{
		DrawStats(ox, oy);
		DrawRank(ox, oy);
	}

	// スタンプの瞬間に画面を白く光らせる
	if (shakeElapsed >= 0 && shakeElapsed < kFlashFrame)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, 120 * (kFlashFrame - shakeElapsed) / kFlashFrame);
		DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, GetColor(255, 255, 255), true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}

	// ボタン案内（右下）
	int guideAlpha = static_cast<int>(255 * Progress(frame_, kGuideStart, kGuideFadeFrame));
	if (guideAlpha > 0)
	{
		std::vector<ButtonGuide::Item> items =
		{
			{ "ok", result_.isClear ? L"もう一度" : L"やり直す" },
			{ "back", L"タイトルへ" },
		};
		ButtonGuide::Draw(kGuideRightX, kGuideY, items, isPad_, smallFontHandle_, guideAlpha);
	}

	// 出ていくときは黒く
	if (fadeFrame_ >= 0)
	{
		DrawFadeCover(static_cast<float>(fadeFrame_) / kFadeOutFrame);
	}
}

void ResultScene::DrawTitle(int ox, int oy) const
{
	if (frame_ < kTitleStart) return;

	const wchar_t* title = result_.isClear ? L"ALL AREAS CLEARED" : L"GAME OVER";
	unsigned int color = result_.isClear ? Clear() : Lost();
	int x = kLeftX + ox;
	int y = kTitleY + oy;
	if (!kShowDetail)	// 見出しだけのときは画面の真ん中
	{
		int titleW = GetDrawStringWidthToHandle(title, static_cast<int>(wcslen(title)), titleFontHandle_);
		x = (Game::kScreenWidth - titleW) / 2 + ox;
		y = (Game::kScreenHeight - kTitleSize) / 2 + oy;
	}

	// グリッチ中：赤と水色にずらして重ねる（画面が乱れたように）
	if (glitchX_ != 0)
	{
		SetDrawBlendMode(DX_BLENDMODE_ADD, 160);
		DrawStringToHandle(x + glitchX_, y, title, GetColor(255, 40, 40), titleFontHandle_);
		DrawStringToHandle(x - glitchX_, y, title, GetColor(40, 200, 255), titleFontHandle_);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
	DrawStringToHandle(x, y, title, color, titleFontHandle_);
	if (!kShowDetail) return;

	// 下に小さく日本語と、区切りの線（自機が何者かは決まっていないので、テーマの「読み」で書く）
	const wchar_t* sub = result_.isClear ? L"すべての読みを、上回った" : L"癖を、読み切られた";
	DrawStringToHandle(x + 4, kSubY + oy, sub, Gray(), smallFontHandle_);
	float lineRate = EaseOut(Progress(frame_, kTitleStart, kGlitchFrame));
	DrawBox(x, kSubY + 30 + oy, x + static_cast<int>((kValueRightX - kLeftX) * lineRate), kSubY + 32 + oy, Mid(), true);
}

void ResultScene::DrawStats(int ox, int oy) const
{
	int readRate = GetReadRate(result_.readShot, result_.readHit);
	wchar_t area[64];
	swprintf_s(area, L"%d / %d", result_.area, WaveManager::kAreaMax);

	struct Row
	{
		const wchar_t* label;	// 項目名（小さく）
		const wchar_t* sub;		// 項目名の下の補足（小さく・灰色）
		int value;				// カウントアップする数字（-1 なら text をそのまま出す）
		int kind;				// 0:そのまま 1:時間 2:%
		unsigned int color;
	};
	wchar_t readSub[32];
	swprintf_s(readSub, L"命中 %d / %d", result_.readHit, result_.readShot);
	Row rows[] =
	{
		{ L"AREA",    WaveManager::GetAreaName(result_.area), -1, 0, Light() },
		{ L"TIME",    L"プレイ時間", result_.playFrame / 60, 1, Light() },
		{ L"DESTROY", L"倒した数", result_.killCount, 0, Light() },
		{ L"READ",    readSub, readRate, 2, (readRate >= 30) ? Lost() : Clear() },
	};

	for (int i = 0; i < 4; i++)
	{
		int start = kRowStart + i * kRowInterval;
		float t = EaseOut(Progress(frame_, start, kRowSlideFrame));
		if (t <= 0.0f) continue;

		int alpha = static_cast<int>(255 * t);
		int slide = static_cast<int>(kRowSlideDist * (1.0f - t));	// 左から入ってくる
		int x = kLeftX - slide + ox;
		int y = kRowY + i * kRowH + oy;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawStringToHandle(x, y, rows[i].label, Light(), smallFontHandle_);
		DrawStringToHandle(x, y + 24, rows[i].sub, Gray(), smallFontHandle_);

		// 数字：出てから kCountUpFrame かけて増える
		wchar_t text[64];
		float count = Progress(frame_, start, kCountUpFrame);
		int value = static_cast<int>(rows[i].value * count);
		if (rows[i].value < 0)		swprintf_s(text, L"%s", area);
		else if (rows[i].kind == 1)	swprintf_s(text, L"%d:%02d", value / 60, value % 60);
		else if (rows[i].kind == 2)	swprintf_s(text, L"%d%%", value);
		else						swprintf_s(text, L"%d", value);
		int textW = GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), valueFontHandle_);
		DrawStringToHandle(kValueRightX - slide + ox - textW, y + 2, text, rows[i].color, valueFontHandle_);

		// 行の下の細い線
		DrawBox(x, y + kRowH - 14, kValueRightX - slide + ox, y + kRowH - 13, Mid(), true);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	}
}

void ResultScene::DrawRank(int ox, int oy) const
{
	if (frame_ < kRankStart) return;

	// 「RANK」の小さい文字
	const wchar_t* label = L"RANK";
	int labelW = GetDrawStringWidthToHandle(label, 4, smallFontHandle_);
	DrawStringToHandle(kRankCenterX - labelW / 2 + ox, kRankCenterY - kRankSize / 2 - 40 + oy, label, Gray(), smallFontHandle_);

	// 大きいところから落ちてきて、ドンと止まる
	float t = Progress(frame_, kRankStart, kRankDropFrame);
	double scale = kRankStartScale + (1.0 - kRankStartScale) * t;
	int alpha = static_cast<int>(255 * t);

	wchar_t text[2] = { static_cast<wchar_t>(rank_), L'\0' };
	int textW = GetDrawStringWidthToHandle(text, 1, rankFontHandle_);

	// 文字を拡大して描く（DrawExtendStringToHandle：真ん中を合わせる）
	int w = static_cast<int>(textW * scale);
	int h = static_cast<int>(kRankSize * scale);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawExtendStringToHandle(kRankCenterX - w / 2 + ox, kRankCenterY - h / 2 + oy, scale, scale,
		text, RankColor(rank_), rankFontHandle_);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 止まったら四すみのカギで囲む（照準・HP パネルと同じ形）
	if (t >= 1.0f)
	{
		int half = kRankSize / 2 + 24;
		int l = kRankCenterX - half + ox, r = kRankCenterX + half + ox;
		int tp = kRankCenterY - half + oy, b = kRankCenterY + half + oy;
		constexpr int kHook = 22;
		constexpr int kW = 3;
		unsigned int c = RankColor(rank_);
		DrawBox(l, tp, l + kHook, tp + kW, c, true);	DrawBox(l, tp, l + kW, tp + kHook, c, true);
		DrawBox(r - kHook, tp, r, tp + kW, c, true);	DrawBox(r - kW, tp, r, tp + kHook, c, true);
		DrawBox(l, b - kW, l + kHook, b, c, true);		DrawBox(l, b - kHook, l + kW, b, c, true);
		DrawBox(r - kHook, b - kW, r, b, c, true);		DrawBox(r - kW, b - kHook, r, b, c, true);
	}
}

ResultScene::ResultScene(SceneController& ctrl, const ResultData& result) :
	Scene(ctrl),
	result_(result),
	frame_(kUseEffect ? 0 : kAllShownFrame),
	fadeFrame_(-1),
	isToTitle_(false),
	isPad_(false),
	rank_('C'),
	glitchX_(0),
	titleFontHandle_(CreateFontToHandle(Game::kFontName, kTitleSize, 3, DX_FONTTYPE_NORMAL)),
	valueFontHandle_(CreateFontToHandle(Game::kFontName, kValueSize, 2, DX_FONTTYPE_NORMAL)),
	rankFontHandle_(CreateFontToHandle(Game::kFontName, kRankSize, 4, DX_FONTTYPE_NORMAL)),
	smallFontHandle_(CreateFontToHandle(Game::kFontName, kSmallSize, 1, DX_FONTTYPE_NORMAL))
{
	rank_ = CalcRank();
}

ResultScene::~ResultScene()
{
	DeleteFontToHandle(titleFontHandle_);
	DeleteFontToHandle(valueFontHandle_);
	DeleteFontToHandle(rankFontHandle_);
	DeleteFontToHandle(smallFontHandle_);
}

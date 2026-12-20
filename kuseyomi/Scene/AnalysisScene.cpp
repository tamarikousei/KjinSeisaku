#include <DxLib.h>
#include "../Input.h"
#include "SceneController.h"
#include "AnalysisScene.h"
#include "../Game.h"
#include "../Game/LearnMap.h"
#include "../Game/PlayData.h"	// GetReadRate
#include "ButtonGuide.h"
#include <cwchar>	// wcslen, swprintf_s

namespace
{
	constexpr int kInputLockFrame = 60;	// ボタンを受けつけない時間（1秒）
	constexpr float kDarkRate = 0.85f;	// 後ろを暗くする割合
	constexpr int kBlinkFrame = 30;		// 案内の点滅
	constexpr bool kShowMap = false;	// 【一旦オフ】ミニマップ

	// ---- 画面を 3×3 に分けて数える ----
	constexpr int kRegionDiv = 3;
	constexpr int kRegionNum = kRegionDiv * kRegionDiv;
	// 番号 = 縦 × 3 + 横
	const wchar_t* const kRegionName[kRegionNum] =
	{
		L"左上", L"上",     L"右上",
		L"左",   L"真ん中", L"右",
		L"左下", L"下",     L"右下",
	};
	// DodgeMap と同じ順
	const wchar_t* const kDirName[DodgeMap::kDirNum] =
	{
		L"右", L"右下", L"下", L"左下", L"左", L"左上", L"上", L"右上", L"止まる",
	};

	// ---- 文字の位置 ----
	constexpr int kTitleY = 30;
	constexpr int kTitleSize = 36;
	constexpr int kSubTitleY = 80;
	constexpr int kGuideY = 650;

	// ---- 左：ミニマップ（半分の大きさ） ----
	constexpr int kMiniCell = LearnMap::kCellSize / 2;
	constexpr int kMapX = 60;
	constexpr int kMapY = 160;
	constexpr int kMapW = kMiniCell * LearnMap::kCols;
	constexpr int kMapH = kMiniCell * LearnMap::kRows;
	constexpr int kMapMaxAlpha = 230;

	// ---- 右：文字と棒グラフ ----
	constexpr int kInfoX = kShowMap ? 760 : 440;	// マップなしなら真ん中寄せ
	constexpr int kPlaceY = 160;
	constexpr int kPlaceBigSize = 28;
	constexpr int kDodgeY = 280;
	constexpr int kDodgeTopY = 310;		// 棒グラフの1本目
	constexpr int kDodgeLineH = 26;
	constexpr int kBarX = kInfoX + 70;
	constexpr int kBarMaxW = 300;		// 一番長い棒
	constexpr int kBarH = 16;

	// ---- 一番下：読まれた率 ----
	constexpr int kReadY = 600;
	constexpr int kReadHighRate = 30;	// これ以上は赤（よく読まれている）

	// 色（GetColor は DxLib 初期化後でないと使えないので関数にする）
	unsigned int White() { return GetColor(255, 255, 255); }
	unsigned int Gray() { return GetColor(170, 170, 190); }
	unsigned int Hot() { return GetColor(255, 220, 60); }
	unsigned int BarColor() { return GetColor(110, 150, 220); }

	// 真ん中そろえで描く
	void DrawCenterString(int y, const wchar_t* text, unsigned int color, int size)
	{
		int oldSize = GetFontSize();
		SetFontSize(size);
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		DrawString((Game::kScreenWidth - textW) / 2, y, text, color);
		SetFontSize(oldSize);	// 必ず戻す
	}

	// マスの番号 → 3×3 の番号
	int ToRegionCol(int col)
	{
		int centerX = col * LearnMap::kCellSize + LearnMap::kCellSize / 2;
		return centerX * kRegionDiv / Game::kScreenWidth;
	}
	int ToRegionRow(int row)
	{
		int centerY = row * LearnMap::kCellSize + LearnMap::kCellSize / 2;
		return centerY * kRegionDiv / Game::kScreenHeight;
	}
}

AnalysisScene::AnalysisScene(SceneController& ctrl, int clearArea, const LearnMap& learnMap, const DodgeMap& dodgeMap,
	int readShot, int readHit) :
	Scene(ctrl),
	frame_(0),
	clearArea_(clearArea),
	learnMap_(learnMap),
	hasPlaceData_(false),
	maxCount_(0.0f),
	hotRow_(0),
	hotCol_(0),
	hotRegion_(0),
	hotRegionRate_(0),
	hasDodgeData_(false),
	dodgeRate_(),
	topDodgeDir_(0),
	readShot_(readShot),
	readHit_(readHit),
	isPad_(false),
	smallFontHandle_(CreateFontToHandle(Game::kFontName, 18, 1, DX_FONTTYPE_NORMAL))
{
	// 記録は変わらないので最初に1回だけ集計
	AnalyzePlace();
	AnalyzeDodge(dodgeMap);
}

AnalysisScene::~AnalysisScene()
{
	DeleteFontToHandle(smallFontHandle_);
}

void AnalysisScene::AnalyzePlace()
{
	float regionSum[kRegionNum] = {};
	float total = 0.0f;

	for (int row = 0; row < LearnMap::kRows; row++)
	{
		for (int col = 0; col < LearnMap::kCols; col++)
		{
			float count = learnMap_.GetCount(row, col);
			int region = ToRegionRow(row) * kRegionDiv + ToRegionCol(col);
			regionSum[region] += count;
			total += count;

			// 一番濃いマス
			if (count > maxCount_)
			{
				maxCount_ = count;
				hotRow_ = row;
				hotCol_ = col;
			}
		}
	}

	hasPlaceData_ = (total > 0.0f);
	if (!hasPlaceData_) return;

	// 一番多い場所
	for (int i = 0; i < kRegionNum; i++)
	{
		if (regionSum[i] > regionSum[hotRegion_]) hotRegion_ = i;
	}
	hotRegionRate_ = static_cast<int>(regionSum[hotRegion_] / total * 100.0f + 0.5f);	// %（四捨五入）
}

void AnalysisScene::AnalyzeDodge(const DodgeMap& dodgeMap)
{
	float total = 0.0f;
	for (int i = 0; i < DodgeMap::kDirNum; i++)
	{
		total += dodgeMap.GetCount(i);
	}

	hasDodgeData_ = (total > 0.0f);
	if (!hasDodgeData_) return;

	for (int i = 0; i < DodgeMap::kDirNum; i++)
	{
		dodgeRate_[i] = static_cast<int>(dodgeMap.GetCount(i) / total * 100.0f + 0.5f);
		if (dodgeMap.GetCount(i) > dodgeMap.GetCount(topDodgeDir_)) topDodgeDir_ = i;
	}
}

void AnalysisScene::Update(Input& input)
{
	frame_++;
	isPad_ = input.IsUsingPad();
	if (frame_ < kInputLockFrame) return;

	if (input.IsTriggered("ok"))
	{
		controller_.PopScene();	// ゲームに戻る
		return;					// 自分はもう消えている
	}
}

void AnalysisScene::Draw()
{
	DrawFadeCover(kDarkRate);	// 後ろを暗く

	// ---- タイトル ----
	DrawCenterString(kTitleY, L"ANALYSIS REPORT", White(), kTitleSize);
	wchar_t subTitle[64];
	swprintf_s(subTitle, L"区画 %d の行動データを解析しました", clearArea_);
	DrawCenterString(kSubTitleY, subTitle, Gray(), 20);

	if (kShowMap) DrawHeatmap();
	DrawPlace();
	DrawDodge();
	DrawReadRate();

	// ---- 右下のボタン案内（リザルト・ポーズと同じ形）。ボタンを受けつけるようになってから出す ----
	if (frame_ >= kInputLockFrame)
	{
		std::vector<ButtonGuide::Item> items = { { "ok", L"次の区画へ" } };
		ButtonGuide::Draw(Game::kScreenWidth - 60, Game::kScreenHeight - 60, items, isPad_, smallFontHandle_);
	}
}

void AnalysisScene::DrawHeatmap() const
{
	DrawString(kMapX, kMapY - 26, L"居場所の記録（濃いほど長くいた）", White());

	DrawBox(kMapX, kMapY, kMapX + kMapW, kMapY + kMapH, GetColor(10, 15, 35), true);	// 下地

	for (int row = 0; row < LearnMap::kRows; row++)
	{
		for (int col = 0; col < LearnMap::kCols; col++)
		{
			int x = kMapX + col * kMiniCell;
			int y = kMapY + row * kMiniCell;

			if (hasPlaceData_)
			{
				// 一番濃いマスを 1.0 とした濃さ
				float rate = learnMap_.GetCount(row, col) / maxCount_;
				int alpha = static_cast<int>(rate * kMapMaxAlpha);
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
				DrawBox(x, y, x + kMiniCell, y + kMiniCell, GetColor(255, 140, 0), true);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);		// 必ず戻す
			}
			DrawBox(x, y, x + kMiniCell, y + kMiniCell, GetColor(40, 50, 80), false);	// 枠
		}
	}

	if (!hasPlaceData_)
	{
		DrawString(kMapX + 20, kMapY + kMapH / 2, L"まだ記録がありません", Gray());
		return;
	}

	// ---- 一番いた場所を黄色い枠で囲む ----
	int minCol = LearnMap::kCols, maxCol = -1;
	for (int col = 0; col < LearnMap::kCols; col++)
	{
		if (ToRegionCol(col) != hotRegion_ % kRegionDiv) continue;
		if (col < minCol) minCol = col;
		if (col > maxCol) maxCol = col;
	}
	int minRow = LearnMap::kRows, maxRow = -1;
	for (int row = 0; row < LearnMap::kRows; row++)
	{
		if (ToRegionRow(row) != hotRegion_ / kRegionDiv) continue;
		if (row < minRow) minRow = row;
		if (row > maxRow) maxRow = row;
	}
	int left = kMapX + minCol * kMiniCell;
	int top = kMapY + minRow * kMiniCell;
	int right = kMapX + (maxCol + 1) * kMiniCell;
	int bottom = kMapY + (maxRow + 1) * kMiniCell;
	DrawBox(left, top, right, bottom, Hot(), false);
	DrawBox(left + 1, top + 1, right - 1, bottom - 1, Hot(), false);	// 2重で太く

	// ---- 一番濃いマスに白い枠 ----
	int hx = kMapX + hotCol_ * kMiniCell;
	int hy = kMapY + hotRow_ * kMiniCell;
	DrawBox(hx, hy, hx + kMiniCell, hy + kMiniCell, White(), false);
}

void AnalysisScene::DrawPlace() const
{
	DrawString(kInfoX, kPlaceY, L"よくいる場所", White());
	if (!hasPlaceData_)
	{
		DrawString(kInfoX, kPlaceY + 30, L"まだ記録がありません", Gray());
		return;
	}

	// 「右下 に 38%」（%% で % を1文字）
	int oldSize = GetFontSize();
	SetFontSize(kPlaceBigSize);
	DrawFormatString(kInfoX, kPlaceY + 30, Hot(), L"%s に %d%%", kRegionName[hotRegion_], hotRegionRate_);
	SetFontSize(oldSize);	// 必ず戻す

	DrawString(kInfoX, kPlaceY + 72, L"→ 敵はこのあたりを狙って撃ってきます", Gray());
}

void AnalysisScene::DrawDodge() const
{
	DrawString(kInfoX, kDodgeY, L"弾が近いときの よけ方", White());
	if (!hasDodgeData_)
	{
		DrawString(kInfoX, kDodgeTopY, L"まだ記録がありません", Gray());
		return;
	}

	int topRate = dodgeRate_[topDodgeDir_];
	for (int i = 0; i < DodgeMap::kDirNum; i++)
	{
		int y = kDodgeTopY + i * kDodgeLineH;
		unsigned int color = (i == topDodgeDir_) ? Hot() : Gray();	// 一番多い向きは黄色

		DrawString(kInfoX, y, kDirName[i], color);
		int barW = (topRate > 0) ? kBarMaxW * dodgeRate_[i] / topRate : 0;	// 一番多い向きが最大の長さ
		DrawBox(kBarX, y + 2, kBarX + barW, y + 2 + kBarH, (i == topDodgeDir_) ? Hot() : BarColor(), true);
		DrawFormatString(kBarX + kBarMaxW + 10, y, color, L"%d%%", dodgeRate_[i]);
	}

	int summaryY = kDodgeTopY + DodgeMap::kDirNum * kDodgeLineH + 10;
	DrawFormatString(kInfoX, summaryY, Gray(), L"→ 「%s」へよけるくせを読まれています", kDirName[topDodgeDir_]);
}

void AnalysisScene::DrawReadRate() const
{
	// 「読まれた率 23%（読んだ攻撃 40 のうち 9 が命中）」
	int y = kReadY;
	DrawString(kInfoX, y, L"読まれた率", White());
	if (readShot_ <= 0)
	{
		DrawString(kInfoX + 120, y, L"まだ読まれていません", Gray());
		return;
	}
	int rate = GetReadRate(readShot_, readHit_);
	unsigned int color = (rate >= kReadHighRate) ? GetColor(255, 90, 90) : Hot();	// 高いと赤
	int oldSize = GetFontSize();
	SetFontSize(kPlaceBigSize);
	DrawFormatString(kInfoX + 120, y - 6, color, L"%d%%", rate);
	SetFontSize(oldSize);	// 必ず戻す
	DrawFormatString(kInfoX + 200, y, Gray(), L"（読んだ攻撃 %d のうち %d が命中）", readShot_, readHit_);
}

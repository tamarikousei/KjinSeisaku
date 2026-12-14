#include <DxLib.h>
#include "../Input.h"
#include "SceneController.h"
#include "AnalysisScene.h"
#include "../Game.h"
#include "../Game/LearnMap.h"
#include <cwchar>	// wcslen, swprintf_s

namespace
{
	constexpr int kInputLockFrame = 60;	// ボタンを受けつけない時間（1秒 × 60fps）。連打で一瞬で消えないように
	constexpr float kDarkRate = 0.85f;	// 後ろのゲーム画面をどのくらい暗くするか（0.0 透明 〜 1.0 真っ黒）。文字が多いので濃いめ
	constexpr int kBlinkFrame = 30;		// 「決定ボタンで続ける」の点滅の間隔（0.5秒）
	constexpr bool kShowMap = false;	// 【一旦オフ】左の居場所ミニマップを出すか（true にすると戻る）

	// ---- 画面を 3×3 に分けて「どのあたりにいたか」を数える ----
	constexpr int kRegionDiv = 3;							// 縦・横それぞれ何分割するか
	constexpr int kRegionNum = kRegionDiv * kRegionDiv;		// 場所の数（9）
	// 場所の名前（番号 = 縦の番号 × 3 + 横の番号）
	const wchar_t* const kRegionName[kRegionNum] =
	{
		L"左上", L"上",     L"右上",
		L"左",   L"真ん中", L"右",
		L"左下", L"下",     L"右下",
	};
	// よけ方の向きの名前（DodgeMap と同じ順番。0:右 1:右下 … 7:右上 8:止まる）
	const wchar_t* const kDirName[DodgeMap::kDirNum] =
	{
		L"右", L"右下", L"下", L"左下", L"左", L"左上", L"上", L"右上", L"止まる",
	};

	// ---- 文字の位置 ----
	constexpr int kTitleY = 30;			// 「ANALYSIS REPORT」
	constexpr int kTitleSize = 36;
	constexpr int kSubTitleY = 80;		// 「区画 〇 の解析結果」
	constexpr int kGuideY = 650;		// 「決定ボタンで続ける」

	// ---- 左：居場所のミニマップ（本物の画面を半分の大きさにしたもの） ----
	constexpr int kMiniCell = LearnMap::kCellSize / 2;	// 1マスの大きさ（80 → 40px）
	constexpr int kMapX = 60;							// ミニマップの左上
	constexpr int kMapY = 160;
	constexpr int kMapW = kMiniCell * LearnMap::kCols;	// 幅（40 × 16 = 640px）
	constexpr int kMapH = kMiniCell * LearnMap::kRows;	// 高さ（40 × 9 = 360px）
	constexpr int kMapMaxAlpha = 230;					// 一番濃いマスの不透明度（ゲーム中より濃くして見やすく）

	// ---- 右：文字と棒グラフ ----
	constexpr int kInfoX = kShowMap ? 760 : 440;	// 右側の文字の左はし（マップを出さないときは、真ん中に寄せる）
	constexpr int kPlaceY = 160;		// 「よくいる場所」
	constexpr int kPlaceBigSize = 28;	// 「右下 に 38%」の文字の大きさ
	constexpr int kDodgeY = 280;		// 「よけ方のくせ」
	constexpr int kDodgeTopY = 310;		// 棒グラフの1本目
	constexpr int kDodgeLineH = 26;		// 棒グラフの行の間隔
	constexpr int kBarX = kInfoX + 70;	// 棒の左はし（向きの名前の右）
	constexpr int kBarMaxW = 300;		// 一番多い向きの棒の長さ
	constexpr int kBarH = 16;			// 棒の太さ

	// 色（GetColor は DxLib の初期化のあとでないと正しく動かないので、定数にせず関数にする）
	unsigned int White() { return GetColor(255, 255, 255); }
	unsigned int Gray() { return GetColor(170, 170, 190); }
	unsigned int Hot() { return GetColor(255, 220, 60); }	// 「ここが読まれている」の黄色
	unsigned int BarColor() { return GetColor(110, 150, 220); }	// ふつうの棒の色

	// 文字を画面の真ん中にそろえて描く（size：文字の大きさ）
	void DrawCenterString(int y, const wchar_t* text, unsigned int color, int size)
	{
		int oldSize = GetFontSize();	// 元の文字の大きさを覚えておく
		SetFontSize(size);
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		DrawString((Game::kScreenWidth - textW) / 2, y, text, color);
		SetFontSize(oldSize);	// 必ず元に戻す！
	}

	// マスの番号 → 3×3 の場所の番号（マスの真ん中が、画面の何分の何にあるかで決める）
	// 例：横16マスなら 0〜4 が左、5〜10 が真ん中、11〜15 が右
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

AnalysisScene::AnalysisScene(SceneController& ctrl, int clearArea, const LearnMap& learnMap, const DodgeMap& dodgeMap) :
	Scene(ctrl),
	frame_(0),				// 最初は 0 フレーム目
	clearArea_(clearArea),	// 終わった区画の番号を覚えておく
	learnMap_(learnMap),	// 渡された記録を覚えておく（コピーではなく、GameScene のものを見る）
	hasPlaceData_(false),
	maxCount_(0.0f),
	hotRow_(0),
	hotCol_(0),
	hotRegion_(0),
	hotRegionRate_(0),
	hasDodgeData_(false),
	dodgeRate_(),			// () で全部 0 になる
	topDodgeDir_(0)
{
	// 解析画面のあいだは記録が変わらないので、最初に1回だけ集計しておく（毎フレーム計算しなくてすむ）
	AnalyzePlace();
	AnalyzeDodge(dodgeMap);
}

void AnalysisScene::AnalyzePlace()
{
	float regionSum[kRegionNum] = {};	// 場所ごとの合計（{} で全部 0）
	float total = 0.0f;					// 全部のマスの合計

	for (int row = 0; row < LearnMap::kRows; row++)
	{
		for (int col = 0; col < LearnMap::kCols; col++)
		{
			float count = learnMap_.GetCount(row, col);
			int region = ToRegionRow(row) * kRegionDiv + ToRegionCol(col);	// このマスが 3×3 のどこか
			regionSum[region] += count;
			total += count;

			// 一番濃いマスを覚えておく（ミニマップで白い枠を付ける）
			if (count > maxCount_)
			{
				maxCount_ = count;
				hotRow_ = row;
				hotCol_ = col;
			}
		}
	}

	hasPlaceData_ = (total > 0.0f);
	if (!hasPlaceData_) return;	// 何も記録がない（割り算で 0 で割らないように、ここで終わる）

	// 合計が一番多い場所を探す
	for (int i = 0; i < kRegionNum; i++)
	{
		if (regionSum[i] > regionSum[hotRegion_]) hotRegion_ = i;
	}
	// 割合（%）。+0.5f で四捨五入（例：37.6 → 38）
	// ※ ウェーブの終わりの ×0.8 は全部のマスに同じようにかかるので、割合は変わらない
	hotRegionRate_ = static_cast<int>(regionSum[hotRegion_] / total * 100.0f + 0.5f);
}

void AnalysisScene::AnalyzeDodge(const DodgeMap& dodgeMap)
{
	float total = 0.0f;
	for (int i = 0; i < DodgeMap::kDirNum; i++)
	{
		total += dodgeMap.GetCount(i);
	}

	hasDodgeData_ = (total > 0.0f);
	if (!hasDodgeData_) return;	// 弾の近くで動いた記録がない

	for (int i = 0; i < DodgeMap::kDirNum; i++)
	{
		dodgeRate_[i] = static_cast<int>(dodgeMap.GetCount(i) / total * 100.0f + 0.5f);	// 四捨五入で %
		if (dodgeMap.GetCount(i) > dodgeMap.GetCount(topDodgeDir_)) topDodgeDir_ = i;	// 一番多い向き
	}
}

void AnalysisScene::Update(Input& input)
{
	frame_++;
	if (frame_ < kInputLockFrame) return;	// 最初の1秒は、ボタンを押しても何もしない

	// 決定ボタンで、ゲームに戻る
	if (input.IsTriggered("ok"))
	{
		controller_.PopScene();	// 自分（解析画面）を消して、下のゲームを一番手前に戻す
		return;					// ↑で自分が消えたので、このあと何もしてはいけない
	}
}

void AnalysisScene::Draw()
{
	DrawFadeCover(kDarkRate);	// 後ろのゲーム画面を暗くする（Scene にある関数をそのまま使える）

	// ---- 上：タイトル ----
	DrawCenterString(kTitleY, L"ANALYSIS REPORT", White(), kTitleSize);
	wchar_t subTitle[64];
	swprintf_s(subTitle, L"区画 %d の行動データを解析しました", clearArea_);	// %d に区画の番号が入る
	DrawCenterString(kSubTitleY, subTitle, Gray(), 20);

	if (kShowMap) DrawHeatmap();	// 左（一旦オフ）
	DrawPlace();	// 右上
	DrawDodge();	// 右下

	// ---- 下：案内（ボタンを受けつけるようになったら、点滅で出す） ----
	if (frame_ >= kInputLockFrame && (frame_ / kBlinkFrame) % 2 == 0)
	{
		DrawCenterString(kGuideY, L"決定ボタンで次の区画へ", White(), 20);
	}
}

void AnalysisScene::DrawHeatmap() const
{
	DrawString(kMapX, kMapY - 26, L"居場所の記録（濃いほど長くいた）", White());

	// 下地（後ろのゲーム画面が透けないように、紺色で塗る）
	DrawBox(kMapX, kMapY, kMapX + kMapW, kMapY + kMapH, GetColor(10, 15, 35), true);

	for (int row = 0; row < LearnMap::kRows; row++)
	{
		for (int col = 0; col < LearnMap::kCols; col++)
		{
			int x = kMapX + col * kMiniCell;
			int y = kMapY + row * kMiniCell;

			if (hasPlaceData_)
			{
				// 一番濃いマスを 1.0 として濃さを決める（例：最大 20 回、このマス 5 回 → 0.25）
				// ゲーム中の表示（15回で一番濃い）とちがい、少ししか記録がなくても違いが見える
				float rate = learnMap_.GetCount(row, col) / maxCount_;
				int alpha = static_cast<int>(rate * kMapMaxAlpha);
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);	// ここから半透明で描く
				DrawBox(x, y, x + kMiniCell, y + kMiniCell, GetColor(255, 140, 0), true);
				SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);		// 必ず元に戻す！
			}
			DrawBox(x, y, x + kMiniCell, y + kMiniCell, GetColor(40, 50, 80), false);	// マスの枠
		}
	}

	if (!hasPlaceData_)
	{
		DrawString(kMapX + 20, kMapY + kMapH / 2, L"まだ記録がありません", Gray());
		return;
	}

	// ---- 一番いた場所（3×3 の1つ）を黄色い枠で囲む ----
	// その場所に入るマスの、はし（一番左・右・上・下）を探す
	int minCol = LearnMap::kCols, maxCol = -1;
	for (int col = 0; col < LearnMap::kCols; col++)
	{
		if (ToRegionCol(col) != hotRegion_ % kRegionDiv) continue;	// 横の番号 = 場所の番号 ÷ 3 の余り
		if (col < minCol) minCol = col;
		if (col > maxCol) maxCol = col;
	}
	int minRow = LearnMap::kRows, maxRow = -1;
	for (int row = 0; row < LearnMap::kRows; row++)
	{
		if (ToRegionRow(row) != hotRegion_ / kRegionDiv) continue;	// 縦の番号 = 場所の番号 ÷ 3
		if (row < minRow) minRow = row;
		if (row > maxRow) maxRow = row;
	}
	int left = kMapX + minCol * kMiniCell;
	int top = kMapY + minRow * kMiniCell;
	int right = kMapX + (maxCol + 1) * kMiniCell;	// +1 で、右はしのマスの右がわまで
	int bottom = kMapY + (maxRow + 1) * kMiniCell;
	DrawBox(left, top, right, bottom, Hot(), false);
	DrawBox(left + 1, top + 1, right - 1, bottom - 1, Hot(), false);	// 2重にして太く見せる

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

	// 「右下 に 38%」を大きく出す（%% と書くと、% が1文字出る）
	int oldSize = GetFontSize();
	SetFontSize(kPlaceBigSize);
	DrawFormatString(kInfoX, kPlaceY + 30, Hot(), L"%s に %d%%", kRegionName[hotRegion_], hotRegionRate_);
	SetFontSize(oldSize);	// 必ず元に戻す！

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

	int topRate = dodgeRate_[topDodgeDir_];	// 一番多い向きの割合（棒の長さの基準）
	for (int i = 0; i < DodgeMap::kDirNum; i++)
	{
		int y = kDodgeTopY + i * kDodgeLineH;
		unsigned int color = (i == topDodgeDir_) ? Hot() : Gray();	// 一番多い向きだけ黄色

		DrawString(kInfoX, y, kDirName[i], color);
		// 一番多い向きを kBarMaxW として、ほかは割合で短くする（例：最大 40%、この向き 10% → 300 × 10 / 40 = 75px）
		int barW = (topRate > 0) ? kBarMaxW * dodgeRate_[i] / topRate : 0;
		DrawBox(kBarX, y + 2, kBarX + barW, y + 2 + kBarH, (i == topDodgeDir_) ? Hot() : BarColor(), true);
		DrawFormatString(kBarX + kBarMaxW + 10, y, color, L"%d%%", dodgeRate_[i]);
	}

	int summaryY = kDodgeTopY + DodgeMap::kDirNum * kDodgeLineH + 10;	// 棒グラフのすぐ下
	DrawFormatString(kInfoX, summaryY, Gray(), L"→ 「%s」へよけるくせを読まれています", kDirName[topDodgeDir_]);
}

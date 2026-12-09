#include <DxLib.h>
#include "../Input.h"
#include "SceneController.h"
#include "AnalysisScene.h"

namespace
{
	constexpr int kInputLockFrame = 60;	// ボタンを受けつけない時間（1秒 × 60fps）。連打で一瞬で消えないように
	constexpr float kDarkRate = 0.7f;	// 後ろのゲーム画面をどのくらい暗くするか（0.0 透明 〜 1.0 真っ黒）
}

AnalysisScene::AnalysisScene(SceneController& ctrl) :
	Scene(ctrl),
	frame_(0)		// 最初は 0 フレーム目
{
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

	DrawString(560, 300, L"ANALYSIS", GetColor(255, 255, 255));
	if (frame_ >= kInputLockFrame)	// ボタンを受けつけるようになったら、案内を出す
	{
		DrawString(520, 420, L"決定ボタンで続ける", GetColor(200, 200, 200));
	}
}

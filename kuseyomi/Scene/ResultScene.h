#pragma once
#include "Scene.h"
#include "../Game/PlayData.h"

// 結果画面：止まったゲーム画面の上にかぶせる（GameScene が PushScene する）
// 演出：暗くなる → 見出しがグリッチして出る → 成績が1行ずつ出る → ランクのスタンプ → ボタン案内
// 決定：やり直す（クリアなら最初から）／もどる：タイトルへ
class ResultScene : public Scene
{
private:
	ResultData result_;
	int frame_;			// 出てからのフレーム数（演出の時計）
	int fadeFrame_;		// 出ていくときのフェード（-1 ならまだ）
	bool isToTitle_;	// フェードのあとタイトルへ（false ならやり直す）
	bool isPad_;		// ボタン案内をパッド用にするか
	char rank_;			// 'S' 'A' 'B' 'C'
	int glitchX_;		// 見出しのずれ（数フレームごとに選び直す）

	int titleFontHandle_;	// 見出し
	int valueFontHandle_;	// 成績の数字
	int rankFontHandle_;	// ランクの文字
	int smallFontHandle_;	// 小さい文字・ボタン案内

	char CalcRank() const;
	void DrawTitle(int ox, int oy) const;
	void DrawStats(int ox, int oy) const;
	void DrawRank(int ox, int oy) const;

public:
	ResultScene(SceneController& ctrl, const ResultData& result);
	~ResultScene();

	void Update(Input& input) override;
	void Draw() override;
};

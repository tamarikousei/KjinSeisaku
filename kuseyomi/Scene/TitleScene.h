#pragma once
#include "Scene.h"

// タイトル
class TitleScene : public Scene
{
private:
	int frame_;	// フェード・点滅用
	int animFrame_;	// スキャンライン用（リセットしない）
	int logoHandle_;
	static constexpr int kGlitchBandNum = 8;	// ロゴを切る帯の数
	int glitchOffset_[kGlitchBandNum];		// 帯ごとのずれ

	using UpdateFunc_t = void (TitleScene::*)(Input&);
	using DrawFunc_t = void (TitleScene::*)();

	UpdateFunc_t update_;
	DrawFunc_t draw_;

	void FadeInUpdate(Input&);
	void NormalUpdate(Input& input);
	void StartUpdate(Input&);			// スタート演出
	void FadeOutUpdate(Input&);

	void FadeDraw();
	void NormalDraw();
	void StartDraw();

	void DrawLogo(int x, int y, int w, int h);	// ロゴ ＋ スキャンライン
	void DrawStartText(int blinkInterval);

public:
	TitleScene(SceneController& ctrl);
	~TitleScene();

	void Update(Input& input) override;
	void Draw() override;
};

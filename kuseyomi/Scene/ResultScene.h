#pragma once
#include "Scene.h"

// 結果画面
class ResultScene : public Scene
{
private:
	bool isClear_;
	int playFrame_;		// プレイ時間（フレーム）
	int frame_;			// フェード用

	using UpdateFunc_t = void (ResultScene::*)(Input&);
	using DrawFunc_t = void (ResultScene::*)();
	UpdateFunc_t update_;
	DrawFunc_t draw_;

	void FadeInUpdate(Input&);
	void NormalUpdate(Input& input);
	void FadeOutUpdate(Input&);

	void NormalDraw();
	void FadeDraw();

public:
	ResultScene(SceneController& ctrl, bool isClear, int playFrame);
	~ResultScene();

	void Update(Input& input) override;
	void Draw() override;
};

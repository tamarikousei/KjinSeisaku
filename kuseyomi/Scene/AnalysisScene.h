#pragma once
#include "Scene.h"

// 解析画面：区画の終わりに、ゲームの上にかぶせて出す（PushScene）
// 決定ボタンで PopScene すると、ゲームが止まったところから続く
class AnalysisScene : public Scene
{
private:
	int frame_;		// 出てからのフレーム数（最初の1秒はボタンを受けつけない、に使う）

public:
	AnalysisScene(SceneController& ctrl);

	void Update(Input& input) override;
	void Draw() override;
};

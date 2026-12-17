#pragma once

// 参照・ポインタだけなので名前の宣言で足りる
class SceneController;
class Input;

// シーンの親クラス
class Scene
{
protected:
	SceneController& controller_;

	// 画面に黒をかぶせる（rate：0.0 透明 〜 1.0 真っ黒）
	void DrawFadeCover(float rate) const;
public:
	Scene(SceneController& ctrl);

	virtual ~Scene() {}

	virtual void Update(Input& input)=0;
	virtual void Draw() = 0;
};


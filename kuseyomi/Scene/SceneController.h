#pragma once
#include<memory>
#include<list>
class Scene;
class Input;

// シーンの切り替え・更新・描画
class SceneController
{
private:
	std::list<std::shared_ptr<Scene>> scenes_;	// 積まれたシーン（最後が一番手前）
public:

	void ResetScene(std::shared_ptr<Scene> newScene);	// 1つだけにする
	void ChangeScene(std::shared_ptr<Scene> newScene);	// 一番手前を入れ替える
	void PushScene(std::shared_ptr<Scene> newScene);	// 上に積む
	void PopScene();	// 一番手前を外す（1つしかなければ何もしない）

	void Update(Input& input);	// 一番手前だけ
	void Draw();	// 全部
};


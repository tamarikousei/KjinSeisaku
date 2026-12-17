#include "SceneController.h"
#include"Scene.h"
void SceneController::ResetScene(std::shared_ptr<Scene> newScene)
{
	scenes_.clear();
	scenes_.push_back(newScene);
}
void SceneController::ChangeScene(std::shared_ptr<Scene> newScene)
{
	if (scenes_.empty()) {
		scenes_.push_back(newScene);
		return;
	}
	scenes_.back() = newScene;	// 一番手前を入れ替える
}

void SceneController::PushScene(std::shared_ptr<Scene> newScene)
{
	scenes_.push_back(newScene);
}

void SceneController::PopScene()
{
	if (scenes_.size() <= 1) {
		return;
	}
	scenes_.pop_back();
}

void SceneController::Update(Input& input)
{
	// 一番手前だけ更新
	scenes_.back()->Update(input);
}

void SceneController::Draw()
{
	// 全部描く（奥 → 手前）
	for (auto& scene : scenes_) {
		scene->Draw();
	}

}

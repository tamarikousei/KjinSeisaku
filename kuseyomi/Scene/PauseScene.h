#pragma once
#include "Scene.h"
#include "MenuList.h"
#include "../Game/PlayData.h"

// ポーズ画面：ゲームの上にかぶせる（P・Tab・START）
// 再開 ／ 区画の最初からやり直す ／ タイトルへ
class PauseScene : public Scene
{
private:
	int frame_;
	MenuList menu_;
	AreaStartData retry_;	// やり直すときに使う（GameScene からコピー）
	int titleFontHandle_;
	int smallFontHandle_;	// ボタン案内
	bool isPad_;			// ボタン案内をパッド用にするか

public:
	PauseScene(SceneController& ctrl, const AreaStartData& retry);
	~PauseScene();

	void Update(Input& input) override;
	void Draw() override;
};

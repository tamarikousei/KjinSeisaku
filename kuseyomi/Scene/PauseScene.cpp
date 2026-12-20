#include <DxLib.h>
#include <memory>
#include "../Input.h"
#include "../Game.h"
#include "SceneController.h"
#include "PauseScene.h"
#include "GameScene.h"
#include "TitleScene.h"
#include "ButtonGuide.h"

namespace
{
	constexpr float kDarkRate = 0.82f;	// 後ろを暗くする割合
	constexpr int kTitleY = 170;
	constexpr int kTitleSize = 48;
	constexpr int kMenuY = 330;
	constexpr int kMenuSize = 24;
	constexpr int kGuideRightX = Game::kScreenWidth - 60;	// ボタン案内（右下）
	constexpr int kGuideY = Game::kScreenHeight - 60;
	constexpr int kSmallSize = 18;

	enum MenuItem
	{
		kResume,	// 再開
		kRetry,		// 区画の最初から
		kToTitle,	// タイトルへ
	};
}

PauseScene::PauseScene(SceneController& ctrl, const AreaStartData& retry) :
	Scene(ctrl),
	frame_(0),
	menu_({ L"つづける", L"区画の最初からやり直す", L"タイトルへ" }, Game::kScreenWidth / 2, kMenuY, kMenuSize),
	retry_(retry),
	titleFontHandle_(CreateFontToHandle(Game::kFontName, kTitleSize, 3, DX_FONTTYPE_NORMAL)),
	smallFontHandle_(CreateFontToHandle(Game::kFontName, kSmallSize, 1, DX_FONTTYPE_NORMAL)),
	isPad_(false)
{
}

PauseScene::~PauseScene()
{
	DeleteFontToHandle(titleFontHandle_);
	DeleteFontToHandle(smallFontHandle_);
}

void PauseScene::Update(Input& input)
{
	frame_++;
	isPad_ = input.IsUsingPad();
	SetMouseDispFlag(TRUE);	// メニューはマウスでも選べるように出す

	// キャンセル（戻る）・もう一度ポーズで、そのまま再開
	if (input.IsTriggered("back") || input.IsTriggered("pause"))
	{
		controller_.PopScene();
		return;	// 自分はもう消えている
	}

	switch (menu_.Update(input))
	{
	case kResume:
		controller_.PopScene();
		return;
	case kRetry:
		// ゲームごと作り直す（区画の始まりの記録から）
		controller_.ResetScene(std::make_shared<GameScene>(controller_, retry_));
		return;
	case kToTitle:
		controller_.ResetScene(std::make_shared<TitleScene>(controller_));
		return;
	default:
		break;
	}
}

void PauseScene::Draw()
{
	DrawFadeCover(kDarkRate);	// 後ろのゲームを暗く

	const wchar_t* title = L"PAUSE";
	int titleW = GetDrawStringWidthToHandle(title, static_cast<int>(wcslen(title)), titleFontHandle_);
	DrawStringToHandle((Game::kScreenWidth - titleW) / 2, kTitleY, title, GetColor(203, 219, 252), titleFontHandle_);

	menu_.Draw(frame_);

	// 右下のボタン案内（リザルトと同じ形）
	std::vector<ButtonGuide::Item> items =
	{
		{ "ok", L"決定" },
		{ "back", L"もどる" },
	};
	ButtonGuide::Draw(kGuideRightX, kGuideY, items, isPad_, smallFontHandle_);
}

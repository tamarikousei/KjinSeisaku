#include "Application.h"
#include <DxLib.h>
#include <memory>

#include "Game.h"
#include "Input.h"
#include "ImageManager.h"
#include "Scene/SceneController.h"
#include "Scene/TitleScene.h"

namespace
{
	constexpr LONGLONG kFrameTime = 16667;	// 1フレーム（μ秒）。60fps 固定（学習の時間計算が前提にしている）
}

Application& Application::GetInstance()
{
	static Application instance;	// 1つだけ
	return instance;
}

Application::Application() :
	requestExit_(false),
	wsize_{ Game::kScreenWidth, Game::kScreenHeight }
{
}

bool Application::Init()
{
	ChangeWindowMode(true);
	SetGraphMode(wsize_.w, wsize_.h, Game::kColorDepth);
	SetMainWindowText(L"癖読みシューター");

	if (DxLib_Init() == -1)
	{
		return false;
	}
	SetDrawScreen(DX_SCREEN_BACK);

	// ドットフォント：このアプリの中だけで使えるように登録して、標準のフォントにする
	if (AddFontResourceExW(Game::kFontPath, FR_PRIVATE, nullptr) > 0)
	{
		ChangeFont(Game::kFontName);
	}
	return true;
}

void Application::Run()
{
	Input input;
	SceneController controller;

	controller.ChangeScene(std::make_shared<TitleScene>(controller));	// 最初はタイトル

	// メインループ
	while (ProcessMessage() != -1 && !requestExit_)
	{
		LONGLONG start = GetNowHiPerformanceCount();

		input.Update();
		ClearDrawScreen();
		controller.Update(input);
		controller.Draw();
		ScreenFlip();

		if (CheckHitKey(KEY_INPUT_ESCAPE)) break;	// Esc で終了

		// 1/60 秒たつまで待つ
		while (GetNowHiPerformanceCount() - start < kFrameTime)
		{
		}
	}
}

void Application::Terminate()
{
	ImageManager::GetInstance().ReleaseAll();	// DxLib_End より先に
	DxLib_End();
	RemoveFontResourceExW(Game::kFontPath, FR_PRIVATE, nullptr);	// 登録したフォントを外す
}

const Size& Application::GetWindowSize() const
{
	return wsize_;
}

void Application::RequestExit()
{
	requestExit_ = true;
}

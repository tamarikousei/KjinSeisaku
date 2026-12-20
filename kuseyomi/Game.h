#pragma once

namespace Game
{
	// 画面
	constexpr int kScreenWidth = 1280;
	constexpr int kScreenHeight = 720;
	constexpr int kColorDepth = 32;

	// キャラの描く倍率（変えたら当たり判定の大きさも合わせる）
	constexpr double kCharaScale = 2.0;

	// フォント（date/Font/DotGothic16-Regular.ttf を起動時に読み込む。OFL）
	constexpr const wchar_t* kFontPath = L"date/Font/DotGothic16-Regular.ttf";
	constexpr const wchar_t* kFontName = L"DotGothic16";
}
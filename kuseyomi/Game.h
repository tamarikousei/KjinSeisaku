#pragma once

namespace Game
{
	// 画面情報
	constexpr int kScreenWidth = 1280;
	constexpr int kScreenHeight = 720;
	constexpr int kColorDepth = 32;

	// キャラ（自機・敵）の絵を何倍で描くか。1.5 は小さすぎ、3.0・2.5 は大きすぎたので 2.0 にした
	// ※ ここを変えたら、当たり判定の大きさ（Player.cpp の kSize、敵のコンストラクタの大きさ）も合わせて変える
	constexpr double kCharaScale = 2.0;
}
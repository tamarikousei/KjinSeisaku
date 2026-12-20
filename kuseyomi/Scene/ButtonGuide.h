#pragma once
#include <string>
#include <vector>

// 画面の右下に出す「Ⓐ やり直す　Ⓑ タイトルへ」のようなボタン案内
// パッドなら丸いボタン、キーボードならキーの形で描く（データを持たないので static）
class ButtonGuide
{
public:
	struct Item
	{
		std::string action;		// "ok" / "back" / "pause"（Input の名前）
		std::wstring label;		// 「やり直す」など
	};

	// rightX：右端 / y：上端 / alpha：0〜255（出てくる演出用）
	static void Draw(int rightX, int y, const std::vector<Item>& items, bool isPad, int fontHandle, int alpha = 255);

private:
	static std::wstring GetButtonName(const std::string& action, bool isPad);
	static int DrawButton(int x, int y, const std::wstring& name, bool isPad, int fontHandle);	// 描いた幅を返す
	static int GetButtonWidth(const std::wstring& name, bool isPad, int fontHandle);
};

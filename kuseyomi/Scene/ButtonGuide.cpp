#include <DxLib.h>
#include "ButtonGuide.h"

namespace
{
	constexpr int kItemGap = 28;		// 項目と項目のすき間
	constexpr int kLabelGap = 8;		// ボタンと文字のすき間
	constexpr int kKeyPadX = 6;			// キーの形の左右の余白
	constexpr int kButtonH = 22;		// ボタンの高さ

	unsigned int Light() { return GetColor(203, 219, 252); }
	unsigned int Dark() { return GetColor(34, 32, 52); }
}

std::wstring ButtonGuide::GetButtonName(const std::string& action, bool isPad)
{
	// Input.cpp の割り当てと合わせる
	if (isPad)
	{
		if (action == "ok") return L"A";
		if (action == "back") return L"B";
		if (action == "pause") return L"START";
	}
	else
	{
		if (action == "ok") return L"Enter";
		if (action == "back") return L"BackSpace";
		if (action == "pause") return L"P";
	}
	return L"?";
}

int ButtonGuide::GetButtonWidth(const std::wstring& name, bool isPad, int fontHandle)
{
	int textW = GetDrawStringWidthToHandle(name.c_str(), static_cast<int>(name.size()), fontHandle);
	if (isPad && name.size() == 1) return kButtonH;	// 1文字のボタンは丸
	return textW + kKeyPadX * 2;
}

int ButtonGuide::DrawButton(int x, int y, const std::wstring& name, bool isPad, int fontHandle)
{
	int w = GetButtonWidth(name, isPad, fontHandle);
	int textW = GetDrawStringWidthToHandle(name.c_str(), static_cast<int>(name.size()), fontHandle);
	int fontH = GetFontSizeToHandle(fontHandle);
	int textX = x + (w - textW) / 2;
	int textY = y + (kButtonH - fontH) / 2;

	if (isPad && name.size() == 1)
	{
		// パッド：明るい丸に暗い文字
		float r = kButtonH / 2.0f;
		DrawCircleAA(x + r, y + r, r, 24, Light(), true);
	}
	else
	{
		// キーボード：角を欠いたキーの形
		DrawBox(x + 1, y, x + w - 1, y + kButtonH, Light(), true);
		DrawBox(x, y + 1, x + w, y + kButtonH - 1, Light(), true);
	}
	DrawStringToHandle(textX, textY, name.c_str(), Dark(), fontHandle);
	return w;
}

void ButtonGuide::Draw(int rightX, int y, const std::vector<Item>& items, bool isPad, int fontHandle, int alpha)
{
	// 右そろえにするので、先に全体の幅を出す
	int totalW = 0;
	for (size_t i = 0; i < items.size(); i++)
	{
		std::wstring name = GetButtonName(items[i].action, isPad);
		int labelW = GetDrawStringWidthToHandle(items[i].label.c_str(), static_cast<int>(items[i].label.size()), fontHandle);
		totalW += GetButtonWidth(name, isPad, fontHandle) + kLabelGap + labelW;
		if (i + 1 < items.size()) totalW += kItemGap;
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	int x = rightX - totalW;
	int fontH = GetFontSizeToHandle(fontHandle);
	for (const Item& item : items)
	{
		x += DrawButton(x, y, GetButtonName(item.action, isPad), isPad, fontHandle) + kLabelGap;
		DrawStringToHandle(x, y + (kButtonH - fontH) / 2, item.label.c_str(), Light(), fontHandle);
		x += GetDrawStringWidthToHandle(item.label.c_str(), static_cast<int>(item.label.size()), fontHandle) + kItemGap;
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

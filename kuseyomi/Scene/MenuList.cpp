#include <DxLib.h>
#include "MenuList.h"
#include "../Input.h"
#include "../Game.h"

namespace
{
	constexpr int kLineGap = 18;		// 行と行のすき間
	constexpr int kHitPadX = 40;		// マウスの当たりを左右に広げる
	constexpr int kMarkGap = 28;		// 文字から「＞＜」まで
	constexpr int kBlinkInterval = 20;	// 選んでいる印の点滅

	unsigned int SelectColor() { return GetColor(255, 214, 90); }	// 選んでいる（黄）
	unsigned int NormalColor() { return GetColor(120, 140, 170); }	// 選んでいない
}

MenuList::MenuList(const std::vector<std::wstring>& items, int centerX, int topY, int fontSize) :
	items_(items),
	centerX_(centerX),
	topY_(topY),
	fontHandle_(CreateFontToHandle(Game::kFontName, fontSize, 2, DX_FONTTYPE_NORMAL)),
	lineH_(fontSize + kLineGap),
	selected_(0),
	lastMouseX_(0),
	lastMouseY_(0),
	isMouseReady_(false)
{
}

MenuList::~MenuList()
{
	DeleteFontToHandle(fontHandle_);
}

void MenuList::SetSelected(int index)
{
	if (index < 0 || index >= static_cast<int>(items_.size())) return;
	selected_ = index;
}

bool MenuList::GetItemRect(int index, int& left, int& top, int& right, int& bottom) const
{
	if (index < 0 || index >= static_cast<int>(items_.size())) return false;
	const std::wstring& text = items_[index];
	int textW = GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), fontHandle_);
	left = centerX_ - textW / 2 - kHitPadX;
	right = centerX_ + textW / 2 + kHitPadX;
	top = topY_ + index * lineH_;
	bottom = top + lineH_ - kLineGap / 2;
	return true;
}

int MenuList::Update(const Input& input)
{
	int num = static_cast<int>(items_.size());

	// 上下で選ぶ（はしまで行ったら反対へ回る）
	if (input.IsTriggered("up"))
	{
		selected_ = (selected_ + num - 1) % num;
	}
	if (input.IsTriggered("down"))
	{
		selected_ = (selected_ + 1) % num;
	}

	// マウスが動いたら、乗っている項目を選ぶ
	int mouseX, mouseY;
	GetMousePoint(&mouseX, &mouseY);
	bool isMouseMoved = isMouseReady_ && (mouseX != lastMouseX_ || mouseY != lastMouseY_);
	isMouseReady_ = true;	// 最初の1回は場所を覚えるだけ
	lastMouseX_ = mouseX;
	lastMouseY_ = mouseY;
	int hoverIndex = -1;
	for (int i = 0; i < num; i++)
	{
		int left, top, right, bottom;
		GetItemRect(i, left, top, right, bottom);
		if (mouseX >= left && mouseX < right && mouseY >= top && mouseY < bottom)
		{
			hoverIndex = i;
			break;
		}
	}
	if (isMouseMoved && hoverIndex >= 0)
	{
		selected_ = hoverIndex;
	}

	// 決定（Enter・Space・A・左クリック）。クリックは項目の上のときだけ
	if (input.IsTriggered("ok"))
	{
		bool isClick = (GetMouseInput() & MOUSE_INPUT_LEFT) != 0;
		if (isClick && hoverIndex < 0) return -1;	// 何もないところのクリックは無視
		if (isClick) selected_ = hoverIndex;
		return selected_;
	}
	return -1;
}

void MenuList::Draw(int frame) const
{
	for (int i = 0; i < static_cast<int>(items_.size()); i++)
	{
		const std::wstring& text = items_[i];
		int textW = GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), fontHandle_);
		int x = centerX_ - textW / 2;
		int y = topY_ + i * lineH_;
		bool isSelected = (i == selected_);

		DrawStringToHandle(x, y, text.c_str(), isSelected ? SelectColor() : NormalColor(), fontHandle_);

		// 選んでいる項目は「＞ ＜」ではさむ（照準のように点滅）
		if (isSelected && (frame / kBlinkInterval) % 2 == 0)
		{
			int markW = GetDrawStringWidthToHandle(L">", 1, fontHandle_);
			DrawStringToHandle(x - kMarkGap - markW, y, L">", SelectColor(), fontHandle_);
			DrawStringToHandle(x + textW + kMarkGap, y, L"<", SelectColor(), fontHandle_);
		}
	}
}

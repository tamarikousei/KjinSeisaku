#pragma once
#include <string>
#include <vector>

class Input;

// たての並びのメニュー（タイトル・ポーズ・リザルトで使い回す）
// 上下キー／十字キーで選ぶ・マウスを乗せて選ぶ・決定で決める
class MenuList
{
public:
	// centerX：真ん中の x / topY：1つ目の上 / fontSize：文字の大きさ
	MenuList(const std::vector<std::wstring>& items, int centerX, int topY, int fontSize);
	~MenuList();

	// 決定した番号を返す（決めていなければ -1）
	int Update(const Input& input);
	void Draw(int frame) const;	// frame：点滅用

	int GetSelected() const { return selected_; }
	void SetSelected(int index);

private:
	bool GetItemRect(int index, int& left, int& top, int& right, int& bottom) const;

	std::vector<std::wstring> items_;
	int centerX_;
	int topY_;
	int fontHandle_;
	int lineH_;			// 1行の高さ
	int selected_;
	int lastMouseX_;	// マウスが動いたときだけ選び直す（キーと取り合わないように）
	int lastMouseY_;
	bool isMouseReady_;	// 最初の Update でマウスの場所を覚えたか（出た瞬間に選ばれないように）
};

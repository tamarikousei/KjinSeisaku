#pragma once
#include <map>
#include <string>
#include <vector>

// 画像の読み込みと片付け（同じ画像は1回だけ読む）。1つだけ（Singleton）
class ImageManager
{
private:
	ImageManager() = default;
	ImageManager(const ImageManager&) = delete;				// コピー禁止
	void operator=(const ImageManager&) = delete;			// 代入禁止

	std::map<std::wstring, int> handles_;					// パス → ハンドル
	std::map<std::wstring, std::vector<int>> divHandles_;	// パス → コマのハンドル

public:
	static ImageManager& GetInstance();

	int Load(const std::wstring& path);	// LoadGraph の代わり（失敗は -1）

	// LoadDivGraph の代わり（失敗は false、outHandles は -1）
	bool LoadDiv(const std::wstring& path, int allNum, int xNum, int yNum, int w, int h, int* outHandles);

	void ReleaseAll();	// DxLib_End の前に1回
};

#include "ImageManager.h"
#include <DxLib.h>

ImageManager& ImageManager::GetInstance()
{
	static ImageManager instance;	// 1つだけ
	return instance;
}

int ImageManager::Load(const std::wstring& path)
{
	// 読み込み済みなら同じハンドルを返す
	if (handles_.contains(path))
	{
		return handles_.at(path);
	}

	int handle = LoadGraph(path.c_str());
	if (handle == -1)
	{
		// 失敗は覚えない（直して再実行できるように）
		printfDx(L"画像の読み込みに失敗: %s\n", path.c_str());
		return -1;
	}
	handles_[path] = handle;
	return handle;
}

bool ImageManager::LoadDiv(const std::wstring& path, int allNum, int xNum, int yNum, int w, int h, int* outHandles)
{
	// 初回だけ読む
	if (!divHandles_.contains(path))
	{
		std::vector<int> list(allNum, -1);
		if (LoadDivGraph(path.c_str(), allNum, xNum, yNum, w, h, list.data()) == -1)
		{
			printfDx(L"画像の読み込みに失敗: %s\n", path.c_str());
			for (int i = 0; i < allNum; ++i) outHandles[i] = -1;
			return false;
		}
		divHandles_[path] = list;
	}

	// 呼んだ側の配列に写す
	const std::vector<int>& list = divHandles_.at(path);
	for (int i = 0; i < allNum && i < static_cast<int>(list.size()); ++i)
	{
		outHandles[i] = list[i];
	}
	return true;
}

void ImageManager::ReleaseAll()
{
	for (const auto& row : handles_)
	{
		DeleteGraph(row.second);	// first：パス、second：ハンドル
	}
	for (const auto& row : divHandles_)
	{
		for (int handle : row.second)
		{
			DeleteGraph(handle);
		}
	}
	handles_.clear();
	divHandles_.clear();
}

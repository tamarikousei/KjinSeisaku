#include "LearnMap.h"
#include "DxLib.h"
#include "../Random.h"

bool LearnMap::PickTargetPos(float& outX, float& outY) const
{
	float total = 0.0f;
	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			total += count_[row][col]*count_[row][col];	// 2乗で重み付け
		}
	}
	if (total <= 0.0f) return false;	// 記録なし

	// くじ引き
	float r = Random::Float(0.0f, total);
	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			r -= count_[row][col]*count_[row][col];
			if (r < 0.0f)
			{
				// マスの真ん中
				outX = col * kCellSize + kCellSize / 2.0f;
				outY = row * kCellSize + kCellSize / 2.0f;
				return true;
			}
		}
	}

	// 小数の誤差で外れたときは一番多いマス
	return GetHottestPos(outX, outY);
}

LearnMap::LearnMap()
{
	Init();
}

void LearnMap::Init()
{
	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			count_[row][col] = 0.0f;
		}
	}
}

void LearnMap::Record(float x, float y)
{
	int col = static_cast<int>(x / kCellSize);
	int row = static_cast<int>(y / kCellSize);

	// 画面外は数えない
	if (col < 0 || col >= kCols) return;
	if (row < 0 || row >= kRows) return;

	count_[row][col] += 1.0f;
}

bool LearnMap::GetHottestPos(float& outX, float& outY) const
{
	float maxCount = 0.0f;
	int maxRow = -1;	// -1 = 未発見
	int maxCol = -1;

	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			if (count_[row][col] > maxCount)
			{
				maxCount = count_[row][col];
				maxRow = row;
				maxCol = col;
			}
		}
	}

	if (maxRow < 0) return false;	// 記録なし

	// マスの真ん中
	outX = maxCol * kCellSize + kCellSize / 2.0f;
	outY = maxRow * kCellSize + kCellSize / 2.0f;
	return true;
}

void LearnMap::DrawDebug() const
{
	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			int x = col * kCellSize;
			int y = row * kCellSize;

			// 回数 → 濃さ（0〜1）
			float rate = count_[row][col] / kFullColorCount;
			if (rate > 1.0f) rate = 1.0f;

			// 半透明のオレンジ
			int alpha = static_cast<int>(rate * kMaxAlpha);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
			DrawBox(x, y, x + kCellSize, y + kCellSize, GetColor(255, 140, 0), true);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);		// 必ず戻す

			// マスの枠
			DrawBox(x, y, x + kCellSize, y + kCellSize, GetColor(40, 50, 80), false);
		}
	}
}

void LearnMap::WaveEndDecay()
{
	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			count_[row][col] *= kWaveEndRate;
		}
	}
}

void LearnMap::Decay()
{
	for (int row = 0; row < kRows; row++)
	{
		for (int col = 0; col < kCols; col++)
		{
			count_[row][col] *= kDecayRate;
		}
	}
}

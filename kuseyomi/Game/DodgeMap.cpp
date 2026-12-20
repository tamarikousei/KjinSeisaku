#include "DodgeMap.h"
#include <DxLib.h>
#include <cmath>
#include "../Random.h"

namespace
{
	constexpr float kStopDist = 4.0f;	// 0.1秒でこれ未満なら「止まる」
}

DodgeMap::DodgeMap()
{
	Init();
}

void DodgeMap::Init()
{
	for (int i = 0; i < kDirNum; i++)
	{
		count_[i] = 0.0f;
	}
}

void DodgeMap::Record(float moveX, float moveY)
{
	count_[ToIndex(moveX, moveY)] += 1.0f;
}

void DodgeMap::Decay()
{
	for (int i = 0; i < kDirNum; i++)
	{
		count_[i] *= kDecayRate;
	}
}

bool DodgeMap::PickDir(float &outX, float &outY) const
{
	float total = 0.0f;
	for (int i = 0; i < kDirNum; i++)
	{
		total += count_[i]*count_[i];	// 2乗で重み付け
	}
	if (total <= 0.0f) return false;	// 記録なし

	// くじ引き
	float r = Random::Float(0.0f, total);
	int picked = kStopIndex;
	for (int i = 0; i < kDirNum; i++)
	{
		r -= count_[i]*count_[i];
		if (r < 0.0f)
		{
			picked = i;
			break;
		}
	}
	if (picked == kStopIndex)
	{
		outX = 0.0f;	// 止まる
		outY = 0.0f;
	}
	else
	{
		float angle = picked * (DX_PI_F / 4.0f);	// 45度ずつ
		outX = cosf(angle);
		outY = sinf(angle);
	}
	return true;
}

int DodgeMap::PickTopDirs(int maxNum, float outX[], float outY[]) const
{
	bool isUsed[kDirNum] = {};
	isUsed[kStopIndex] = true;	// 止まるは「今いる場所」の弾で狙うので入れない
	int found = 0;

	// まだ選んでいない中で一番多い向きを、1つずつ選ぶ
	while (found < maxNum)
	{
		float bestCount = kTopDirMin;
		int bestIndex = -1;
		for (int i = 0; i < kDirNum; i++)
		{
			if (isUsed[i]) continue;
			if (count_[i] >= bestCount)
			{
				bestCount = count_[i];
				bestIndex = i;
			}
		}
		if (bestIndex < 0) break;	// もう候補がない

		isUsed[bestIndex] = true;
		float angle = bestIndex * (DX_PI_F / 4.0f);	// 45度ずつ
		outX[found] = cosf(angle);
		outY[found] = sinf(angle);
		found++;
	}
	return found;
}

int DodgeMap::ToIndex(float moveX, float moveY)
{
	// ほぼ動いていなければ「止まる」
	if (moveX * moveX + moveY * moveY < kStopDist * kStopDist) return kStopIndex;

	float angle = atan2f(moveY, moveX);	// -π〜π

	int index = static_cast<int>(roundf(angle / (DX_PI_F / 4.0f)));	// -4〜4

	return (index + 8) % 8;	// 0〜7 に直す
}

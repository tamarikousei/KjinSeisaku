#include "DodgeMap.h"
#include <DxLib.h>
#include <cmath>
#include "../Random.h"

namespace
{
	//0.1秒でこれより動いていなければ[止まる]とみなす
	constexpr float kStopDist = 4.0f;	// 0.1秒で4px以上動いたら止まっていないとみなす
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
	count_[ToIndex(moveX, moveY)] += 1.0f; // 向きの番号を求めて、その向きのカウント数に +1 する
}

void DodgeMap::Decay()
{
	for (int i = 0; i < kDirNum; i++)
	{
		count_[i] *= kDecayRate;	// 少しずつ減らす（時間経過で薄くする）
	}
}

bool DodgeMap::PickDir(float &outX, float &outY) const
{
	float total = 0.0f;
	for (int i = 0; i < kDirNum; i++)
	{
		total += count_[i]*count_[i];	// 回数が多いほど選ばれやすくするため、2乗して重みをつける
	}
	if (total <= 0.0f) return false;	// まだ何も記録されていない（合計が0）falseを変えす

	// 0〜合計の範囲で乱数を作る
	float r = Random::Float(0.0f, total);
	int picked = kStopIndex;	// くじで選ばれた向きの番号（初期値は止まる）
	for (int i = 0; i < kDirNum; i++)
	{
		r -= count_[i]*count_[i];	// 乱数を減らしていく
		if (r < 0.0f)	// 0 より小さくなったら、その向きが当たり（回数0の向きは r が変わらないので、絶対に当たらない）
		{
			picked = i;
			break;
		}
	}
	// 止まるなら、向きなし（0, 0）を返す
	if (picked == kStopIndex)
	{
		outX = 0.0f;
		outY = 0.0f;
	}
	else
	{
		// picked の番号（0〜7）から、向きの単位ベクトルを求める
		float angle = picked * (DX_PI_F / 4.0f);	// 45度ずつの角度に変換
		outX = cosf(angle);
		outY = sinf(angle);
	}
	return true;	// まだ何も記録されていない（合計が0）なら false を返す
}

int DodgeMap::ToIndex(float moveX, float moveY)
{
	// ほとんど動いていなければ「止まる」
	// (長さの2乗同士で比べると平方根を計算しなくて済むので速い)
	if (moveX * moveX + moveY * moveY < kStopDist * kStopDist) return kStopIndex;

	// 動いた向きの角度
	float angle = atan2f(moveY, moveX);	// -π〜π
	
	// 角度を 45度（π/4）ずつに分けて、一番近い番号（-4〜4）にする
	int index = static_cast<int>(roundf(angle / (DX_PI_F / 4.0f)));

	// マイナスの番号を0～7に直す
	return (index + 8) % 8;
}

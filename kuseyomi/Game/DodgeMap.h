#pragma once

// 弾が近いときに自機がどっちへ動いたかの記録
// 0:右 1:右下 2:下 3:左下 4:左 5:左上 6:上 7:右上 8:止まる
class DodgeMap
{
public:
	static constexpr int kDirNum = 9;	// 8方向 ＋ 止まる
	static constexpr int kStopIndex = 8;	// 止まる
	static constexpr float kDecayRate = 0.9986f;	// 毎フレームの減衰（約8秒で半分）

	DodgeMap();

	void Init();
	void Record(float moveX, float moveY);	// 動いた向きに +1
	void Decay();	// 少し薄くする

	// くじ引きで向きを選ぶ（記録なしなら false）
	bool PickDir(float& outX, float& outY) const;

	float GetCount(int Index) const { return count_[Index]; }

private:
	float count_[kDirNum];	// 向きごとの回数

	static int ToIndex(float moveX, float moveY);	// 動いた量 → 向きの番号
};

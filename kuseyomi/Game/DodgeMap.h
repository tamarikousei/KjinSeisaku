#pragma once

// 弾が近いときに自機がどっちへ動いたかの記録
// 0:右 1:右下 2:下 3:左下 4:左 5:左上 6:上 7:右上 8:止まる
class DodgeMap
{
public:
	static constexpr int kDirNum = 9;	// 8方向 ＋ 止まる
	static constexpr int kStopIndex = 8;	// 止まる
	static constexpr float kDecayRate = 0.9986f;	// 毎フレームの減衰（約8秒で半分）
	static constexpr float kTopDirMin = 1.0f;		// PickTopDirs：これ未満の回数の向きは選ばない

	DodgeMap();

	void Init();
	void Record(float moveX, float moveY);	// 動いた向きに +1
	void Decay();	// 少し薄くする

	// くじ引きで向きを選ぶ（記録なしなら false）
	bool PickDir(float& outX, float& outY) const;

	// よくよける向きを、多い順に maxNum 個まで（「止まる」は入れない）。見つかった数を返す
	int PickTopDirs(int maxNum, float outX[], float outY[]) const;

	float GetCount(int Index) const { return count_[Index]; }

private:
	float count_[kDirNum];	// 向きごとの回数

	static int ToIndex(float moveX, float moveY);	// 動いた量 → 向きの番号
};

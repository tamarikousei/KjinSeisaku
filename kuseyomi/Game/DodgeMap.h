#pragma once

// プレイヤーが「弾が近いときに、どっちへ動いたか」を覚えておくクラス
// 向きは 8方向 ＋ 止まる の9種類（0:右 1:右下 2:下 3:左下 4:左 5:左上 6:上 7:右上 8:止まる）
class DodgeMap
{
public:
	static constexpr int kDirNum = 9;	// 向きの種類の数（8方向 ＋ 止まる）
	static constexpr int kStopIndex = 8;	// 停止の番号（配列の最後）
	static constexpr float kDecayRate = 0.9986f;	// 毎フレーム薄くする割合（LearnMap と同じ。約8秒で半分）

	DodgeMap();

	void Init();	// 記録を全部0に戻す
	void Record(float moveX, float moveY);	// 動いた量から向きを決めて、その向きに +1 する
	void Decay();	// カウント数を少し減らす（時間経過で薄くする）

	// くじ引きで向きを一つ選び、その向きをoutX とoutYに入れる
	// まだ何も記録されていない（合計が0）なら false を返す
	bool PickDir(float& outX, float& outY) const;

	float GetCount(int Index) const { return count_[Index]; }	// 指定した方向のカウント数を返す

private:
	float count_[kDirNum];	// 向きごとのカウント数（最後の 8番が「止まる」）

	static int ToIndex(float moveX, float moveY);	// 動いた量 → 向きの番号（0〜8）
};

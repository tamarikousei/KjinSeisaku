#pragma once
#include "../Game.h"

// 自機がどのマスに何回いたかの記録
class LearnMap
{
public:
	static constexpr int kCellSize = 80;	// 1マス(px)
	static constexpr int kCols = Game::kScreenWidth / kCellSize;	// 16
	static constexpr int kRows = Game::kScreenHeight / kCellSize;	// 9

	static constexpr float kFullColorCount = 15.0f;	// 一番濃くなる回数
	static constexpr float kDecayRate = 0.9986f;	// 毎フレームの減衰
	static constexpr float kWaveEndRate = 0.8f;	// ウェーブ終了時の減衰
	static constexpr int kMaxAlpha = 180;			// 一番濃いときの不透明度

	LearnMap();

	void Init();
	void Record(float x, float y);	// そのマスに +1
	void DrawDebug() const;
	void WaveEndDecay();
	void Decay();

	// 一番多いマスの真ん中（記録なしなら false）
	bool GetHottestPos(float& outX, float& outY) const;

	// くじ引きでマスを選ぶ（多いほど選ばれやすい。記録なしなら false）
	bool PickTargetPos(float& outX, float& outY) const;

	float GetCount(int row, int col) const { return count_[row][col]; }

private:
	float count_[kRows][kCols];	// [縦][横]
};

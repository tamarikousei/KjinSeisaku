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
	static constexpr float kHotCellMin = 1.0f;		// PickHotCells：これ未満の回数のマスは選ばない
	static constexpr float kPickRadius = 240.0f;   // 自機からこの距離の中のマスだけくじに入れる

	LearnMap();

	void Init();
	void Record(float x, float y);	// そのマスに +1
	void DrawDebug() const;
	void WaveEndDecay();
	void Decay();

	// 一番多いマスの真ん中（記録なしなら false）
	bool GetHottestPos(float& outX, float& outY) const;

	// くじ引きでマスを選ぶ（多いほど選ばれやすい。記録なしなら false）
	bool PickTargetPos(float centerX, float centerY, float& outX, float& outY) const;

	// 自機のまわりで回数が多いマスを、多い順に maxNum 個まで選ぶ（outX, outY はマスの左上）
	// 見つかった数を返す
	int PickHotCells(float centerX, float centerY, int maxNum, float outX[], float outY[]) const;

	float GetCount(int row, int col) const { return count_[row][col]; }

private:
	// くじの重み
	float GetWeight(int row, int col, float centerX, float centerY) const;

	float count_[kRows][kCols];	// [縦][横]
};

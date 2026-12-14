#pragma once

class EnemyManager;

// ウェーブの流れの中で、このフレームに起きたこと
// WaveManager::Update が返す。GameScene はこれを見て、学習を薄くしたり、解析画面を出したりする
enum class WaveEvent
{
	None,		// 何も起きていない
	NextWave,	// 区画の中で、次のウェーブへ進んだ
	BossAppear,	// 区画の最後のウェーブが終わって、ボスが出た
	NextArea,	// ボスを倒して、次の区画へ進んだ
	AllClear,	// 最後の区画のボスを倒した（クリア）
};

// ウェーブと区画の流れをまとめたクラス（前は GameScene の NormalUpdate の中にあった）
// ・区画ごとのウェーブの表（kWaveTable）を持つ
// ・「時間切れ」か「倒す数に届いた」で出現を止め、敵が0体になったら次へ進める
// ・区画の最後のウェーブのあとにボスを出す
// ・「WAVE 1/2」の表示と、ボスの HP バー・「WARNING」を描く
class WaveManager
{
public:
	static constexpr int kAreaMax = 5;		// 区画の数
	static constexpr int kWavePerArea = 2;	// 1つの区画の中のウェーブの数

	WaveManager();

	void Init(EnemyManager& enemyManager);	// 最初のウェーブのデータを、敵の管理役に渡す
	WaveEvent Update(EnemyManager& enemyManager);	// 毎フレーム呼ぶ。このフレームに起きたことを返す
	void Draw(EnemyManager& enemyManager) const;	// 「WAVE 1/2」と、ボスの番ならボスの HP バー・「WARNING」

	int GetArea() const { return area_; }	// 今何区画目か（1 から）
	int GetWave() const { return wave_; }	// 区画の中で何ウェーブ目か（1 から）
	int GetWaveLeftFrame() const;			// 出現が止まるまでの残りフレーム数（0 より小さくはならない）
	int GetWaveKill(const EnemyManager& enemyManager) const;	// このウェーブで倒した数
	int GetKillTarget() const;				// このウェーブで倒す数（表の値）

private:
	void StartWave(EnemyManager& enemyManager);	// 今の区画・ウェーブを始める（時間と倒した数を数え直して、表のデータを渡す）
	void DrawBoss(EnemyManager& enemyManager) const;	// ボスの HP バーと「WARNING」

	int area_;			// 今何区画目か
	int wave_;			// 今何ウェーブ目か
	int waveFrame_;		// 今のウェーブが始まってからのフレーム数
	int waveStartKill_;	// ウェーブが始まったときの「倒した数の合計」（引き算に使う）
	bool isBossWave_;	// ボスの番か（区画の最後のウェーブが終わったら true）
	int bossFrame_;		// ボスが出てからのフレーム数（「WARNING」の表示に使う）
};

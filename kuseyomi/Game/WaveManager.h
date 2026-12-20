#pragma once

class EnemyManager;

// そのフレームに起きたこと（GameScene が見る）
enum class WaveEvent
{
	None,
	NextWave,	// 次のウェーブへ
	BossAppear,	// ボス出現
	NextArea,	// ボスを倒して次の区画へ
	AllClear,	// クリア
};

// ウェーブと区画の流れ（区画の表・ボス出現・区画と WAVE のバナー・ボスの HP バー）
class WaveManager
{
public:
	static constexpr int kAreaMax = 5;		// 区画の数
	static constexpr int kWavePerArea = 2;	// 区画ごとのウェーブ数

	WaveManager();

	// startArea：リトライのときの区画（0 ならふつうに始める）
	void Init(EnemyManager& enemyManager, int startArea = 0);

	static const wchar_t* GetAreaName(int area);	// 区画の名前（1 から）
	WaveEvent Update(EnemyManager& enemyManager);
	void Draw(EnemyManager& enemyManager) const;

	int GetArea() const { return area_; }	// 1 から
	int GetWave() const { return wave_; }	// 1 から
	int GetWaveLeftFrame() const;			// 出現停止までの残り
	int GetWaveKill(const EnemyManager& enemyManager) const;	// このウェーブで倒した数
	int GetKillTarget() const;				// 倒す数

private:
	void StartWave(EnemyManager& enemyManager);
	void DrawBoss(EnemyManager& enemyManager) const;

	int area_;
	int wave_;
	int waveFrame_;		// ウェーブ開始からのフレーム数
	int waveStartKill_;	// 開始時の倒した数の合計
	bool isBossWave_;	// ボスの番か
	int bossFrame_;		// ボス出現からのフレーム数
};

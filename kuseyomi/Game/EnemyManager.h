#pragma once
#include <list>
#include <memory>
#include "WaveData.h"

class Enemy;
class LearnMap;
enum class BossType;

// 敵の出現・更新・描画・削除をまとめて管理
class EnemyManager
{
public:
	using Enemies_t = std::list<std::shared_ptr<Enemy>>;

	EnemyManager();

	void Update();
	void Draw() const;

	Enemies_t& GetEnemies();
	int GetKillCount() const;			// 倒した数

	void SetSpawnEnabled(bool enabled);	// 出現の ON/OFF
	int GetEnemyCount() const;			// 今いる数（やられ中もふくむ）
	void SetWaveData(const WaveData& data);
	void SetLearnMap(const LearnMap* learnMap);	// 設置型の出現位置に使う
	void SpawnBoss(BossType type);

private:
	void Spawn();
	bool SpawnTurret();	// 失敗したら false
	int CountStationary() const;

	Enemies_t enemies_;
	int spawnTimer_;	// 次の出現まで
	int killCount_;
	bool isSpawnEnabled_;
	WaveData waveData_;		// 今のウェーブ
	const LearnMap* learnMap_;	// 見るだけ（nullptr なら設置型なし）
};

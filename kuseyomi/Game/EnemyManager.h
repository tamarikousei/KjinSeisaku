#pragma once
#include <list>
#include <memory>
#include "WaveData.h"	// WaveData を使うため（同じ Game フォルダの中）

class Enemy;
class LearnMap;
enum class BossType;	// 中身は EnemyBoss.h（ここでは名前だけ知っていればいい）

// 敵をまとめて管理するクラス
// ・一定時間ごとに敵を出す（出現）
// ・全部の敵を動かす・描く
// ・やられた敵をリストから消して、倒した数を数える
class EnemyManager
{
public:
	// 敵のリストの型。長いので名前を付けておく
	using Enemies_t = std::list<std::shared_ptr<Enemy>>;

	EnemyManager();

	void Update();
	void Draw() const;

	Enemies_t& GetEnemies();			// 全部の敵（当たり判定・射撃に使う）
	int GetKillCount() const;			// 倒した数

	void SetSpawnEnabled(bool enabled);	// 敵を出すか出さないかを切り替える（true＝出す）
	int GetEnemyCount() const;			// 今いる敵の数（やられ中の敵もふくむ）
	void SetWaveData(const WaveData& data);	// 今のウェーブのデータを受け取る（ウェーブが始まるときに呼ぶ）
	void SetLearnMap(const LearnMap* learnMap);	// 場所の学習を受け取る（設置型を「よくいるマス」に出すのに使う）
	void SpawnBoss(BossType type); // type のボスを1体だす

private:
	void Spawn();	// 敵を1体出す
	bool SpawnTurret();	// 設置型を「よくいるマス」に出す（出せなかったら false）
	int CountStationary() const;	// 今いる設置型の数

	Enemies_t enemies_;	// 今いる敵のリスト
	int spawnTimer_;	// 次の出現までのフレーム数
	int killCount_;		// 倒した数
	bool isSpawnEnabled_;	// 敵を出してもいいか（false なら Spawn しない）
	WaveData waveData_;		// 今のウェーブのデータ（最大数・狙撃の確率・倒す数）
	const LearnMap* learnMap_;	// 場所の学習（GameScene が持っているものを見るだけ。nullptr なら設置型は出さない）
};

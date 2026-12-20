#include "EnemyManager.h"
#include "Enemy.h"
#include "EnemySniper.h"
#include "EnemyNormal.h"
#include "EnemyDodge.h"
#include "EnemyTurret.h"
#include "EnemyBoss.h"
#include "LearnMap.h"
#include "../Random.h"
#include "../Game.h"

namespace
{
	constexpr int kFirstSpawnFrame = 30;	// 最初の出現まで（0.5秒）
	constexpr int kSpawnInterval = 120;		// 出現の間隔（2秒）

	// 出現範囲（画面の上の方）
	constexpr float kSpawnTop = 40.0f;
	constexpr float kSpawnBottom = 240.0f;
	constexpr int kSpawnMargin = 60;		// 左右の端からの距離

	constexpr int kStationaryMax = 1;		// 設置型の同時最大数
}

EnemyManager::EnemyManager() :
	spawnTimer_(kFirstSpawnFrame),
	killCount_(0),
	isSpawnEnabled_(true),
	waveData_{ 5, 3, 0, 0, 0 },	// 仮の値（WAVE 1 と同じ）
	learnMap_(nullptr)			// 未設定なら設置型は出さない
{
}

void EnemyManager::Update()
{
	// ① 出現
	if (--spawnTimer_ <= 0)
	{
		if (isSpawnEnabled_ && static_cast<int>(enemies_.size()) < waveData_.maxEnemies)
		{
			Spawn();
		}
		spawnTimer_ = kSpawnInterval;
	}

	// ② 動かす
	for (auto& enemy : enemies_)
	{
		if (enemy->IsDying())
		{
			enemy->UpdateDying();	// やられ中は動かない
		}
		else
		{
			enemy->TickShotTimer();
			enemy->Update();
		}
		enemy->UpdateAnim();
	}

	// ③ やられた敵を消す（消した数 ＝ 倒した数）
	auto removed = std::erase_if(enemies_, [](const std::shared_ptr<Enemy>& enemy)
		{
			return enemy->IsDead();
		});
	killCount_ += static_cast<int>(removed);
}

void EnemyManager::Draw() const
{
	for (const auto& enemy : enemies_)
	{
		enemy->Draw();
	}
}

EnemyManager::Enemies_t& EnemyManager::GetEnemies()
{
	return enemies_;
}

int EnemyManager::GetKillCount() const
{
	return killCount_;
}

void EnemyManager::SetSpawnEnabled(bool enabled)
{
	isSpawnEnabled_ = enabled;
}

int EnemyManager::GetEnemyCount() const
{
	return static_cast<int>(enemies_.size());
}

void EnemyManager::SetWaveData(const WaveData& data)
{
	waveData_ = data;
}

void EnemyManager::SetLearnMap(const LearnMap* learnMap)
{
	learnMap_ = learnMap;
}


int EnemyManager::CountStationary() const
{
	int count = 0;
	for (const auto& enemy : enemies_)
	{
		if (enemy->IsStationary()) count++;
	}
	return count;
}

bool EnemyManager::SpawnTurret()
{
	if (learnMap_ == nullptr) return false;
	if (CountStationary() >= kStationaryMax) return false;

	// 一番よくいるマスに出す
	float centerX, centerY;
	if (!learnMap_->GetHottestPos(centerX, centerY)) return false;

	constexpr float kTurretHalf = 24.0f;	// 設置型の大きさの半分（EnemyTurret の kSize と合わせる）
	enemies_.push_back(std::make_shared<EnemyTurret>(centerX - kTurretHalf, centerY - kTurretHalf));
	return true;
}

void EnemyManager::Spawn()
{
	float x = Random::Float(static_cast<float>(kSpawnMargin),
	static_cast<float>(Game::kScreenWidth - kSpawnMargin * 2));
	float y = Random::Float(kSpawnTop, kSpawnBottom);


	int roll = Random::Int(0, 99);	// 0〜99 で種類を決める

	// 狙撃 → 回避 → 設置 → 普通 の順に確率で振り分け
	if (roll < waveData_.sniperRate)
	{
		enemies_.push_back(std::make_shared<EnemySniper>(x, y));
	}
	else if (roll < waveData_.sniperRate + waveData_.dodgeRate)
	{
		enemies_.push_back(std::make_shared<EnemyDodge>(x, y));
	}
	else if (roll < waveData_.sniperRate + waveData_.dodgeRate + waveData_.turretRate)
	{
		if (!SpawnTurret())
		{
			enemies_.push_back(std::make_shared<EnemyNormal>(x, y));	// 出せなければ普通
		}
	}
	else
	{
		enemies_.push_back(std::make_shared<EnemyNormal>(x, y));
	}
}
void EnemyManager::SpawnBoss(BossType type)
{
	constexpr float kBossHalf = 48.0f;	// ボスの大きさの半分（EnemyBoss の kSize と合わせる）
	constexpr float kBossY = 60.0f;	// 出現の高さ

	float x = Game::kScreenWidth / 2.0f - kBossHalf;
	enemies_.push_back(std::make_shared<EnemyBoss>(x, kBossY, type, learnMap_));
}

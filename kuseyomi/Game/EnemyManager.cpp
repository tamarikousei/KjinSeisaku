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
	constexpr int kFirstSpawnFrame = 30;	// ゲーム開始から最初の敵が出るまで（0.5秒）
	constexpr int kSpawnInterval = 120;		// 敵が出てくる間隔（2秒）

	// 出現する範囲（画面の上の方）
	constexpr float kSpawnTop = 40.0f;		// 一番上
	constexpr float kSpawnBottom = 240.0f;	// 一番下
	constexpr int kSpawnMargin = 60;		// 左右の端からこれだけ離す（敵の大きさ43より少し大きく）

	constexpr int kStationaryMax = 1;		// 設置型を同時に何体まで出すか（同じマスに重ならないように1体）
}

EnemyManager::EnemyManager() :
	spawnTimer_(kFirstSpawnFrame),
	killCount_(0),
	isSpawnEnabled_(true),	// 最初は「出す」
	waveData_{ 5, 3, 0, 0, 0 },	// SetWaveData が呼ばれるまでの仮の値（WAVE 1 と同じ：倒す数5・最大3体・狙撃0%・回避0%・設置0%）
	learnMap_(nullptr)			// SetLearnMap が呼ばれるまでは、設置型は出さない
{
}

void EnemyManager::Update()
{
	// ① 出現：タイマーが0になったら、1体出す
	if (--spawnTimer_ <= 0)
	{
		// 出現が止められているとき・多すぎるときは出さない（size() はリストに入っている数）
		// 最大数は固定ではなく、今のウェーブのデータ（waveData_）から読む
		if (isSpawnEnabled_ && static_cast<int>(enemies_.size()) < waveData_.maxEnemies)
		{
			Spawn();
		}
		spawnTimer_ = kSpawnInterval;
	}

	// ② 全部の敵を動かす
	for (auto& enemy : enemies_)
	{
		//やられ中の敵は、動いたり撃ったりせず、消えるまでタイマーだけ減らす
		if (enemy->IsDying())
		{
			enemy->UpdateDying();
		}
		else
		{
			enemy->TickShotTimer();
			enemy->Update();	// 中身が狙撃型なら、狙撃型の Update が動く（virtual）
		}
		enemy->UpdateAnim();	// アニメのコマを進める（やられ中も進める）
	}

	// ③ やられた敵をリストから消す
	// std::erase_if(リスト, 条件) … 条件に合うものを全部消して、消した数を返す（C++20）
	// [](…){ … } は「ラムダ式」：その場で作る小さな関数。ここでは「やられているか」を答える
	auto removed = std::erase_if(enemies_, [](const std::shared_ptr<Enemy>& enemy)
		{
			return enemy->IsDead();
		});
	killCount_ += static_cast<int>(removed);	// 消した数 = 倒した数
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
	isSpawnEnabled_ = enabled;	// 受け取った値をそのまま覚える
}

int EnemyManager::GetEnemyCount() const
{
	// list の数を int にして返す（Update の出現チェックと同じ書き方）
	return static_cast<int>(enemies_.size());
}

void EnemyManager::SetWaveData(const WaveData& data)
{
	waveData_ = data;	// 受け取ったデータをコピーして覚える（Update と Spawn が毎フレーム使う）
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
	if (CountStationary() >= kStationaryMax) return false;	// もう居座っている設置型がいる
	
	// 一番よくいるマスの真ん中に出す（まだ何も記録されていなければ出せない）
	float centerX, centerY;
	if (!learnMap_->GetHottestPos(centerX, centerY)) return false;
	
	// 渡すのは左上なので、真ん中から大きさの半分だけずらす
	// （設置型の大きさ 48 の半分。EnemyTurret.cpp の kSize を変えたら、ここも合わせる）
	constexpr float kTurretHalf = 24.0f;
	enemies_.push_back(std::make_shared<EnemyTurret>(centerX - kTurretHalf, centerY - kTurretHalf));
	return true;
}

void EnemyManager::Spawn()
{
	// 画面の上の方の、ランダムな位置に出す
	float x = Random::Float(static_cast<float>(kSpawnMargin),
	static_cast<float>(Game::kScreenWidth - kSpawnMargin * 2));
	float y = Random::Float(kSpawnTop, kSpawnBottom);
	
	
	// 0〜99 のどれか1つを引く（100通り）
	int roll = Random::Int(0, 99);
	
	// 引いた数が sniperRate より小さければ狙撃型（sniperRate が 25 なら 0〜24 の25通り = 25%）
	if (roll < waveData_.sniperRate)
	{
		enemies_.push_back(std::make_shared<EnemySniper>(x, y));
	}
	// その次の dodgeRate 通りなら回避学習型（狙撃 35・回避 20 なら 35〜54 の20通り = 20%）
	else if (roll < waveData_.sniperRate + waveData_.dodgeRate)
	{
		enemies_.push_back(std::make_shared<EnemyDodge>(x, y));
	}
	// その次の turretRate 通りなら設置型（よくいるマスに出す）
	// 出せなかったとき（もう1体いる・まだ記録がない）は、かわりに普通の敵を出す
	else if (roll < waveData_.sniperRate + waveData_.dodgeRate + waveData_.turretRate)
	{
		if (!SpawnTurret())
		{
			enemies_.push_back(std::make_shared<EnemyNormal>(x, y));
		}
	}
	else
	{
		enemies_.push_back(std::make_shared<EnemyNormal>(x, y));
	}	
}
void EnemyManager::SpawnBoss(BossType type)
{
	// 渡すのは左上の座標なので、画面の真ん中から、ボスの大きさの半分だけずらす（EnemyBoss.cpp の kSize を変えたら、ここも合わせる）
	constexpr float kBossHalf = 48.0f;
	constexpr float kBossY = 60.0f;	// ボスの出現位置（上から60px）

	float x = Game::kScreenWidth / 2.0f - kBossHalf;
	enemies_.push_back(std::make_shared<EnemyBoss>(x, kBossY, type));
}

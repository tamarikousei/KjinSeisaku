#include <DxLib.h>
#include <string>
#include "WaveManager.h"
#include "EnemyManager.h"
#include "Enemy.h"
#include "EnemyBoss.h"
#include "WaveData.h"
#include "../Game.h"

namespace
{
	constexpr int kStartWave = 2;			// 【デバッグ】開始ウェーブ（提出前は必ず 1）
	constexpr int kStartArea = 1;			// 【デバッグ】開始区画

	constexpr int kAreaMax = WaveManager::kAreaMax;
	constexpr int kWavePerArea = WaveManager::kWavePerArea;
	static_assert(kAreaMax == static_cast<int>(BossType::Num), "kAreaMax と BossType の数をそろえる");

	// [区画][ウェーブ]：倒す数, 最大数, 狙撃%, 回避%, 設置%
	constexpr WaveData kWaveTable[kAreaMax][kWavePerArea] =
	{
		{	// 区画1：練習 → 狙撃
			{  5, 3,  0,  0,  0 },
			{  8, 4, 25,  0,  0 },
		},
		{	// 区画2：回避学習型
			{  8, 4, 30,  0,  0 },
			{ 10, 5, 35, 20,  0 },
		},
		{	// 区画3：設置型
			{ 10, 5, 35, 20,  0 },
			{ 12, 6, 35, 25, 15 },
		},
		{	// 区画4
			{ 12, 6, 35, 25, 15 },
			{ 13, 7, 40, 30, 15 },
		},
		{	// 区画5：最終
			{ 13, 7, 40, 30, 15 },
			{ 14, 8, 40, 30, 20 },
		},
	};
	constexpr int kWaveTimeFrame = 1800;	// 出現する時間（30秒）
	constexpr int kWaveBannerFrame = 120;	// 「WAVE」表示（2秒）

	// ---- ボス ----
	constexpr int kBossBannerFrame = 150;	// 「WARNING」表示（2.5秒）
	constexpr int kBossBarW = 600;			// HP バー
	constexpr int kBossBarH = 14;
	constexpr int kBossBarX = (Game::kScreenWidth - kBossBarW) / 2;	// 真ん中
	constexpr int kBossBarY = Game::kScreenHeight - 34;				// 画面の下
}

WaveManager::WaveManager() :
	area_(kStartArea),
	wave_(kStartWave),
	waveFrame_(0),
	waveStartKill_(0),
	isBossWave_(false),
	bossFrame_(0)
{
}

void WaveManager::Init(EnemyManager& enemyManager)
{
	enemyManager.SetWaveData(kWaveTable[area_ - 1][wave_ - 1]);
}

WaveEvent WaveManager::Update(EnemyManager& enemyManager)
{
	waveFrame_++;
	if (isBossWave_) bossFrame_++;

	bool isTimeUp = (waveFrame_ >= kWaveTimeFrame);
	bool isKillDone = (GetWaveKill(enemyManager) >= GetKillTarget());
	bool isSpawnStop = isTimeUp || isKillDone;

	// 時間切れ か 倒す数に届いた → 出現停止
	if (isSpawnStop)
	{
		enemyManager.SetSpawnEnabled(false);
	}

	// 出現停止 ＆ 敵0体 でウェーブ終了
	if (!isSpawnStop || enemyManager.GetEnemyCount() != 0) return WaveEvent::None;

	// ---- 次のウェーブへ ----
	if (wave_ < kWavePerArea)
	{
		wave_++;
		StartWave(enemyManager);
		return WaveEvent::NextWave;
	}

	// ---- 最後のウェーブの後：ボス ----
	if (!isBossWave_)
	{
		enemyManager.SpawnBoss(static_cast<BossType>(area_ - 1));
		isBossWave_ = true;
		bossFrame_ = 0;
		// waveFrame_ は戻さない（戻すとボスを倒してもクリアにならない）
		return WaveEvent::BossAppear;
	}

	// ---- ボスを倒した ----
	if (area_ >= kAreaMax)
	{
		return WaveEvent::AllClear;
	}

	area_++;
	wave_ = 1;
	isBossWave_ = false;
	StartWave(enemyManager);
	return WaveEvent::NextArea;
}

void WaveManager::StartWave(EnemyManager& enemyManager)
{
	waveFrame_ = 0;
	waveStartKill_ = enemyManager.GetKillCount();		// ここから数え直す
	enemyManager.SetWaveData(kWaveTable[area_ - 1][wave_ - 1]);
	enemyManager.SetSpawnEnabled(true);
}

int WaveManager::GetWaveLeftFrame() const
{
	int left = kWaveTimeFrame - waveFrame_;
	return (left < 0) ? 0 : left;
}

int WaveManager::GetWaveKill(const EnemyManager& enemyManager) const
{
	return enemyManager.GetKillCount() - waveStartKill_;	// 今の合計 − 開始時の合計
}

int WaveManager::GetKillTarget() const
{
	return kWaveTable[area_ - 1][wave_ - 1].killCount;
}

void WaveManager::Draw(EnemyManager& enemyManager) const
{
	DrawBoss(enemyManager);

	// 開始直後だけ「WAVE 1/2」
	if (waveFrame_ < kWaveBannerFrame)
	{
		DrawFormatString(600, 300, GetColor(255, 255, 255), L"WAVE %d/%d", wave_, kWavePerArea);
	}
}

void WaveManager::DrawBoss(EnemyManager& enemyManager) const
{
	if (!isBossWave_) return;

	// ボスを探す
	const EnemyBoss* boss = nullptr;
	for (const auto& enemy : enemyManager.GetEnemies())
	{
		if (!enemy->IsBoss()) continue;
		boss = static_cast<const EnemyBoss*>(enemy.get());	// IsBoss なら中身は EnemyBoss
		break;
	}
	if (boss == nullptr) return;

	// ---- 「WARNING」（点滅） ----
	if (bossFrame_ < kBossBannerFrame && (bossFrame_ / 15) % 2 == 0)
	{
		int oldSize = GetFontSize();
		SetFontSize(40);
		std::wstring text = std::wstring(L"WARNING : ") + boss->GetName();
		int textW = GetDrawStringWidth(text.c_str(), static_cast<int>(text.size()));
		DrawString((Game::kScreenWidth - textW) / 2, 300, text.c_str(), GetColor(255, 60, 60));
		SetFontSize(oldSize);	// 必ず戻す
	}

	// ---- HP バー ----
	int maxHp = boss->GetMaxHp();
	int hpW = kBossBarW * boss->GetHp() / maxHp;
	unsigned int color = (boss->GetHp() <= maxHp / 2) ? GetColor(255, 60, 60) : GetColor(200, 0, 255);	// 怒りは赤

	DrawBox(kBossBarX, kBossBarY, kBossBarX + kBossBarW, kBossBarY + kBossBarH, GetColor(60, 60, 60), true);	// 下地
	DrawBox(kBossBarX, kBossBarY, kBossBarX + hpW, kBossBarY + kBossBarH, color, true);					// 残り
	DrawBox(kBossBarX, kBossBarY, kBossBarX + kBossBarW, kBossBarY + kBossBarH, GetColor(255, 255, 255), false);	// 枠
	DrawString(kBossBarX, kBossBarY - 18, boss->GetName(), GetColor(255, 255, 255));
}

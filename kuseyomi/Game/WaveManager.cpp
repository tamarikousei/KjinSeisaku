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

	// 区画1つ分の設定
	struct AreaData
	{
		const wchar_t* name;	// 区画の名前（バナー・リザルトに出す）
		const wchar_t* read;	// この区画で読まれるもの
		WaveData waves[kWavePerArea];	// 倒す数, 最大数, 狙撃%, 回避%, 設置%
	};

	// 区画の表（調整はここだけ）。遮蔽物の配置はベータで足す
	constexpr AreaData kAreaTable[kAreaMax] =
	{
		{ L"観測開始", L"居場所",
			{ {  5, 3,  0,  0,  0 }, {  8, 4, 25,  0,  0 } } },	// 練習 → 狙撃
		{ L"追跡", L"居場所・よけ方",
			{ {  8, 4, 30,  0,  0 }, { 10, 5, 35, 20,  0 } } },	// 回避学習型
		{ L"包囲", L"居場所・よけ方・よく行く場所",
			{ { 10, 5, 35, 20,  0 }, { 12, 6, 35, 25, 15 } } },	// 設置型
		{ L"鏡像", L"居場所・よけ方・よく行く場所",
			{ { 12, 6, 35, 25, 15 }, { 13, 7, 40, 30, 15 } } },
		{ L"中枢", L"すべて",
			{ { 13, 7, 40, 30, 15 }, { 14, 8, 40, 30, 20 } } },	// 最終
	};

	const WaveData& GetWaveData(int area, int wave)
	{
		return kAreaTable[area - 1].waves[wave - 1];
	}
	constexpr int kWaveTimeFrame = 1800;	// 出現する時間（30秒）
	constexpr int kWaveBannerFrame = 120;	// 「WAVE」表示（2秒）
	constexpr int kBannerY = 260;			// バナーの一番上
	constexpr int kBannerAreaSize = 36;		// 「AREA 1  観測開始」
	constexpr int kBannerWaveSize = 24;		// 「WAVE 1/2」
	constexpr int kBannerReadSize = 18;		// 「読まれるもの：…」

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

void WaveManager::Init(EnemyManager& enemyManager, int startArea)
{
	// リトライ：その区画の WAVE 1 から
	if (startArea >= 1 && startArea <= kAreaMax)
	{
		area_ = startArea;
		wave_ = 1;
	}
	enemyManager.SetWaveData(GetWaveData(area_, wave_));
}

const wchar_t* WaveManager::GetAreaName(int area)
{
	if (area < 1 || area > kAreaMax) return L"";
	return kAreaTable[area - 1].name;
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
	enemyManager.SetWaveData(GetWaveData(area_, wave_));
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
	return GetWaveData(area_, wave_).killCount;
}

void WaveManager::Draw(EnemyManager& enemyManager) const
{
	DrawBoss(enemyManager);

	// 開始直後だけバナー（区画の最初のウェーブは区画名と「読まれるもの」も）
	if (waveFrame_ >= kWaveBannerFrame || isBossWave_) return;

	auto drawCenter = [](int y, const wchar_t* text, unsigned int color, int size)
	{
		int oldSize = GetFontSize();
		SetFontSize(size);
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		DrawString((Game::kScreenWidth - textW) / 2, y, text, color);
		SetFontSize(oldSize);	// 必ず戻す
	};

	int y = kBannerY;
	wchar_t text[64];
	if (wave_ == 1)
	{
		swprintf_s(text, L"AREA %d  %s", area_, GetAreaName(area_));
		drawCenter(y, text, GetColor(203, 219, 252), kBannerAreaSize);
		y += kBannerAreaSize + 12;
	}
	swprintf_s(text, L"WAVE %d/%d", wave_, kWavePerArea);
	drawCenter(y, text, GetColor(255, 255, 255), kBannerWaveSize);
	y += kBannerWaveSize + 10;
	if (wave_ == 1)
	{
		swprintf_s(text, L"読まれるもの：%s", kAreaTable[area_ - 1].read);
		drawCenter(y, text, GetColor(255, 140, 90), kBannerReadSize);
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

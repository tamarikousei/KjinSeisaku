#include <DxLib.h>
#include <string>
#include "WaveManager.h"
#include "EnemyManager.h"
#include "Enemy.h"
#include "EnemyBoss.h"	// ボスの種類（BossType）・名前・最大 HP を、出現と HP バーに使う
#include "WaveData.h"
#include "../Game.h"

namespace
{
	constexpr int kStartWave = 2;			// 【デバッグ】区画の中の何ウェーブ目から始めるか（1 か 2。ボスを早く見たいときは 2。提出前は必ず 1）
	constexpr int kStartArea = 1;			// [デバッグ用]何区画目から始めるか

	constexpr int kAreaMax = WaveManager::kAreaMax;
	constexpr int kWavePerArea = WaveManager::kWavePerArea;
	// 区画ごとにボスが1体ずつなので、区画の数とボスの種類の数がずれていたらビルドで止める
	static_assert(kAreaMax == static_cast<int>(BossType::Num), "kAreaMax と BossType の数をそろえる");

	// [区画][ウェーブ] の表。区画が進むほど、敵が多く・強くなる
	// 倒す数, 同時の最大数, 狙撃(%), 回避(%), 設置(%)（3つ足して 100 以下。残りが普通の敵）
	constexpr WaveData kWaveTable[kAreaMax][kWavePerArea] =
	{
		{	// 区画1：練習 → 狙撃の紹介
			{  5, 3,  0,  0,  0 },
			{  8, 4, 25,  0,  0 },
		},
		{	// 区画2：回避学習型の紹介
			{  8, 4, 30,  0,  0 },
			{ 10, 5, 35, 20,  0 },
		},
		{	// 区画3：設置型の紹介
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
	constexpr int kWaveTimeFrame = 1800;	// 1ウェーブで敵が出てくる時間（30秒 × 60fps）
	constexpr int kWaveBannerFrame = 120;	// 「WAVE　〇/〇」を表示する時間（2秒 × 60fps）

	// ---- ボス ----
	constexpr int kBossBannerFrame = 150;	// ボスが出たときに「WARNING」を出しておく時間（2.5秒）
	constexpr int kBossBarW = 600;			// ボスの HP バーの幅
	constexpr int kBossBarH = 14;			// ボスの HP バーの高さ
	constexpr int kBossBarX = (Game::kScreenWidth - kBossBarW) / 2;	// 左端（画面の真ん中にそろえる。(1280 - 600) / 2 = 340）
	constexpr int kBossBarY = Game::kScreenHeight - 34;				// 上端（画面の下。ボスは上にいるので、絵とかぶらないように）
}

WaveManager::WaveManager() :
	area_(kStartArea),		// 最初は kStartArea 区画目から（ふつうは 1）
	wave_(kStartWave),		// 最初は kStartWave ウェーブ目から（ふつうは 1。表示「WAVE 1/○」にそのまま使える）
	waveFrame_(0),			// まだ時間はたっていない（0 から増えていく）
	waveStartKill_(0),		// 最初はまだ1体も倒していない
	isBossWave_(false),		// 最初はボスの番ではない
	bossFrame_(0)
{
}

void WaveManager::Init(EnemyManager& enemyManager)
{
	// 最初のウェーブのデータを敵の管理役に渡す（表は 0 番から。kStartWave が 1 なら kWaveTable[0] = WAVE 1）
	enemyManager.SetWaveData(kWaveTable[area_ - 1][wave_ - 1]);
}

WaveEvent WaveManager::Update(EnemyManager& enemyManager)
{
	waveFrame_++;	// 今のウェーブの経過時間を1フレーム進める
	if (isBossWave_) bossFrame_++;	// ボスが出てからの時間（「WARNING」の表示に使う）

	bool isTimeUp = (waveFrame_ >= kWaveTimeFrame);						// 30秒たった
	bool isKillDone = (GetWaveKill(enemyManager) >= GetKillTarget());	// 倒す数に届いた
	bool isSpawnStop = isTimeUp || isKillDone;							// どちらか片方でも満たせば出現を止める

	// 時間が来たか、倒す数に届いたら、もう敵を出さない
	if (isSpawnStop)
	{
		enemyManager.SetSpawnEnabled(false);
	}

	// 出現が止まっていて、しかも敵が全部いなくなったら → ウェーブ終了。そうでなければ何も起きない
	if (!isSpawnStop || enemyManager.GetEnemyCount() != 0) return WaveEvent::None;

	// ---- 区画の途中のウェーブが終わった → 次のウェーブへ ----
	if (wave_ < kWavePerArea)
	{
		wave_++;
		StartWave(enemyManager);
		return WaveEvent::NextWave;
	}

	// ---- 区画の最後のウェーブ（WAVE 2）が終わった → ボスを出す ----
	if (!isBossWave_)
	{
		// 区画ごとに違うボスを1体出す（1区画目 = BossType の 0 番 = LOCATOR … 5区画目 = ANALYZER CORE）
		enemyManager.SpawnBoss(static_cast<BossType>(area_ - 1));
		isBossWave_ = true;		// ボスの番になった
		bossFrame_ = 0;			// 「WARNING」の表示を最初から
		// waveFrame_ は戻さない（戻すと時間切れの判定が false に戻り、ボスを倒してもクリアにならないことがある）
		return WaveEvent::BossAppear;
	}

	// ---- ボスの番で、敵が0体 ＝ ボスを倒した ----
	// （上で return しているので、ボスを出した同じフレームにここへ来ることはない）
	if (area_ >= kAreaMax)	// 最後の区画
	{
		return WaveEvent::AllClear;	// 全部の区画が終わった → クリア
	}

	area_++;				// 次の区画へ
	wave_ = 1;				// ウェーブは1から
	isBossWave_ = false;	// ボスの番は終わり（戻さないと、次の区画でボスが出ない）
	StartWave(enemyManager);
	return WaveEvent::NextArea;
}

void WaveManager::StartWave(EnemyManager& enemyManager)
{
	waveFrame_ = 0;										// 時間をリセット
	waveStartKill_ = enemyManager.GetKillCount();		// 今の合計を覚える（次のウェーブはここから数える）
	// 表は 0 番から始まるので、WAVE 2 なら kWaveTable[区画][1] を渡す（wave_ - 1）
	enemyManager.SetWaveData(kWaveTable[area_ - 1][wave_ - 1]);
	enemyManager.SetSpawnEnabled(true);					// また敵を出す
}

int WaveManager::GetWaveLeftFrame() const
{
	int left = kWaveTimeFrame - waveFrame_;
	return (left < 0) ? 0 : left;
}

int WaveManager::GetWaveKill(const EnemyManager& enemyManager) const
{
	// このウェーブで倒した数 = 今の合計 − ウェーブが始まったときの合計（例：9 − 5 = 4体）
	return enemyManager.GetKillCount() - waveStartKill_;
}

int WaveManager::GetKillTarget() const
{
	return kWaveTable[area_ - 1][wave_ - 1].killCount;	// 表は 0 番からなので -1
}

void WaveManager::Draw(EnemyManager& enemyManager) const
{
	DrawBoss(enemyManager);	// ボスの HP バーと「WARNING」（ボスの番だけ）

	// ウェーブが始まってから少しのあいだだけ「WAVE 2/2」のように表示する
	if (waveFrame_ < kWaveBannerFrame)
	{
		// %d には、うしろに書いた数が順番に入る（1つ目の %d → wave_、2つ目の %d → kWavePerArea）
		DrawFormatString(600, 300, GetColor(255, 255, 255), L"WAVE %d/%d", wave_, kWavePerArea);
	}
}

void WaveManager::DrawBoss(EnemyManager& enemyManager) const
{
	if (!isBossWave_) return;	// ボスの番でなければ何も描かない

	// ボスを探す（いなければ＝もう消えたなら、何も描かない）
	const EnemyBoss* boss = nullptr;
	for (const auto& enemy : enemyManager.GetEnemies())
	{
		if (!enemy->IsBoss()) continue;
		// IsBoss が true なら中身は必ず EnemyBoss なので、static_cast で EnemyBoss として見る
		// （名前や最大 HP は EnemyBoss にしかないため）
		boss = static_cast<const EnemyBoss*>(enemy.get());
		break;	// ボスは1体だけなので、見つけたら終わり
	}
	if (boss == nullptr) return;

	// ---- 「WARNING」（出てきてから kBossBannerFrame の間だけ、点滅させる） ----
	if (bossFrame_ < kBossBannerFrame && (bossFrame_ / 15) % 2 == 0)	// 15フレームごとに表示・非表示を切り替える
	{
		int oldSize = GetFontSize();
		SetFontSize(40);
		// 例：「WARNING : LOCATOR」。世界観「解析される」に合わせて、ボス＝解析の装置
		std::wstring text = std::wstring(L"WARNING : ") + boss->GetName();
		int textW = GetDrawStringWidth(text.c_str(), static_cast<int>(text.size()));
		DrawString((Game::kScreenWidth - textW) / 2, 300, text.c_str(), GetColor(255, 60, 60));
		SetFontSize(oldSize);	// 必ず元に戻す！
	}

	// ---- HP バー（画面の下の真ん中） ----
	// 残りの割合で幅を決める（例：HP 30 / 60 なら 600 × 30 / 60 = 300px）
	int maxHp = boss->GetMaxHp();
	int hpW = kBossBarW * boss->GetHp() / maxHp;
	// 半分を切ったら（怒り）赤、それまでは紫
	unsigned int color = (boss->GetHp() <= maxHp / 2) ? GetColor(255, 60, 60) : GetColor(200, 0, 255);

	DrawBox(kBossBarX, kBossBarY, kBossBarX + kBossBarW, kBossBarY + kBossBarH, GetColor(60, 60, 60), true);	// 下地
	DrawBox(kBossBarX, kBossBarY, kBossBarX + hpW, kBossBarY + kBossBarH, color, true);					// 残り
	DrawBox(kBossBarX, kBossBarY, kBossBarX + kBossBarW, kBossBarY + kBossBarH, GetColor(255, 255, 255), false);	// 枠
	DrawString(kBossBarX, kBossBarY - 18, boss->GetName(), GetColor(255, 255, 255));
}

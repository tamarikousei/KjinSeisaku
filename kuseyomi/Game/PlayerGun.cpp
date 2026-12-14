#include <DxLib.h>
#include "PlayerGun.h"
#include "Player.h"
#include "ShotManager.h"
#include "../Input.h"

namespace
{
	constexpr float kShotSpeed = 8.0f;		// プレイヤーの弾の速さ

	// プレイヤーが次に撃てるまでのフレーム数（8 で 1秒に7.5発）
	// 前は 5（1秒に12発）で速すぎたので遅くした。12発を撃ち切るのに 約1.6秒
	constexpr int kPlayerShotInterval = 8;

	constexpr int kAmmoMax = PlayerGun::kAmmoMax;
	constexpr int kReloadFrame = 90;		// 撃ち切ってから、また撃てるまでのフレーム数（1.5秒 × 60fps）

	// 弾数の表示（HPバーのすぐ下）
	constexpr int kAmmoX = 10;				// 左端
	constexpr int kAmmoY = 32;				// 上端（HPバーは y=10〜26）
	constexpr int kAmmoW = 14;				// 弾1発ぶんの四角の幅
	constexpr int kAmmoH = 14;				// 弾1発ぶんの四角の高さ
	constexpr int kAmmoGap = 6;				// 四角と四角のすき間
}

PlayerGun::PlayerGun() :
	shotCooldown_(0),	// 最初からすぐ撃てる
	ammo_(kAmmoMax),	// 最初は弾が満タン
	reloadFrame_(0)		// 最初はリロードしていない
{
}

void PlayerGun::Update(const Input& input, const Player& player, ShotManager& shots)
{
	// クールタイムを1減らす（0 より小さくはしない）
	if (shotCooldown_ > 0)
	{
		shotCooldown_--;
	}

	// リロード中：残り時間を1減らし、0 になったら弾を満タンに戻す。リロード中は撃てない
	if (reloadFrame_ > 0)
	{
		reloadFrame_--;
		if (reloadFrame_ == 0)
		{
			ammo_ = kAmmoMax;
		}
		return;
	}

	if (shotCooldown_ > 0) return;				// まだ待ち中なら撃たない
	if (!input.IsPressed("shot")) return;		// 押している間ずっと撃てる（押しっぱなしで連射）

	// 銃口から撃つ（弾の大きさのずらしは ShotManager がやってくれる）
	float centerX, centerY;
	player.GetMuzzlePos(centerX, centerY);

	// 撃てたときだけ、次に撃てるまで待たせる（弾が全部使用中なら次のフレームでまた試す）
	if (shots.FireAngle(centerX, centerY, player.GetAngle(), kShotSpeed, GetColor(255, 255, 0)))
	{
		shotCooldown_ = kPlayerShotInterval;
		ammo_--;					// 1発使った
		if (ammo_ <= 0)
		{
			reloadFrame_ = kReloadFrame;	// 撃ち切ったら自動でリロード開始
		}
	}
}

void PlayerGun::Draw() const
{
	if (reloadFrame_ > 0)
	{
		// リロード中：弾12発ぶんの幅のゲージが、だんだん黄色でうまっていく
		int fullW = kAmmoMax * (kAmmoW + kAmmoGap) - kAmmoGap;	// 四角12個ぶんの幅
		int doneW = fullW * (kReloadFrame - reloadFrame_) / kReloadFrame;	// たまった割合（0 → fullW）
		DrawBox(kAmmoX, kAmmoY, kAmmoX + fullW, kAmmoY + kAmmoH, GetColor(80, 80, 80), true);
		DrawBox(kAmmoX, kAmmoY, kAmmoX + doneW, kAmmoY + kAmmoH, GetColor(255, 255, 0), true);
		DrawString(kAmmoX + fullW + 8, kAmmoY, L"RELOAD", GetColor(255, 255, 0));
		return;
	}

	// ふだん：残っている弾は黄色、使った弾は灰色の四角で並べる
	for (int i = 0; i < kAmmoMax; ++i)
	{
		int left = kAmmoX + i * (kAmmoW + kAmmoGap);	// i 個目の四角の左端
		unsigned int color = (i < ammo_) ? GetColor(255, 255, 0) : GetColor(80, 80, 80);
		DrawBox(left, kAmmoY, left + kAmmoW, kAmmoY + kAmmoH, color, true);
	}
}

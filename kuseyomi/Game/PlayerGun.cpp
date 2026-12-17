#include <DxLib.h>
#include "PlayerGun.h"
#include "Player.h"
#include "ShotManager.h"
#include "../Input.h"

namespace
{
	constexpr float kShotSpeed = 8.0f;		// 弾の速さ

	constexpr int kPlayerShotInterval = 8;	// 連射の間隔（1秒に7.5発）

	constexpr int kAmmoMax = PlayerGun::kAmmoMax;
	constexpr int kReloadFrame = 90;		// リロード時間（1.5秒）

	// 弾数の表示（HPバーの下）
	constexpr int kAmmoX = 10;
	constexpr int kAmmoY = 32;
	constexpr int kAmmoW = 14;				// 1発分の四角
	constexpr int kAmmoH = 14;
	constexpr int kAmmoGap = 6;				// すき間
}

PlayerGun::PlayerGun() :
	shotCooldown_(0),
	ammo_(kAmmoMax),
	reloadFrame_(0)
{
}

void PlayerGun::Update(const Input& input, const Player& player, ShotManager& shots)
{
	if (shotCooldown_ > 0)
	{
		shotCooldown_--;
	}

	// リロード中は撃てない。終わったら満タン
	if (reloadFrame_ > 0)
	{
		reloadFrame_--;
		if (reloadFrame_ == 0)
		{
			ammo_ = kAmmoMax;
		}
		return;
	}

	if (shotCooldown_ > 0) return;
	if (!input.IsPressed("shot")) return;		// 押しっぱなしで連射

	float centerX, centerY;
	player.GetMuzzlePos(centerX, centerY);

	// 撃てたときだけ待ち時間と弾数を進める
	if (shots.FireAngle(centerX, centerY, player.GetAngle(), kShotSpeed, GetColor(255, 255, 0)))
	{
		shotCooldown_ = kPlayerShotInterval;
		ammo_--;
		if (ammo_ <= 0)
		{
			reloadFrame_ = kReloadFrame;	// 撃ち切ったら自動リロード
		}
	}
}

void PlayerGun::Draw() const
{
	if (reloadFrame_ > 0)
	{
		// リロード中：ゲージ
		int fullW = kAmmoMax * (kAmmoW + kAmmoGap) - kAmmoGap;
		int doneW = fullW * (kReloadFrame - reloadFrame_) / kReloadFrame;
		DrawBox(kAmmoX, kAmmoY, kAmmoX + fullW, kAmmoY + kAmmoH, GetColor(80, 80, 80), true);
		DrawBox(kAmmoX, kAmmoY, kAmmoX + doneW, kAmmoY + kAmmoH, GetColor(255, 255, 0), true);
		DrawString(kAmmoX + fullW + 8, kAmmoY, L"RELOAD", GetColor(255, 255, 0));
		return;
	}

	// ふだん：残りは黄色、使った分は灰色
	for (int i = 0; i < kAmmoMax; ++i)
	{
		int left = kAmmoX + i * (kAmmoW + kAmmoGap);
		unsigned int color = (i < ammo_) ? GetColor(255, 255, 0) : GetColor(80, 80, 80);
		DrawBox(left, kAmmoY, left + kAmmoW, kAmmoY + kAmmoH, color, true);
	}
}

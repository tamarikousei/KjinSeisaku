#pragma once

class Input;
class Player;
class ShotManager;

// 自機の銃：連射・弾数・自動リロード・弾数表示
class PlayerGun
{
public:
	static constexpr int kAmmoMax = 12;	// 弾数

	PlayerGun();

	void Update(const Input& input, const Player& player, ShotManager& shots);
	void Draw() const;	// 弾数（リロード中はゲージ）

	int GetAmmo() const { return ammo_; }
	int GetReloadFrame() const { return reloadFrame_; }		// 0 ならリロードしていない

private:
	int shotCooldown_;	// 次に撃てるまで
	int ammo_;
	int reloadFrame_;	// リロードの残り
};

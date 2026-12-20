#pragma once

class Input;
class Player;
class ShotManager;

// 自機の銃：連射・弾数・自動リロード・弾数表示・照準
class PlayerGun
{
public:
	static constexpr int kAmmoMax = 12;	// 弾数

	PlayerGun();
	~PlayerGun();

	void Update(const Input& input, const Player& player, ShotManager& shots);
	void Draw() const;	// 弾数（リロード中はゲージ）
	void DrawCursor(const Player& player) const;	// 照準（マウスの場所／パッドは自機の向きの先）

	int GetAmmo() const { return ammo_; }
	int GetReloadFrame() const { return reloadFrame_; }		// 0 ならリロードしていない

private:
	int shotCooldown_;	// 次に撃てるまで
	int ammo_;
	int reloadFrame_;	// リロードの残り

	int kickFrame_;		// 撃った直後に照準の枠を開く残り
	bool isPad_;		// パッドで遊んでいるか
	int cornerHandle_;	// 照準の四すみのカギ（左上向き。回して4回描く）
	int dotHandle_;		// 照準の真ん中の点
};

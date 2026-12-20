#pragma once

class Input;
class Player;
class ShotManager;

// 自機の銃：連射・弾数・自動リロード・照準（弾数の表示は PlayerHud）
class PlayerGun
{
public:
	static constexpr int kAmmoMax = 12;	// 弾数

	PlayerGun();
	~PlayerGun();

	void Update(const Input& input, const Player& player, ShotManager& shots);
	void DrawCursor(const Player& player) const;	// 照準（マウスの場所／パッドは自機の向きの先）

	int GetAmmo() const { return ammo_; }
	int GetReloadFrame() const { return reloadFrame_; }		// 0 ならリロードしていない
	float GetReloadRate() const;	// リロードの進み具合（0 → 1。していないときは 1）

private:
	int shotCooldown_;	// 次に撃てるまで
	int ammo_;
	int reloadFrame_;	// リロードの残り

	int kickFrame_;		// 撃った直後に照準の枠を開く残り
	bool isPad_;		// パッドで遊んでいるか
	int cornerHandle_;	// 照準の四すみのカギ（左上向き。回して4回描く）
	int dotHandle_;		// 照準の真ん中の点
};

#pragma once

class Input;
class Player;
class ShotManager;

// 自機の銃（前は GameScene の PlayerShoot と DrawAmmo にあった）
// ・押しっぱなしで連射（kPlayerShotInterval フレームに1発）
// ・弾数があり、撃ち切ると自動でリロード（連打だけで勝てないようにする）
// ・残りの弾数（リロード中はゲージ）を HP バーの下に描く
class PlayerGun
{
public:
	static constexpr int kAmmoMax = 12;	// 1回のリロードで撃てる弾の数（デバッグ表示でも使うので public）

	PlayerGun();

	// 毎フレーム呼ぶ。撃てるときに "shot" が押されていたら、自機の銃口から shots に1発撃つ
	void Update(const Input& input, const Player& player, ShotManager& shots);
	void Draw() const;	// 残りの弾数（リロード中はゲージ）を描く

	int GetAmmo() const { return ammo_; }					// 残りの弾数
	int GetReloadFrame() const { return reloadFrame_; }		// リロードの残りフレーム数（0 ならリロードしていない）

private:
	int shotCooldown_;	// 次に撃てるまでの残りのフレーム数
	int ammo_;			// 残りの弾数（0 になったら自動でリロード）
	int reloadFrame_;	// リロードの残りフレーム数（0 ならリロードしていない）
};

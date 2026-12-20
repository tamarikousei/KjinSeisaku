#pragma once

class ShotManager;
class EnemyManager;
class Player;

// 当たり判定まとめ（データを持たないので全部 static）
class Collision
{
public:
	// 円どうしが重なっているか（x, y は左上、size は直径）
	static bool IsHitCircle(float ax, float ay, int aSize, float bx, float by, int bSize);

	// 自機の弾 → 敵
	static void CheckShotsToEnemies(ShotManager& shots, EnemyManager& enemies, int damage);

	// 敵の弾 → 自機（ダッシュですり抜けたら true ＝ 見切り）
	// readHit：読んで撃った弾でダメージを受けたら +1（nullptr なら数えない）
	static bool CheckShotsToPlayer(ShotManager& shots, Player& player, int damage, int* readHit = nullptr);

	// 敵の体 → 自機（体当たり）
	static void CheckEnemiesToPlayer(EnemyManager& enemies, Player& player, int damage);
};

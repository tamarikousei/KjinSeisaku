#include "Collision.h"
#include "ShotManager.h"
#include "EnemyManager.h"
#include "Enemy.h"
#include "Player.h"

bool Collision::IsHitCircle(float ax, float ay, int aSize, float bx, float by, int bSize)
{
	float aRadius = aSize / 2.0f;
	float bRadius = bSize / 2.0f;

	// 真ん中 ＝ 左上 ＋ 半径
	float aCenterX = ax + aRadius;
	float aCenterY = ay + aRadius;
	float bCenterX = bx + bRadius;
	float bCenterY = by + bRadius;

	float dx = bCenterX - aCenterX;
	float dy = bCenterY - aCenterY;

	// 2乗どうしで比べる（sqrt 不要）
	float distSq = dx * dx + dy * dy;
	float radiusSum = aRadius + bRadius;

	return distSq <= radiusSum * radiusSum;
}

void Collision::CheckShotsToEnemies(ShotManager& shots, EnemyManager& enemies, int damage)
{
	for (auto& shot : shots.GetShots())
	{
		if (!shot.IsExist()) continue;

		for (auto& enemy : enemies.GetEnemies())
		{
			if (enemy->IsDead() || enemy->IsDying()) continue;

			if (IsHitCircle(shot.GetX(), shot.GetY(), shot.GetSize(),
				enemy->GetX(), enemy->GetY(), enemy->GetSize()))
			{
				shot.Erase();
				enemy->OnHit(damage);
				break;	// 弾は消えたので次の弾へ
			}
		}
	}
}

bool Collision::CheckShotsToPlayer(ShotManager& shots, Player& player, int damage, int* readHit)
{
	bool isJustDodge = false;	// ダッシュですり抜けたか

	for (auto& shot : shots.GetShots())
	{
		if (!shot.IsExist()) continue;
		if (!player.IsExist()) break;

		if (IsHitCircle(shot.GetX(), shot.GetY(), shot.GetSize(),
			player.GetX(), player.GetY(), player.GetSize()))
		{
			// ダッシュ中はすり抜け（見切り）
			if (player.IsDashing())
			{
				isJustDodge = true;
				continue;
			}

			shot.Erase();
			int hpBefore = player.GetHP();
			player.Hit(damage);	// 無敵中は Hit 側で無視

			// 読んで撃った弾で本当に減ったときだけ数える
			if (readHit != nullptr && shot.IsRead() && player.GetHP() < hpBefore)
			{
				(*readHit)++;
			}
		}
	}
	return isJustDodge;
}

void Collision::CheckEnemiesToPlayer(EnemyManager &enemies, Player &player, int damage)
{
	if (!player.IsExist()) return;
	if (player.IsDashing()) return;	// ダッシュ中はすり抜け

	for (auto& enemy : enemies.GetEnemies())
	{
		if (enemy->IsDead() || enemy->IsDying()) continue;

		if (IsHitCircle(enemy->GetX(), enemy->GetY(), enemy->GetSize(),
			player.GetX(), player.GetY(), player.GetSize()))
		{
			player.Hit(damage);	// 無敵中は Hit 側で無視
			return;				// 1体分で十分
		}
	}
}

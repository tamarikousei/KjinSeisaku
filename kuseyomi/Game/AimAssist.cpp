#include <cmath>
#include "AimAssist.h"
#include "Enemy.h"

namespace
{
	constexpr float kPi = 3.14159265f;
	constexpr float kAssistAngle = 20.0f * kPi / 180.0f;	// スティックから ±20° の中の敵に合わせる
	constexpr float kAssistDist = 700.0f;					// これより遠い敵には合わせない（px）

	// a - b を -π〜π に直す（359° と 1° の差を 2° にするため）
	float AngleDiff(float a, float b)
	{
		float d = a - b;
		while (d > kPi) d -= 2.0f * kPi;
		while (d < -kPi) d += 2.0f * kPi;
		return d;
	}
}

bool AimAssist::Apply(float fromX, float fromY, float& angle, const EnemyManager::Enemies_t& enemies)
{
	float bestDiff = kAssistAngle;	// これよりずれが小さい敵だけ
	float bestAngle = angle;
	bool isFound = false;

	for (const auto& enemy : enemies)
	{
		if (enemy->IsDead() || enemy->IsDying()) continue;

		float dx = enemy->GetX() + enemy->GetSize() / 2.0f - fromX;
		float dy = enemy->GetY() + enemy->GetSize() / 2.0f - fromY;
		if (dx * dx + dy * dy > kAssistDist * kAssistDist) continue;

		// スティックの向きに一番近い敵を選ぶ
		float toEnemy = atan2f(dy, dx);
		float diff = fabsf(AngleDiff(toEnemy, angle));
		if (diff < bestDiff)
		{
			bestDiff = diff;
			bestAngle = toEnemy;
			isFound = true;
		}
	}

	if (isFound) angle = bestAngle;
	return isFound;
}

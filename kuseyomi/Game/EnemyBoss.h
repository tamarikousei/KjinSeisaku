#pragma once
#include "Enemy.h"

class EnemyBoss : public Enemy
{
public:
	EnemyBoss(float x, float y);
	
	void Update() override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	AimStyle GetAimStyle() const override { return AimStyle::Boss; }

private:

	bool isMoveRight_;	// 右に動くかどうか（0:左、1:右）

};
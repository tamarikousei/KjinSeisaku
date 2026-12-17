#pragma once
#include "Enemy.h"


// 普通の敵：何も覚えず、今の自機を狙う
class EnemyNormal : public Enemy
{
public:


	EnemyNormal(float x, float y);
	~EnemyNormal();

	void Update()override;

	void GetAimPos(const AimInfo& info, float& outX, float& outY)const override;

	void PickTarget();

private:

float targetX_;
float targetY_;
};

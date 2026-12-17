#pragma once
#include "Enemy.h"

// 狙撃型：よくいるマスを狙って撃つ
class EnemySniper : public Enemy
{
public:
	EnemySniper(float x, float y);
	~EnemySniper();

	void Update() override;

	void GetAimPos(const AimInfo& info, float& outX,float& outY)const override;
	AimStyle GetAimStyle() const override { return AimStyle::Cell; }	// 予告：マスを光らせる

	void PickTarget();

private:
	float targetX_;	// 移動先
	float targetY_;
};

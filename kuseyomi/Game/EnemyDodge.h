#pragma once
#include "Enemy.h"

// 回避学習型：よける癖を読んで、よけた先を狙う
class EnemyDodge : public Enemy
{
	public:
		EnemyDodge(float x, float y);
		~EnemyDodge();

		void Update() override;
		void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
		AimStyle GetAimStyle() const override { return AimStyle::Lead; }	// 予告：矢印

		void PickTarget();		// 次の移動先を決める

		private:
		float targetX_;	// 移動先（左上）
		float targetY_;
};


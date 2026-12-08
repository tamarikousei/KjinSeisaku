#pragma once
#include "Enemy.h"

// 回避学習型 : playerのよける癖を読んで、よけた先を狙う敵
class EnemyDodge : public Enemy
{
	public:
		EnemyDodge(float x, float y);	// 出現する位置
		~EnemyDodge();

		void Update() override;	// 毎フレームの動き
		void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;	// 狙う位置を返す
		AimStyle GetAimStyle() const override { return AimStyle::Lead; }	// 予告：自機から「よけた先」への矢印を出す

		void PickTarget();		// 次に移動する場所を決める

		private:
		float targetX_;	// 次に移動する場所のX座標（左上）
		float targetY_;	// 次に移動する場所のY座標（左上）
};


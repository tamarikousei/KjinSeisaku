#pragma once
#include "Enemy.h"

// 設置型：よくいるマスに居座り、全方向に撃つ（設置中は点滅して撃たない）
// 撃つたびに、自機のまわりのよくいるマスにゾーン爆撃を1つ置く
class EnemyTurret : public Enemy
{
public:
	EnemyTurret(float x, float y);
	~EnemyTurret();

	void Update() override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	void Draw() const override;	// 1枚絵 ＋ 点滅 ＋ 撃つ前の光り

	int GetRadialNum() const override;
	bool IsStationary() const override { return true; }
	int GetShotZoneNum() const override;	// 撃つたびに、よくいるマスを1つ爆撃

private:
	int handle_;
	int deployTimer_;	// 設置完了までの残り
};

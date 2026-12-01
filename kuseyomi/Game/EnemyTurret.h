#pragma once
#include "Enemy.h"

// 設置型：プレイヤーが「よくいるマス」に現れて居座り、動かずに全方向へ弾を撒く敵
// ・現れてから kDeployFrame の間は「設置中」（点滅して、まだ撃たない）＝ ここに来るぞ、の予告
// ・動かないので HP は多め
// 見た目は機械の台（素材：Alien Takeover の Spawn_Point）。1枚絵なのでアニメはなし
class EnemyTurret : public Enemy
{
public:
	EnemyTurret(float x, float y);	// 出現する位置（左上）
	~EnemyTurret();

	void Update() override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	void Draw() const override;	// 1枚絵 ＋ 設置中の点滅 ＋ 撃つ前の光り を描くので、親の描き方を上書きする

	int GetRadialNum() const override;	// 全方向に何発撃つか
	bool IsStationary() const override { return true; }	// 動かない敵（同時に何体も出さないために使う）

private:
	int handle_;		// 絵のハンドル
	int deployTimer_;	// 設置が終わるまでの残りフレーム数（0 で設置完了）
};

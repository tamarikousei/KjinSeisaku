#pragma once
#include "Enemy.h"

// ボスの攻撃
enum class BossAttack
{
	Cell,	// 狙撃：よくいるマス
	Lead,	// 回避読み：よけた先
	Radial,	// 全方向
};

// ボスの種類（区画ごとに1体）
enum class BossType
{
	Locator,	// 1：狙撃
	Tracker,	// 2：回避読み
	Fortress,	// 3：全方向
	Mirror,		// 4：狙撃と回避読みを交互
	Core,		// 5：全部を順番に
	Num,		// 種類の数（＝区画の数）
};

// ボス：左右に往復しながら決まった順番で攻撃。HP 半分で怒る
class EnemyBoss : public Enemy
{
public:
	EnemyBoss(float x, float y, BossType type);

	int GetMaxHp() const;
	const wchar_t* GetName() const;

	void Update() override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	AimStyle GetAimStyle() const override;
	int GetRadialNum() const override;
	bool IsBoss() const override { return true; }
	void OnShot() override;					// 次の攻撃へ
	unsigned int GetShotColor() const override;

	bool IsAngry() const { return isAngry_; }

protected:
	unsigned int GetBodyColor() const override;	// 怒りで赤

private:
	BossType type_;
	bool isMoveRight_;		// 右へ動く番か
	int patternIndex_;		// 攻撃の順番の何番目か
	BossAttack attack_;		// 今の攻撃
	bool isAngry_;
};
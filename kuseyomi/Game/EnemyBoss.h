#pragma once
#include "Enemy.h"

// ボスの攻撃
enum class BossAttack
{
	Cell,	// 狙撃：よくいるマス
	Lead,	// 回避読み：よけた先
	Radial,	// 全方向
};

// ボスの動き方
enum class BossMove
{
	Random,		// 上のほうのランダムな場所へ
	Hotspot,	// 自機がよくいる列の上へ（居場所を読む）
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

class LearnMap;

// ボス：上のほうを動き回りながら決まった順番で攻撃。HP 半分で怒る
class EnemyBoss : public Enemy
{
public:
	// learnMap：Hotspot の動きで使う（nullptr ならランダム）
	EnemyBoss(float x, float y, BossType type, const LearnMap* learnMap);

	int GetMaxHp() const;
	const wchar_t* GetName() const;

	void Update() override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	AimStyle GetAimStyle() const override;
	int GetRadialNum() const override;
	int GetZoneNum() const override;		// 狙撃の番だけ
	int GetExtraShots(const AimInfo& info, float outX[], float outY[]) const override;	// 回避読みの番だけ（2番目のよけ方・今いる場所）
	bool IsBoss() const override { return true; }
	void OnShot() override;					// 次の攻撃へ
	unsigned int GetShotColor() const override;

	bool IsAngry() const { return isAngry_; }

protected:
	unsigned int GetBodyColor() const override;	// 怒りで赤

private:
	void PickTarget();		// 次に動く場所を決める

	BossType type_;
	const LearnMap* learnMap_;	// 見るだけ
	float targetX_;			// 動く先（左上）
	float targetY_;
	int patternIndex_;		// 攻撃の順番の何番目か
	BossAttack attack_;		// 今の攻撃
	bool isAngry_;
};
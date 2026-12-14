#pragma once
#include "Enemy.h"

// ボスの攻撃の種類。ボスごとに決まった順番（EnemyBoss.cpp の kBossTable）で切り替わる
enum class BossAttack
{
	Cell,	// 狙撃：よくいるマスを狙う（LearnMap。狙撃型と同じ読み方）
	Lead,	// 回避読み：よけた先を狙う（DodgeMap。回避学習型と同じ読み方）
	Radial,	// 全方向：まわりにばらまく（設置型と同じ撃ち方）
};

// ボスの種類。区画ごとに1体ずつ（1区画目 = Locator … 5区画目 = Core）
// 前の区画で出てきた敵の「読み方」を、順番に1つずつ使ってくる
enum class BossType
{
	Locator,	// 1：狙撃だけ（居場所を読む）
	Tracker,	// 2：回避読みだけ（よけ方を読む）
	Fortress,	// 3：全方向だけ（動きが遅く、弾が多い）
	Mirror,		// 4：狙撃と回避読みを交互に
	Core,		// 5：ANALYZER CORE。全部を順番に
	Num,		// 種類の数（＝区画の数）
};

// ボス：今までの敵が覚えたこと（よくいる場所・よけ方）を使ってくる
// ・左右に往復しながら、種類ごとに決まった攻撃を順番に撃つ
// ・HP が半分を切ると「怒り」になり、速く・弾が多く・赤くなる
class EnemyBoss : public Enemy
{
public:
	EnemyBoss(float x, float y, BossType type);

	int GetMaxHp() const;			// 最大 HP（GameScene の HP バーに使う。種類ごとに違う）
	const wchar_t* GetName() const;	// 名前（GameScene の「WARNING」と HP バーに使う）

	void Update() override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	AimStyle GetAimStyle() const override;	// 今の攻撃に合わせて、予告の見せ方を変える
	int GetRadialNum() const override;		// 全方向の番のときだけ 0 より大きい数を返す
	bool IsBoss() const override { return true; }
	void OnShot() override;					// 撃った直後：次の攻撃へ進む
	unsigned int GetShotColor() const override;	// 今の攻撃と同じ読み方の敵と、同じ色の弾を撃つ

	bool IsAngry() const { return isAngry_; }	// 怒り（HP が半分以下）か

protected:
	unsigned int GetBodyColor() const override;	// 怒りのときだけ赤っぽくする（ふだんは絵の色のまま）

private:
	BossType type_;			// ボスの種類（表 kBossTable の何番目を使うか）
	bool isMoveRight_;		// 右に動く番か（false なら左に動く番）
	int patternIndex_;		// 今、攻撃の順番の何番目か（OnShot で次へ進む）
	BossAttack attack_;		// 今の攻撃（構えてから撃つまでは変わらない。OnShot で次へ進む）
	bool isAngry_;			// 怒り（HP が半分以下）か
};
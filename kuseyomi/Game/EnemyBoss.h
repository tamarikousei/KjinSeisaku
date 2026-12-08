#pragma once
#include "Enemy.h"

// ボスの攻撃の種類。撃つたびに 狙撃 → 回避読み → 全方向 → 狙撃… の順に切り替わる
enum class BossAttack
{
	Cell,	// 狙撃：よくいるマスを狙う（LearnMap。狙撃型と同じ読み方）
	Lead,	// 回避読み：よけた先を狙う（DodgeMap。回避学習型と同じ読み方）
	Radial,	// 全方向：まわりにばらまく（設置型と同じ撃ち方）
	Num,	// 種類の数（次の攻撃へ進むときの「一周」に使う）
};

// ボス：今までの敵が覚えたこと（よくいる場所・よけ方）を全部使ってくる
// ・左右に往復しながら、3種類の攻撃を順番に撃つ
// ・HP が半分を切ると「怒り」になり、速く・弾が多く・赤くなる
class EnemyBoss : public Enemy
{
public:
	static constexpr int kMaxHp = 100;	// 最大 HP（GameScene の HP バーでも使うので public にしている）

	EnemyBoss(float x, float y);

	void Update() override;
	void Draw() const override;
	void GetAimPos(const AimInfo& info, float& outX, float& outY) const override;
	AimStyle GetAimStyle() const override;	// 今の攻撃に合わせて、予告の見せ方を変える
	int GetRadialNum() const override;		// 全方向の番のときだけ 0 より大きい数を返す
	bool IsBoss() const override { return true; }
	void OnShot() override;					// 撃った直後：次の攻撃へ進む

	bool IsAngry() const { return isAngry_; }	// 怒り（HP が半分以下）か

private:
	bool isMoveRight_;		// 右に動く番か（false なら左に動く番）
	BossAttack attack_;		// 今の攻撃（構えてから撃つまでは変わらない。OnShot で次へ進む）
	bool isAngry_;			// 怒り（HP が半分以下）か
};
#include "DxLib.h"
#include "LearnMap.h"
#include "DodgeMap.h"
#include "../Game.h"
#include "EnemyBoss.h"

namespace
{
	constexpr int kSize = 96;  // 当たり判定の大きさ
	constexpr float kSpeed = 2.0f;	// 移動速度(px/フレーム)
	constexpr float kAngrySpeed = 3.5f;	// 怒りのときの移動速度
	constexpr float kLeftX = 100.0f;	// 左端のX座標
	constexpr float kRightX = Game::kScreenWidth - 100.0f - kSize;	// 右端のX座標（x_ は左上なので、ボスの幅も引く。1280 - 100 - 96 = 1084）

	constexpr double kBossDrawScale = 3.0;	// 絵の大きさ（1コマ 48px × 3 = 144px。ふつうの敵は ×2 = 96px）

	// 撃ち終わってから、次の構えまでのフレーム数
	// （構えのアニメ 8コマ × 6フレーム = 48 フレームは別にかかるので、1回の攻撃は 約 48 + この数）
	constexpr int kShotInterval = 20;		// ふだん：約 68 フレーム（1.1秒）に1回
	constexpr int kAngryShotInterval = 5;	// 怒り：約 53 フレーム（0.9秒）に1回

	constexpr int kRadialNum = 12;			// 全方向の弾の数（30度ずつ）
	constexpr int kAngryRadialNum = 18;		// 怒りのときの全方向の弾の数（20度ずつ）

	// 回避読み：よけた先を、自機からどのくらい離れた位置に狙うか（回避学習型の kLeadDist と同じ 80px）
	constexpr float kLeadDist = 80.0f;
}

EnemyBoss::EnemyBoss(float x, float y):
	Enemy(x, y, kSize, kMaxHp, GetColor(200, 0, 255), kSpeed),
	isMoveRight_(true),
	attack_(BossAttack::Cell),	// 最初は狙撃から
	isAngry_(false)
{
	// 見た目は狙撃型と同じ（大きさと色で見分ける）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Slitherer/slitherer_idle_and_move.png", 8);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Slitherer/slitherer_shoot.png", 8);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Slitherer/slitherer_die.png", 9);
	fireFrame_ = 5;	// 攻撃アニメの5コマ目で弾を出す
	drawScale_ = kBossDrawScale;	// ふつうの敵より大きく描く
}

void EnemyBoss::Update()
{
	if (isDead_) return;	// やられたら動かない

	// HP が半分以下になったら怒る（一度怒ったら戻らない。HP は減るだけなので、毎フレーム調べても同じ）
	if (!isAngry_ && hp_ <= kMaxHp / 2)
	{
		isAngry_ = true;
		speed_ = kAngrySpeed;	// MoveTo は speed_ を使うので、ここを変えるだけで速くなる
	}

	// ① 行き先を決める（右へ動く番なら右の端、左へ動く番なら左の端）
	float targetX;	// この関数の中だけで使う変数なので、最後に _ は付けない
	if (isMoveRight_)
	{
		targetX = kRightX;
	}
	else
	{
		targetX = kLeftX;
	}

	// ② 動く（高さは変えないので y_ を渡す） → ③ 着いたら（true が返ったら）向きを逆にする
	if (MoveTo(targetX, y_))
	{
		isMoveRight_ = !isMoveRight_;
	}
}

void EnemyBoss::Draw() const
{
	// 怒りのときは赤っぽく描く（Enemy::Draw の中の DrawRotaGraph に色が掛かる）
	if (isAngry_ && !isDying_)
	{
		SetDrawBright(255, 110, 110);
	}
	Enemy::Draw();	// 描き方そのものは親と同じ（drawScale_ で大きくなる）
	SetDrawBright(255, 255, 255);	// 必ず元に戻す！（戻さないと、ほかの絵も赤くなる）
}

void EnemyBoss::GetAimPos(const AimInfo &info, float &outX, float &outY) const
{
	if (attack_ == BossAttack::Cell)
	{
		//学習マップから、よくいるマスの真ん中をくじ引きで選ぶ
		if (info.learnMap_.PickTargetPos(outX, outY))
		{
			return;
		}
	}
	else if (attack_ == BossAttack::Lead)
	{
		// よけ方の学習から、よける向きをくじ引きで選び、その先を狙う（EnemyDodge::GetAimPos と同じ）
		float dirX, dirY;
		if (info.dodgeMap_.PickDir(dirX, dirY))
		{
			outX = info.playerX_ + dirX * kLeadDist;
			outY = info.playerY_ + dirY * kLeadDist;
			return;
		}
	}

	// まだ何も記録されていないとき・全方向の番のときは、プレイヤーの真ん中を狙う
	// （全方向の番は GetRadialNum が 0 より大きいので、GameScene はこの場所を使わない）
	outX = info.playerX_;
	outY = info.playerY_;
}

AimStyle EnemyBoss::GetAimStyle() const
{
	// 今の攻撃と同じ読み方をする敵と、同じ予告を出す
	switch (attack_)
	{
	case BossAttack::Cell:	return AimStyle::Cell;	// 狙うマスを光らせる
	case BossAttack::Lead:	return AimStyle::Lead;	// よけた先への矢印
	default:				return AimStyle::None;	// 全方向は狙う場所がないので、予告なし
	}
}

int EnemyBoss::GetRadialNum() const
{
	if (attack_ != BossAttack::Radial) return 0;	// 0 ＝「狙う場所へ1発」
	return isAngry_ ? kAngryRadialNum : kRadialNum;
}

void EnemyBoss::OnShot()
{
	// 次の攻撃へ進む（Cell=0 → Lead=1 → Radial=2 → Cell=0 …）
	// enum class は足し算できないので、いったん int にして +1 し、Num で割った余りで一周させる
	int next = (static_cast<int>(attack_) + 1) % static_cast<int>(BossAttack::Num);
	attack_ = static_cast<BossAttack>(next);

	// 次の構えまでの時間：GameScene が ResetShotTimer でふつうの敵の値（120）を入れたあとなので、ボスの値で上書きする
	shotTimer_ = isAngry_ ? kAngryShotInterval : kShotInterval;
}

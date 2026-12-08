#include "DxLib.h"
#include "LearnMap.h"
#include "../Game.h"
#include "EnemyBoss.h"

namespace
{
	constexpr int kSize = 96;  // 当たり判定の大きさ
	constexpr int kHp = 100;	// 体力
	constexpr float kSpeed = 2.0f;	// 移動速度(px/フレーム)
	constexpr float kLeftX = 100.0f;	// 左端のX座標
	constexpr float kRightX = Game::kScreenWidth - 100.0f - kSize;	// 右端のX座標（x_ は左上なので、ボスの幅も引く。1280 - 100 - 96 = 1084）
}

EnemyBoss::EnemyBoss(float x, float y):
	Enemy(x, y, kSize, kHp, GetColor(200, 0, 255), kSpeed),
	isMoveRight_(true)
{
	// 見た目は狙撃型と同じ 
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Slitherer/slitherer_idle_and_move.png", 8);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Slitherer/slitherer_shoot.png", 8);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Slitherer/slitherer_die.png", 9);
	fireFrame_ = 5;	// 攻撃アニメの5コマ目で弾を出す
}

void EnemyBoss::Update()
{
	if (isDead_) return;	// やられたら動かない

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

void EnemyBoss::GetAimPos(const AimInfo &info, float &outX, float &outY) const
{
	//学習マップから、よくいるマスの真ん中をくじ引きで選ぶ
	if(info.learnMap_.PickTargetPos(outX,outY))
	{
		return;
	}
	//まだ何も記録されてないなら、プレイヤーの真ん中を狙う
	outX = info.playerX_;
	outY = info.playerY_;
}

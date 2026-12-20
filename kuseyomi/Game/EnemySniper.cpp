#include "DxLib.h"
#include "EnemySniper.h"
#include "Enemy.h"
#include "../Random.h"
#include "../Game.h"
#include "LearnMap.h"



	EnemySniper::EnemySniper(float x, float y) :
	Enemy(x, y, 43, 3, GetColor(255, 80, 80), 2.0f)	// 43px / 赤（居場所を読む）

{
	// 見た目は Slitherer（被弾の絵はない）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Slitherer/slitherer_idle_and_move.png", 8);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Slitherer/slitherer_shoot.png", 8);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Slitherer/slitherer_die.png", 9);
	fireFrame_ = 5;	// 前に伸びるコマで撃つ

	PickTarget();
}

EnemySniper::~EnemySniper()
{

}
void EnemySniper::Update()
{
	if (isDead_) return;


	if (MoveTo(targetX_, targetY_))
	{
		PickTarget();	// 着いたら次へ
	}
}


void EnemySniper::PickTarget()
{
	// 画面内のランダムな場所
	targetX_ = Random::Float(0.0f, static_cast<float>(Game::kScreenWidth) - size_);
	targetY_ = Random::Float(0.0f, static_cast<float>(Game::kScreenHeight) - size_);
}
void EnemySniper::GetAimPos(const AimInfo &info, float &outX, float &outY) const
{
	// 自機のまわりの、よくいるマスをくじ引き
	if(info.learnMap_.PickTargetPos(info.playerX_, info.playerY_, outX, outY))
	{
		return;
	}
	// 記録なし：自機を狙う
	outX = info.playerX_;
	outY = info.playerY_;
}

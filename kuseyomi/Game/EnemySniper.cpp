#include "DxLib.h"
#include "EnemySniper.h"
#include "Enemy.h"
#include "../Random.h"
#include "../Game.h"
#include "LearnMap.h"



	EnemySniper::EnemySniper(float x, float y) : 
	Enemy(x, y, 43, 3, GetColor(255, 80, 80), 2.0f)	// 大きさ43px（絵を1.5倍→2倍にしたので 32 → 43）。色は赤（居場所を読む。予告のマスと同じ色）

{
	// 見た目は Slitherer（素材：Alien Takeover）。数字はコマ数（画像の幅 ÷ 48）
	// Slitherer には被弾の絵がないので、Hit は登録しない（当たっても移動の絵のまま）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Slitherer/slitherer_idle_and_move.png", 8);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Slitherer/slitherer_shoot.png", 8);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Slitherer/slitherer_die.png", 9);
	fireFrame_ = 5;	// 攻撃アニメ：2〜4 で赤い光をためて、5 で前に伸びるので、5 で弾を出す

	PickTarget();
}

EnemySniper::~EnemySniper()
{

}
void EnemySniper::Update()
{
	if (isDead_) return;	// やられていたら動かない
		
	// 目標の位置までの距離を求める
		
	if (MoveTo(targetX_, targetY_))
	{
		PickTarget();	// 次の目標を決める	
	}
}

	
void EnemySniper::PickTarget()
{
	targetX_ = Random::Float(0.0f, static_cast<float>(Game::kScreenWidth) - size_);	// 画面の横幅の範囲でランダムに狙う
	targetY_ = Random::Float(0.0f, static_cast<float>(Game::kScreenHeight) - size_);	// 画面の縦幅の範囲でランダムに狙う
}
void EnemySniper::GetAimPos(const AimInfo &info, float &outX, float &outY) const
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

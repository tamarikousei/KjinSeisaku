#include "EnemyDodge.h"
#include "DxLib.h"
#include "DodgeMap.h"	// よけ方の学習（PickDir で、よける向きをくじ引きする）
#include "../Random.h"
#include "../Game.h"

namespace 
{
	// 避けた先を、自機からどのくらい離れた位置に狙うか（px）
	// 自機は 4px/フレーム で歩くので、80px は約0.3秒ぶん（弾を見てからよけ始めるくらい）
	constexpr float kLeadDist = 80.0f;	// 80px先を狙う（自機の速さ4px × 20フレーム = 80px）
}  

//大きさ43px / HP3 / 色は緑（画像がないときの四角の色。赤・青と見分けるため）/ 速さ2.0px/フレーム
EnemyDodge::EnemyDodge(float x, float y)
	: Enemy(x, y, 43, 3, GetColor(80, 255, 140), 2.0f)	// 色は緑（よけ方を読む。予告の矢印と同じ色）
	, targetX_(x)
	, targetY_(y)
{
	// 見た目は Creeper（素材：Alien Takeover）。数字はコマ数（画像の幅 ÷ 48）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Creeper/creeper_run.png", 5);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Creeper/creeper_attack.png", 5);
	LoadAnim(EnemyAnim::Hit, L"date/Enemy/Creeper/creeper_hit.png", 6);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Creeper/creeper_die.png", 9);
	fireFrame_ = 2;	// 攻撃アニメ：0〜1 で縮こまって、2 で赤く飛びかかるので、2 で弾を出す

	PickTarget();	// 最初の移動先を決める
}

EnemyDodge::~EnemyDodge()
{
}

void EnemyDodge::Update()
{
	if (isDead_) return;	// やられていたら動かない（ほかの敵とそろえた）

	if (MoveTo(targetX_, targetY_))	// 目的の場所まで speed_ の速さで動く。到達したら true を返す
	{
		PickTarget();	// 次の移動先を決める
	}
}

void EnemyDodge::GetAimPos(const AimInfo &info, float &outX, float &outY) const
{
	float dirX, dirY;
	// よけ方の学習から、よける向きをくじ引きで選ぶ（まだ何も記録されていないときは false になる）
	if (info.dodgeMap_.PickDir(dirX, dirY))
	{
		// 選ばれた向きの先を狙う（自機の速さ4px/フレーム × 20フレーム = 80px）
		outX = info.playerX_ + dirX * kLeadDist;
		outY = info.playerY_ + dirY * kLeadDist;
	}
	else
	{
		// まだ何も記録されていないときは、自機の真ん中を狙う
		outX = info.playerX_;
		outY = info.playerY_;
	}
}

void EnemyDodge::PickTarget()
{
	// 次に移動する場所を、画面の中からランダムに決める（size_ を引くのは、右端・下端がはみ出さないため）
	targetX_ = Random::Float(0.0f, static_cast<float>(Game::kScreenWidth) - size_);
	targetY_ = Random::Float(0.0f, static_cast<float>(Game::kScreenHeight) - size_);
}

#include "EnemyDodge.h"
#include "DxLib.h"
#include "DodgeMap.h"
#include "../Random.h"
#include "../Game.h"

namespace
{
	constexpr float kLeadDist = 80.0f;	// よけた先の距離（自機 4px × 20フレーム）
}

// 43px / HP3 / 緑（よけ方を読む） / 2.0px
EnemyDodge::EnemyDodge(float x, float y)
	: Enemy(x, y, 43, 3, GetColor(80, 255, 140), 2.0f)
	, targetX_(x)
	, targetY_(y)
{
	// 見た目は Creeper（数字はコマ数）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Creeper/creeper_run.png", 5);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Creeper/creeper_attack.png", 5);
	LoadAnim(EnemyAnim::Hit, L"date/Enemy/Creeper/creeper_hit.png", 6);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Creeper/creeper_die.png", 9);
	fireFrame_ = 2;	// 飛びかかるコマで撃つ

	PickTarget();
}

EnemyDodge::~EnemyDodge()
{
}

void EnemyDodge::Update()
{
	if (isDead_) return;

	if (MoveTo(targetX_, targetY_))
	{
		PickTarget();	// 着いたら次へ
	}
}

void EnemyDodge::GetAimPos(const AimInfo &info, float &outX, float &outY) const
{
	float dirX, dirY;
	// よけ方をくじ引き → その先を狙う
	if (info.dodgeMap_.PickDir(dirX, dirY))
	{
		outX = info.playerX_ + dirX * kLeadDist;
		outY = info.playerY_ + dirY * kLeadDist;
	}
	else
	{
		// 記録なし：自機を狙う
		outX = info.playerX_;
		outY = info.playerY_;
	}
}

void EnemyDodge::PickTarget()
{
	// 画面内のランダムな場所（はみ出さないよう size_ を引く）
	targetX_ = Random::Float(0.0f, static_cast<float>(Game::kScreenWidth) - size_);
	targetY_ = Random::Float(0.0f, static_cast<float>(Game::kScreenHeight) - size_);
}

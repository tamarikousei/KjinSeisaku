#include "DxLib.h"
#include "EnemyNormal.h"
#include "../Random.h"
#include "../Game.h"

// 43px / HP3 / 水色（何も読まない） / 2.0px
EnemyNormal::EnemyNormal(float x, float y) :
	Enemy(x, y, 43, 3, GetColor(120, 200, 255), 2.0f)
{
	// 見た目は Walker（数字はコマ数）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Walker/walker_run.png", 6);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Walker/walker_attack.png", 6);
	LoadAnim(EnemyAnim::Hit, L"date/Enemy/Walker/walker_hit.png", 6);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Walker/walker_die.png", 9);
	fireFrame_ = 3;	// 斬るコマで撃つ

	PickTarget();
}

EnemyNormal::~EnemyNormal()
{
}

// ランダムな場所へ移動 → 着いたら次へ
void EnemyNormal::Update()
{
	if (isDead_) return;

	if (MoveTo(targetX_, targetY_))
	{
		PickTarget();
	}
}

// 画面内のランダムな場所（はみ出さないよう size_ を引く）
void EnemyNormal::PickTarget()
{
	targetX_ = Random::Float(0.0f, static_cast<float>(Game::kScreenWidth) - size_);
	targetY_ = Random::Float(0.0f, static_cast<float>(Game::kScreenHeight) - size_);
}

// 何も覚えない：今の自機を狙う
void EnemyNormal::GetAimPos(const AimInfo& info, float& outX, float& outY) const
{
	outX = info.playerX_;
	outY = info.playerY_;
}

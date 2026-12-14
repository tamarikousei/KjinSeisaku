#include "DxLib.h"
#include "EnemyNormal.h"
#include "../Random.h"	// Random::Float（ランダムな移動先を決める）
#include "../Game.h"	// Game::kScreenWidth / kScreenHeight（画面の大きさ）

// x, y : 出現する位置（左上）
// 「: Enemy(...)」で、親のコンストラクタに値を渡す
//   大きさ43px（絵を1.5倍→2倍にしたので 32 → 43） / HP3 / 色は青（狙撃型の赤と見分けるため） / 速さ2.0px/フレーム
EnemyNormal::EnemyNormal(float x, float y) :
	Enemy(x, y, 43, 3, GetColor(120, 200, 255), 2.0f)	// 色は水色（何も読まない）
{
	// 見た目は Walker（素材：Alien Takeover）。数字はコマ数（画像の幅 ÷ 48）
	LoadAnim(EnemyAnim::Move, L"date/Enemy/Walker/walker_run.png", 6);
	LoadAnim(EnemyAnim::Attack, L"date/Enemy/Walker/walker_attack.png", 6);
	LoadAnim(EnemyAnim::Hit, L"date/Enemy/Walker/walker_hit.png", 6);
	LoadAnim(EnemyAnim::Die, L"date/Enemy/Walker/walker_die.png", 9);
	fireFrame_ = 3;	// 攻撃アニメ：0〜2 で構えて、3 で斬る（赤い斬撃が出るコマ）ので、3 で弾を出す

	PickTarget();	// 最初の移動先を決める
}

EnemyNormal::~EnemyNormal()
{
}

// 毎フレームの動き（狙撃型と同じ：ランダムな場所へ移動 → 着いたら次の場所を決める）
void EnemyNormal::Update()
{
	if (isDead_) return;	// やられていたら動かない

	// MoveTo は親クラス(Enemy)の関数。目標に着いたら true が返ってくる
	if (MoveTo(targetX_, targetY_))
	{
		PickTarget();	// 次の目標を決める
	}
}

// 次に移動する場所を、画面の中からランダムに決める
// （size_ を引くのは、敵の右端・下端が画面の外にはみ出さないようにするため）
void EnemyNormal::PickTarget()
{
	targetX_ = Random::Float(0.0f, static_cast<float>(Game::kScreenWidth) - size_);
	targetY_ = Random::Float(0.0f, static_cast<float>(Game::kScreenHeight) - size_);
}

// どこを狙って撃つか
// 「何も覚えない敵」なので、学習マップは使わず、プレイヤーの“今の”真ん中をそのまま狙う
void EnemyNormal::GetAimPos(const AimInfo& info, float& outX, float& outY) const
{
	outX = info.playerX_;	// プレイヤーの真ん中のX
	outY = info.playerY_;	// プレイヤーの真ん中のY
}

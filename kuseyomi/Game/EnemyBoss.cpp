#include "DxLib.h"
#include "LearnMap.h"
#include "DodgeMap.h"
#include "../Game.h"
#include "EnemyBoss.h"

namespace
{
	constexpr int kSize = 96;  // 当たり判定
	constexpr float kLeftX = 100.0f;	// 往復の左端
	constexpr float kRightX = Game::kScreenWidth - 100.0f - kSize;	// 往復の右端

	constexpr int kBossFrameSize = 72;		// 1コマの大きさ
	constexpr double kBossDrawScale = 2.0;	// 描く倍率

	// 撃ってから次の構えまで（構えアニメ 48 フレームは別）
	constexpr int kShotInterval = 20;		// ふだん
	constexpr int kAngryShotInterval = 5;	// 怒り

	constexpr float kLeadDist = 80.0f;	// 回避読み：よけた先の距離

	constexpr int kPatternMax = 3;	// 攻撃の順番の最大の長さ

	// ボス1体分の設定
	struct BossData
	{
		const wchar_t* name;	// 表示名
		const wchar_t* file;	// 絵のファイル名の頭
		int hp;
		float speed;
		float angrySpeed;
		int radialNum;			// 全方向の弾数
		int angryRadialNum;
		int patternNum;			// 攻撃の順番の長さ
		BossAttack pattern[kPatternMax];	// 攻撃の順番
	};

	// ボスの表（BossType の順。調整はここだけ）
	constexpr BossData kBossTable[static_cast<int>(BossType::Num)] =
	{
		// 名前              絵           HP   速さ  怒り  全方向 怒り  数  攻撃の順番
		{ L"LOCATOR",       L"locator",   40, 2.0f, 3.0f,  0,  0, 1, { BossAttack::Cell } },
		{ L"TRACKER",       L"tracker",   50, 2.5f, 3.5f,  0,  0, 1, { BossAttack::Lead } },
		{ L"FORTRESS",      L"fortress",  60, 1.0f, 1.8f, 16, 18, 1, { BossAttack::Radial } },
		{ L"MIRROR",        L"mirror",    75, 2.5f, 3.5f,  0,  0, 2, { BossAttack::Cell, BossAttack::Lead } },
		{ L"ANALYZER CORE", L"core",     100, 2.0f, 3.5f, 12, 18, 3, { BossAttack::Cell, BossAttack::Lead, BossAttack::Radial } },
	};

	const BossData& GetData(BossType type)
	{
		return kBossTable[static_cast<int>(type)];
	}
}

EnemyBoss::EnemyBoss(float x, float y, BossType type):
	Enemy(x, y, kSize, GetData(type).hp, GetColor(200, 0, 255), GetData(type).speed),
	type_(type),
	isMoveRight_(true),
	patternIndex_(0),
	attack_(GetData(type).pattern[0]),
	isAngry_(false)
{
	// 例：date/Enemy/Boss/locator_move.png
	const std::wstring base = std::wstring(L"date/Enemy/Boss/") + GetData(type).file;
	LoadAnim(EnemyAnim::Move, base + L"_move.png", 8, kBossFrameSize);
	LoadAnim(EnemyAnim::Attack, base + L"_attack.png", 8, kBossFrameSize);
	LoadAnim(EnemyAnim::Die, base + L"_die.png", 9, kBossFrameSize);
	fireFrame_ = 5;	// 5コマ目で撃つ
	drawScale_ = kBossDrawScale;
}

int EnemyBoss::GetMaxHp() const
{
	return GetData(type_).hp;
}

const wchar_t* EnemyBoss::GetName() const
{
	return GetData(type_).name;
}

void EnemyBoss::Update()
{
	if (isDead_) return;

	// HP 半分以下で怒る（戻らない）
	if (!isAngry_ && hp_ <= GetMaxHp() / 2)
	{
		isAngry_ = true;
		speed_ = GetData(type_).angrySpeed;
	}

	// 左右の端を往復
	float targetX;
	if (isMoveRight_)
	{
		targetX = kRightX;
	}
	else
	{
		targetX = kLeftX;
	}

	if (MoveTo(targetX, y_))
	{
		isMoveRight_ = !isMoveRight_;	// 着いたら折り返す
	}
}

unsigned int EnemyBoss::GetBodyColor() const
{
	// 怒りは赤
	if (isAngry_ && !isDying_)
	{
		return GetColor(255, 110, 110);
	}
	return GetColor(255, 255, 255);	// 白 ＝ 絵の色そのまま
}

unsigned int EnemyBoss::GetShotColor() const
{
	// 同じ読み方の敵と同じ色
	switch (attack_)
	{
	case BossAttack::Cell:	return GetColor(255, 80, 80);	// 赤：居場所
	case BossAttack::Lead:	return GetColor(80, 255, 140);	// 緑：よけ方
	default:				return GetColor(255, 170, 60);	// オレンジ：全方向
	}
}

void EnemyBoss::GetAimPos(const AimInfo &info, float &outX, float &outY) const
{
	if (attack_ == BossAttack::Cell)
	{
		// よくいるマスを狙う
		if (info.learnMap_.PickTargetPos(outX, outY))
		{
			return;
		}
	}
	else if (attack_ == BossAttack::Lead)
	{
		// よけた先を狙う
		float dirX, dirY;
		if (info.dodgeMap_.PickDir(dirX, dirY))
		{
			outX = info.playerX_ + dirX * kLeadDist;
			outY = info.playerY_ + dirY * kLeadDist;
			return;
		}
	}

	// 記録なし・全方向の番：自機を狙う
	outX = info.playerX_;
	outY = info.playerY_;
}

AimStyle EnemyBoss::GetAimStyle() const
{
	switch (attack_)
	{
	case BossAttack::Cell:	return AimStyle::Cell;
	case BossAttack::Lead:	return AimStyle::Lead;
	default:				return AimStyle::None;	// 全方向は予告なし
	}
}

int EnemyBoss::GetRadialNum() const
{
	if (attack_ != BossAttack::Radial) return 0;
	return isAngry_ ? GetData(type_).angryRadialNum : GetData(type_).radialNum;
}

void EnemyBoss::OnShot()
{
	// 次の攻撃へ（patternNum で一周）
	const BossData& data = GetData(type_);
	patternIndex_ = (patternIndex_ + 1) % data.patternNum;
	attack_ = data.pattern[patternIndex_];

	// GameScene が入れた値をボス用に上書き
	shotTimer_ = isAngry_ ? kAngryShotInterval : kShotInterval;
}

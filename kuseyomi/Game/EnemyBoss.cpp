#include "DxLib.h"
#include "LearnMap.h"
#include "DodgeMap.h"
#include "../Game.h"
#include "../Random.h"
#include "EnemyBoss.h"

namespace
{
	constexpr int kSize = 96;  // 当たり判定

	// 動ける範囲（左上の座標）
	constexpr float kMoveLeft = 100.0f;
	constexpr float kMoveRight = Game::kScreenWidth - 100.0f - kSize;
	constexpr float kMoveTop = 40.0f;
	constexpr float kMoveBottom = 200.0f;	// これより下には来ない（体当たりを理不尽にしない）

	constexpr int kBossFrameSize = 72;		// 1コマの大きさ
	constexpr double kBossDrawScale = 2.0;	// 描く倍率

	// 撃ってから次の構えまで（構えアニメ 48 フレームは別）
	constexpr int kShotInterval = 20;		// ふだん
	constexpr int kAngryShotInterval = 5;	// 怒り

	constexpr int kZoneNum = 2;			// 狙撃のときに光らせるマスの数
	constexpr int kAngryZoneNum = 3;	// 怒り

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
		BossMove move;			// 動き方
	};

	// ボスの表（BossType の順。調整はここだけ）
	constexpr BossData kBossTable[static_cast<int>(BossType::Num)] =
	{
		// 名前              絵           HP   速さ  怒り  全方向 怒り  数  攻撃の順番                                                 動き方
		{ L"LOCATOR",       L"locator",   40, 2.0f, 3.0f,  0,  0, 1, { BossAttack::Cell },                                         BossMove::Hotspot },
		{ L"TRACKER",       L"tracker",   50, 2.5f, 3.5f,  0,  0, 1, { BossAttack::Lead },                                         BossMove::Random },
		{ L"FORTRESS",      L"fortress",  60, 1.0f, 1.8f, 16, 18, 1, { BossAttack::Radial },                                       BossMove::Random },
		{ L"MIRROR",        L"mirror",    75, 2.5f, 3.5f,  0,  0, 2, { BossAttack::Cell, BossAttack::Lead },                       BossMove::Random },
		{ L"ANALYZER CORE", L"core",     100, 2.0f, 3.5f, 12, 18, 3, { BossAttack::Cell, BossAttack::Lead, BossAttack::Radial },   BossMove::Random },
	};

	const BossData& GetData(BossType type)
	{
		return kBossTable[static_cast<int>(type)];
	}
}

EnemyBoss::EnemyBoss(float x, float y, BossType type, const LearnMap* learnMap):
	Enemy(x, y, kSize, GetData(type).hp, GetColor(200, 0, 255), GetData(type).speed),
	type_(type),
	learnMap_(learnMap),
	targetX_(x),
	targetY_(y),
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

	PickTarget();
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

	if (MoveTo(targetX_, targetY_))
	{
		PickTarget();	// 着いたら次へ
	}
}

void EnemyBoss::PickTarget()
{
	// 高さはどの動き方でもランダム
	targetY_ = Random::Float(kMoveTop, kMoveBottom);

	// Hotspot：自機が一番よくいるマスの列の上へ（記録がなければランダム）
	float hotX, hotY;
	if (GetData(type_).move == BossMove::Hotspot &&
		learnMap_ != nullptr && learnMap_->GetHottestPos(hotX, hotY))
	{
		targetX_ = hotX - kSize / 2.0f;	// マスの真ん中にボスの真ん中を合わせる
		if (targetX_ < kMoveLeft) targetX_ = kMoveLeft;
		if (targetX_ > kMoveRight) targetX_ = kMoveRight;
		return;
	}

	targetX_ = Random::Float(kMoveLeft, kMoveRight);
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
		// 自機のまわりの、よくいるマスを狙う
		if (info.learnMap_.PickTargetPos(info.playerX_, info.playerY_, outX, outY))
		{
			return;
		}
	}
	else if (attack_ == BossAttack::Lead)
	{
		// 本命：一番よくよける向きの先（予告する弾）
		float dirX[1], dirY[1];
		if (info.dodgeMap_.PickTopDirs(1, dirX, dirY) > 0)
		{
			float lead = CalcLeadDist(info);
			outX = info.playerX_ + dirX[0] * lead;
			outY = info.playerY_ + dirY[0] * lead;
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

int EnemyBoss::GetExtraShots(const AimInfo& info, float outX[], float outY[]) const
{
	if (attack_ != BossAttack::Lead) return 0;

	float dirX[2], dirY[2];
	int dirNum = info.dodgeMap_.PickTopDirs(2, dirX, dirY);
	if (dirNum == 0) return 0;	// 記録なし：本命の弾が自機を狙うので足さない

	int num = 0;

	// 2番目によくよける向きの先
	if (dirNum >= 2)
	{
		float lead = CalcLeadDist(info);
		outX[num] = info.playerX_ + dirX[1] * lead;
		outY[num] = info.playerY_ + dirY[1] * lead;
		num++;
	}

	// 今いる場所（よけなかったとき用）
	outX[num] = info.playerX_;
	outY[num] = info.playerY_;
	num++;

	return num;
}

int EnemyBoss::GetZoneNum() const
{
	if (attack_ != BossAttack::Cell) return 0;
	return isAngry_ ? kAngryZoneNum : kZoneNum;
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

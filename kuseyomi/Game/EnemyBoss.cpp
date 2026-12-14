#include "DxLib.h"
#include "LearnMap.h"
#include "DodgeMap.h"
#include "../Game.h"
#include "EnemyBoss.h"

namespace
{
	constexpr int kSize = 96;  // 当たり判定の大きさ
	constexpr float kLeftX = 100.0f;	// 左端のX座標
	constexpr float kRightX = Game::kScreenWidth - 100.0f - kSize;	// 右端のX座標（x_ は左上なので、ボスの幅も引く。1280 - 100 - 96 = 1084）

	constexpr int kBossFrameSize = 72;		// ボスの絵の1コマの大きさ(px)。ふつうの敵は 48
	constexpr double kBossDrawScale = 2.0;	// 絵の大きさ（1コマ 72px × 2 = 144px。ふつうの敵は 48px × 2 = 96px）

	// 撃ち終わってから、次の構えまでのフレーム数
	// （構えのアニメ 8コマ × 6フレーム = 48 フレームは別にかかるので、1回の攻撃は 約 48 + この数）
	constexpr int kShotInterval = 20;		// ふだん：約 68 フレーム（1.1秒）に1回
	constexpr int kAngryShotInterval = 5;	// 怒り：約 53 フレーム（0.9秒）に1回

	// 回避読み：よけた先を、自機からどのくらい離れた位置に狙うか（回避学習型の kLeadDist と同じ 80px）
	constexpr float kLeadDist = 80.0f;

	constexpr int kPatternMax = 3;	// 攻撃の順番の、いちばん長いもの（Core の 狙撃→回避読み→全方向）

	// ボス1体ぶんの設定
	struct BossData
	{
		const wchar_t* name;	// 画面に出す名前
		const wchar_t* file;	// 絵のファイル名の頭（"locator" なら locator_move.png など）
		int hp;					// 最大 HP
		float speed;			// 移動速度(px/フレーム)
		float angrySpeed;		// 怒りのときの移動速度
		int radialNum;			// 全方向の弾の数（全方向を使わないボスは 0）
		int angryRadialNum;		// 怒りのときの全方向の弾の数
		int patternNum;			// 攻撃の順番の長さ（pattern の何個目までを使うか）
		BossAttack pattern[kPatternMax];	// 攻撃の順番（撃つたびに次へ進み、patternNum 個で一周する）
	};

	// ボスの表（BossType の順番に並べる。1区画目 = 0 番）
	// 数字を変えて調整するときは、ここだけ触ればいい
	constexpr BossData kBossTable[static_cast<int>(BossType::Num)] =
	{
		// 名前              絵           HP   速さ  怒り  全方向 怒り  数  攻撃の順番
		{ L"LOCATOR",       L"locator",   40, 2.0f, 3.0f,  0,  0, 1, { BossAttack::Cell } },
		{ L"TRACKER",       L"tracker",   50, 2.5f, 3.5f,  0,  0, 1, { BossAttack::Lead } },
		{ L"FORTRESS",      L"fortress",  60, 1.0f, 1.8f, 16, 18, 1, { BossAttack::Radial } },
		{ L"MIRROR",        L"mirror",    75, 2.5f, 3.5f,  0,  0, 2, { BossAttack::Cell, BossAttack::Lead } },
		{ L"ANALYZER CORE", L"core",     100, 2.0f, 3.5f, 12, 18, 3, { BossAttack::Cell, BossAttack::Lead, BossAttack::Radial } },
	};

	// 種類から、表の1行を取り出す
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
	attack_(GetData(type).pattern[0]),	// 最初は順番の1番目から
	isAngry_(false)
{
	// 絵は種類ごとに専用のもの（例：date/Enemy/Boss/locator_move.png）。1コマ 72px なので kBossFrameSize を渡す
	const std::wstring base = std::wstring(L"date/Enemy/Boss/") + GetData(type).file;
	LoadAnim(EnemyAnim::Move, base + L"_move.png", 8, kBossFrameSize);
	LoadAnim(EnemyAnim::Attack, base + L"_attack.png", 8, kBossFrameSize);
	LoadAnim(EnemyAnim::Die, base + L"_die.png", 9, kBossFrameSize);
	fireFrame_ = 5;	// 攻撃アニメの5コマ目で弾を出す
	drawScale_ = kBossDrawScale;	// ふつうの敵より大きく描く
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
	if (isDead_) return;	// やられたら動かない

	// HP が半分以下になったら怒る（一度怒ったら戻らない。HP は減るだけなので、毎フレーム調べても同じ）
	if (!isAngry_ && hp_ <= GetMaxHp() / 2)
	{
		isAngry_ = true;
		speed_ = GetData(type_).angrySpeed;	// MoveTo は speed_ を使うので、ここを変えるだけで速くなる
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

// 描き方は親（Enemy::Draw）と同じ。体の色だけここで決める
unsigned int EnemyBoss::GetBodyColor() const
{
	// 怒りのときは赤っぽく描く
	if (isAngry_ && !isDying_)
	{
		return GetColor(255, 110, 110);
	}
	return GetColor(255, 255, 255);	// 白 ＝ 絵の色をそのまま（ボスの絵は専用に描いたので、色を掛けない）
}

unsigned int EnemyBoss::GetShotColor() const
{
	// 今の攻撃と同じ読み方をする敵と、同じ色にする（色を見れば、何を読まれたかがわかる）
	switch (attack_)
	{
	case BossAttack::Cell:	return GetColor(255, 80, 80);	// 赤：居場所を読む（狙撃型と同じ）
	case BossAttack::Lead:	return GetColor(80, 255, 140);	// 緑：よけ方を読む（回避学習型と同じ）
	default:				return GetColor(255, 170, 60);	// オレンジ：全方向（設置型と同じ）
	}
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
	return isAngry_ ? GetData(type_).angryRadialNum : GetData(type_).radialNum;
}

void EnemyBoss::OnShot()
{
	// 次の攻撃へ進む。順番の長さ（patternNum）で割った余りで一周させる
	// 例：MIRROR（長さ2）なら 0 → 1 → 0 → 1 …、LOCATOR（長さ1）ならずっと 0
	const BossData& data = GetData(type_);
	patternIndex_ = (patternIndex_ + 1) % data.patternNum;
	attack_ = data.pattern[patternIndex_];

	// 次の構えまでの時間：GameScene が ResetShotTimer でふつうの敵の値（120）を入れたあとなので、ボスの値で上書きする
	shotTimer_ = isAngry_ ? kAngryShotInterval : kShotInterval;
}

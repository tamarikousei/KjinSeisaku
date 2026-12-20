#include <DxLib.h>
#include "Enemy.h"
#include "../Random.h"
#include "../ImageManager.h"
#include "../Game.h"
#include <algorithm>
#include <cmath>

namespace
{
	// 最初に撃つまでのフレーム数（敵ごとにランダム）
	constexpr int kFirstShotMin = 30;	// 0.5秒
	constexpr int kFirstShotMax = 90;	// 1.5秒
	constexpr int kDeathFrame = 36;	// やられアニメのフレーム数（9コマ × 4）
	constexpr int kOpaque = 255;	// 不透明

	constexpr double kDrawScale = Game::kCharaScale;	// 描く倍率（子クラスで変更可）
	constexpr int kAnimInterval = 6;		// コマ送りの間隔

	// 縁取り（背景に溶けないように、種類の色で外側を光らせる）
	constexpr int kOutlineWidth = 2;	// 縁の太さ（px）
	constexpr int kOutlineDirNum = 8;	// ずらす方向の数
	constexpr int kOutlineDirX[kOutlineDirNum] = { -1, 0, 1, -1, 1, -1, 0, 1 };
	constexpr int kOutlineDirY[kOutlineDirNum] = { -1, -1, -1, 0, 0, 1, 1, 1 };

	// 先読みの距離（CalcLeadDist）
	constexpr float kLeadMin = 60.0f;	// 近いときも最低これだけ先
	constexpr float kLeadMax = 180.0f;	// 遠いときもこれ以上は先にしない（ずっと動き続けるとは限らない）
}

Enemy::Enemy(float x, float y, int size, int hp, unsigned int color, float speed) :
	x_(x),
	y_(y),
	size_(size),
	hp_(hp),
	color_(color),
	isDead_(false),
	isDying_(false),
	deathTimer_(kDeathFrame),
	shotTimer_(Random::Int(kFirstShotMin, kFirstShotMax)),
	speed_(speed),
	anim_(EnemyAnim::Move),
	animTimer_(0),
	isLeft_(false),
	drawScale_(kDrawScale),
	fireFrame_(0),
	hasFired_(false),
	hasAim_(false),
	aimX_(0.0f),
	aimY_(0.0f),
	aimFromX_(0.0f),
	aimFromY_(0.0f)
{
}

void Enemy::TickShotTimer()
{
	if (IsAttacking()) return;	// 攻撃アニメ中は止める

	if (shotTimer_ > 0)
	{
		shotTimer_--;
		return;
	}

	// タイマー0：攻撃アニメを始める（被弾中は待つ）
	if (anim_ == EnemyAnim::Hit) return;
	if (HasAnim(EnemyAnim::Attack))
	{
		PlayAnim(EnemyAnim::Attack);
		hasFired_ = false;
	}
}

bool Enemy::IsReadyToShoot() const
{
	if (isDead_ || isDying_) return false;

	// 攻撃の絵がない敵：タイマー0で撃つ
	if (!HasAnim(EnemyAnim::Attack)) return shotTimer_ <= 0;

	// 攻撃アニメが発射のコマまで来たら撃つ（1回だけ）
	return IsAttacking() && !hasFired_ && animTimer_ / kAnimInterval >= fireFrame_;
}

void Enemy::ResetShotTimer(int frame)
{
	shotTimer_ = frame;
	hasFired_ = true;	// この攻撃ではもう撃った
}

void Enemy::LockAim(float aimX, float aimY, float fromX, float fromY)
{
	hasAim_ = true;
	aimX_ = aimX;
	aimY_ = aimY;
	aimFromX_ = fromX;
	aimFromY_ = fromY;
}

void Enemy::FaceTo(float targetX)
{
	isLeft_ = targetX < x_ + size_ / 2;	// 相手が左なら左向き
}

bool Enemy::MoveTo(float targetX, float targetY)
{
	if (IsAttacking()) return false;	// 攻撃中は止まる

	float dx = targetX -x_;
	float dy = targetY - y_;

	// 動く向きに絵を向ける
	if (dx < 0.0f) isLeft_ = true;
	if (dx > 0.0f) isLeft_ = false;

	float dist = sqrtf(dx * dx + dy * dy);
	if (dist <= speed_)
	{
		x_ = targetX;
		y_ = targetY;
		return true;
	}
		x_ += dx / dist * speed_;
		y_ += dy / dist * speed_;
		return false;
}

float Enemy::CalcLeadDist(const AimInfo& info) const
{
	// 弾が届くまでのフレーム数 ＝ 距離 ÷ 弾の速さ
	float dx = info.playerX_ - (x_ + size_ / 2.0f);
	float dy = info.playerY_ - (y_ + size_ / 2.0f);
	float travelFrame = sqrtf(dx * dx + dy * dy) / info.shotSpeed_;

	// その間に自機が動ける距離
	float lead = info.playerSpeed_ * travelFrame;
	return std::clamp(lead, kLeadMin, kLeadMax);
}

void Enemy::UpdateDying()
{
	if (!isDying_) return;

	deathTimer_--;

	if (deathTimer_ <= 0)
	{
		isDead_ = true;
		isDying_ = false;
	}
}

void Enemy::UpdateAnim()
{
	animTimer_++;

	// 攻撃・被弾は1回だけ流して、移動に戻す
	if (anim_ == EnemyAnim::Attack || anim_ == EnemyAnim::Hit)
	{
		int frameNum = static_cast<int>(animHandles_[static_cast<int>(anim_)].size());
		if (animTimer_ / kAnimInterval >= frameNum)
		{
			PlayAnim(EnemyAnim::Move);
		}
	}
}

void Enemy::Draw() const
{
	if (isDead_) return;

	// やられ中は後半だけ薄くする
	int alpha = kOpaque;
	if (isDying_)
	{
		// (std::min) は windows.h の min マクロよけ
		alpha = (std::min)(kOpaque, static_cast<int>(kOpaque * deathTimer_ * 2 / static_cast<float>(kDeathFrame)));
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

	int handle = GetAnimHandle();
	if (handle != -1)
	{
		int r, g, b;
		GetColor2(GetBodyColor(), &r, &g, &b);

		// 当たり判定の真ん中に絵の真ん中を合わせる
		int centerX = static_cast<int>(x_ + size_ / 2);
		int centerY = static_cast<int>(y_ + size_ / 2);

		// 縁取り：絵を黒(×0)にして種類の色を足す → 一色の影絵。8方向にずらして描く
		SetDrawBright(0, 0, 0);
		SetDrawAddColor(r, g, b);
		for (int i = 0; i < kOutlineDirNum; i++)
		{
			DrawRotaGraph(centerX + kOutlineDirX[i] * kOutlineWidth, centerY + kOutlineDirY[i] * kOutlineWidth,
				drawScale_, 0.0, handle, true, isLeft_);
		}
		SetDrawAddColor(0, 0, 0);	// 必ず戻す

		// 本体：元の色のまま描いて、加算でもう1回重ねて明るさ2倍（影や模様は残る）
		SetDrawBright(255, 255, 255);
		DrawRotaGraph(centerX, centerY, drawScale_, 0.0, handle, true, isLeft_);	// isLeft_ で左右反転
		SetDrawBlendMode(DX_BLENDMODE_ADD, alpha);
		DrawRotaGraph(centerX, centerY, drawScale_, 0.0, handle, true, isLeft_);
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);	// 戻す
	}
	else
	{
		// 画像がないときは四角
		DrawBox(static_cast<int>(x_), static_cast<int>(y_),
			static_cast<int>(x_) + size_, static_cast<int>(y_) + size_,
			color_, true);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Enemy::OnHit(int damage)
{
	if (isDead_ || isDying_) return;

	hp_ -= damage;
	if (hp_ <= 0)
	{
		hp_ = 0;
		isDying_ = true;
		return;
	}

	// 生きていれば被弾アニメ
	if (HasAnim(EnemyAnim::Hit))
	{
		PlayAnim(EnemyAnim::Hit);
	}
}

void Enemy::LoadAnim(EnemyAnim type, const std::wstring& path, int frameNum, int frameSize)
{
	std::vector<int>& list = animHandles_[static_cast<int>(type)];
	list.assign(frameNum, -1);

	// ImageManager が同じ画像を使い回す
	if (!ImageManager::GetInstance().LoadDiv(path, frameNum, frameNum, 1, frameSize, frameSize, list.data()))
	{
		list.clear();	// 失敗 → 「絵なし」扱い
	}
}

void Enemy::PlayAnim(EnemyAnim type)
{
	anim_ = type;
	animTimer_ = 0;
}

bool Enemy::HasAnim(EnemyAnim type) const
{
	return !animHandles_[static_cast<int>(type)].empty();
}

int Enemy::GetAnimHandle() const
{
	// やられ中：残り時間に合わせてやられアニメを進める
	if (isDying_ && HasAnim(EnemyAnim::Die))
	{
		const std::vector<int>& list = animHandles_[static_cast<int>(EnemyAnim::Die)];
		int frameNum = static_cast<int>(list.size());
		int index = (kDeathFrame - deathTimer_) * frameNum / kDeathFrame;
		return list[std::clamp(index, 0, frameNum - 1)];
	}

	// 今のアニメの絵がなければ移動の絵
	EnemyAnim type = HasAnim(anim_) ? anim_ : EnemyAnim::Move;
	if (!HasAnim(type)) return -1;

	const std::vector<int>& list = animHandles_[static_cast<int>(type)];
	int frameNum = static_cast<int>(list.size());
	int index = animTimer_ / kAnimInterval;

	if (type == EnemyAnim::Move)
	{
		index %= frameNum;	// 移動はループ
	}
	else
	{
		index = (std::min)(index, frameNum - 1);	// 攻撃・被弾は最後のコマで止める
	}
	return list[index];
}

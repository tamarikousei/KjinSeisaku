#include <DxLib.h>
#include "Enemy.h"
#include "../Random.h"
#include "../ImageManager.h"
#include "../Game.h"
#include <algorithm>
#include <cmath>

namespace
{
	// 出てきてから最初に撃つまでのフレーム数（ランダムにして、敵ごとにタイミングをずらす）
	constexpr int kFirstShotMin = 30;	// 0.5秒
	constexpr int kFirstShotMax = 90;	// 1.5秒
	constexpr int kDeathFrame = 36;	// やられたときのアニメにかけるフレーム数（やられの絵 9コマ × 4フレーム）
	constexpr int kOpaque = 255;	// 透明度（255で不透明）

	constexpr double kDrawScale = Game::kCharaScale;	// 描く大きさのふだんの値（自機と同じく Game.h で決めた倍率。子クラスで drawScale_ を変えられる）
	constexpr int kAnimInterval = 6;		// 移動・攻撃・被弾のコマを切り替える間隔（フレーム数）

	// 縁取り（背景に溶けないように、種類の色で外側を光らせる）
	constexpr int kOutlineWidth = 2;	// 縁の太さ（px）
	constexpr int kOutlineDirNum = 8;	// ずらす方向の数
	constexpr int kOutlineDirX[kOutlineDirNum] = { -1, 0, 1, -1, 1, -1, 0, 1 };
	constexpr int kOutlineDirY[kOutlineDirNum] = { -1, -1, -1, 0, 0, 1, 1, 1 };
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
	if (IsAttacking()) return;	// 攻撃アニメ中はタイマーを止める（アニメが終わってから次を数える）

	if (shotTimer_ > 0)
	{
		shotTimer_--;
		return;
	}

	// ここに来たら、タイマーが0：攻撃アニメ（構え）を始める
	// 被弾のアニメ中は、それが終わってから始める
	if (anim_ == EnemyAnim::Hit) return;
	if (HasAnim(EnemyAnim::Attack))
	{
		PlayAnim(EnemyAnim::Attack);
		hasFired_ = false;
	}
}

bool Enemy::IsReadyToShoot() const
{
	if (isDead_ || isDying_) return false;	// やられていたら撃たない

	// 攻撃の絵がない敵は、今までどおり「タイマーが0なら撃てる」
	if (!HasAnim(EnemyAnim::Attack)) return shotTimer_ <= 0;

	// 攻撃アニメ中で、まだ撃っていなくて、発射のコマまで来ていたら撃てる
	// 例：fireFrame_=3・kAnimInterval=6 なら、アニメが始まって 18 フレーム目に撃つ
	return IsAttacking() && !hasFired_ && animTimer_ / kAnimInterval >= fireFrame_;
}

void Enemy::ResetShotTimer(int frame)
{
	shotTimer_ = frame;
	hasFired_ = true;	// この攻撃ではもう撃った（アニメの残りのコマを流しても、もう撃たない）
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
	// 敵の真ん中より左なら左を向く
	isLeft_ = targetX < x_ + size_ / 2;
}

bool Enemy::MoveTo(float targetX, float targetY)
{
	// 攻撃アニメ中は、その場で止まる（腕を振りながら滑っていくと変なので）
	if (IsAttacking()) return false;

	float dx = targetX -x_;
	float dy = targetY - y_;

	// 動く向きで、絵の向きを決める（0 のときは前の向きのまま）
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

	// 攻撃・被弾は「1回だけ」流すアニメ。最後のコマまで行ったら移動に戻す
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
	if (isDead_) return;	// やられていたら描かない

	// やられ中は、後半だけ透明度を下げて描く（前半はやられのアニメがよく見えるように不透明のまま）
	// 例：kDeathFrame=36 のとき、deathTimer_ が 36〜18 は 255、9 で 127、0 で 0
	int alpha = kOpaque;
	if (isDying_)
	{
		// (std::min) とカッコで囲むのは、DxLib が読み込む windows.h の min マクロとぶつからないようにするため
		alpha = (std::min)(kOpaque, static_cast<int>(kOpaque * deathTimer_ * 2 / static_cast<float>(kDeathFrame)));
	}

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

	int handle = GetAnimHandle();
	if (handle != -1)
	{
		int r, g, b;
		GetColor2(GetBodyColor(), &r, &g, &b);

		// 当たり判定の四角（左上 x_, y_ / 大きさ size_）の真ん中に、絵の真ん中を合わせて描く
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
		SetDrawAddColor(0, 0, 0);	// 必ず元に戻す！

		// 本体：敵の種類の色を絵に掛ける（絵の明るいところが、その色になる）
		SetDrawBright(r, g, b);
		DrawRotaGraph(centerX, centerY, drawScale_, 0.0, handle, true, isLeft_);	// 左向きなら反転する

		SetDrawBright(255, 255, 255);	// 必ず元に戻す！（戻さないと、ほかの絵にも色が付く）
	}
	else
	{
		// 画像がないとき（読み込み失敗など）は、今までどおり四角を描く
		DrawBox(static_cast<int>(x_), static_cast<int>(y_),
			static_cast<int>(x_) + size_, static_cast<int>(y_) + size_,
			color_, true);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void Enemy::OnHit(int damage)
{
	if (isDead_ || isDying_) return;	// すでにやられていたら何もしない

	hp_ -= damage;
	if (hp_ <= 0)
	{
		hp_ = 0;
		isDying_ = true;
		return;
	}

	// まだ生きているときだけ、被弾のアニメを流す（被弾の絵がない敵は、移動のまま）
	if (HasAnim(EnemyAnim::Hit))
	{
		PlayAnim(EnemyAnim::Hit);
	}
}

void Enemy::LoadAnim(EnemyAnim type, const std::wstring& path, int frameNum, int frameSize)
{
	// コマの数だけ -1 で埋めた箱を用意して、そこにハンドルを入れてもらう
	std::vector<int>& list = animHandles_[static_cast<int>(type)];
	list.assign(frameNum, -1);

	// 自機と同じく ImageManager にまかせる（同じ画像は1回しか読まないので、敵が何体出ても大丈夫）
	if (!ImageManager::GetInstance().LoadDiv(path, frameNum, frameNum, 1, frameSize, frameSize, list.data()))
	{
		list.clear();	// 失敗したら空にして「この画像はない」扱いにする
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
	// やられ中：やられのアニメを、deathTimer_ の進み具合に合わせて流す
	// 例：9コマ・kDeathFrame=36 のとき、経過 0〜3 フレームが 0コマ目、32〜35 フレームが 8コマ目
	if (isDying_ && HasAnim(EnemyAnim::Die))
	{
		const std::vector<int>& list = animHandles_[static_cast<int>(EnemyAnim::Die)];
		int frameNum = static_cast<int>(list.size());
		int index = (kDeathFrame - deathTimer_) * frameNum / kDeathFrame;
		return list[std::clamp(index, 0, frameNum - 1)];
	}

	// 今のアニメの絵がなければ、移動の絵を使う
	EnemyAnim type = HasAnim(anim_) ? anim_ : EnemyAnim::Move;
	if (!HasAnim(type)) return -1;	// 移動の絵もなければ「画像なし」

	const std::vector<int>& list = animHandles_[static_cast<int>(type)];
	int frameNum = static_cast<int>(list.size());
	int index = animTimer_ / kAnimInterval;

	if (type == EnemyAnim::Move)
	{
		index %= frameNum;	// 移動はくり返す（最後のコマの次は 0 に戻る）
	}
	else
	{
		index = (std::min)(index, frameNum - 1);	// 攻撃・被弾は最後のコマで止める
	}
	return list[index];
}

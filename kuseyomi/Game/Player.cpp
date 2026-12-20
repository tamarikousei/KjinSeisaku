#include <DxLib.h>
#include <cmath>
#include <string>
#include "Player.h"
#include "../Vec2.h"
#include "../Game.h"
#include "../ImageManager.h"
#include "../Input.h"

namespace
{
	constexpr int kSize = 20;	// 当たり判定
	constexpr double kDrawSize = Game::kCharaScale;	// 描く倍率

	// ---- 銃（18×14 の右向きの絵） ----
	constexpr float kGunHoldDist = 6.0f;	// 体の真ん中 → 手
	constexpr int kGunGripX = 4;			// 絵の中のグリップ（回す中心）
	constexpr int kGunGripY = 7;
	constexpr int kGunMuzzleX = 17;			// 絵の中の銃口
	// 体の真ん中 → 銃口（2倍なら 32px）
	constexpr float kMuzzleDist = kGunHoldDist + (kGunMuzzleX - kGunGripX) * static_cast<float>(Game::kCharaScale);
	constexpr int kAnimeInterval = 8;	// コマ送りの間隔
	constexpr int kMaxHp = 100;
	constexpr int kInvincibleFrame = 60;	// 被弾後の無敵時間
	constexpr int kBlinkInterval = 4;	// 無敵中の点滅
	constexpr float kDirUnit = 1.0f;
	constexpr float kDashSpeed = 12.0f;
	constexpr int kDashFrame = 10;		// ダッシュの長さ
	constexpr int kDashCooldown = 45; // ダッシュの待ち時間

	constexpr int kAfterImageInterval = 2;	// 残像を出す間隔
	constexpr int kAfterImageLife = 12;	// 残像の寿命

	// ---- 8方向の絵 ----
	// 向きごとのパスの頭（PlayerDir の順）
	const wchar_t* const kDirPath[] =
	{
		L"date/Player/Back/back",							// Back
		L"date/Player/Up_Diagonal/up_diagonal",				// UpDiagonal
		L"date/Player/Side/side",							// Side
		L"date/Player/Down_Diagonal/down_diagonal",			// DownDiagonal
		L"date/Player/Front/front",							// Front
	};

	// 角度の番号（-4〜4）→ 使う絵と反転
	struct DirInfo
	{
		PlayerDir dir;
		bool isLeft;	// 左右反転
	};
	constexpr DirInfo kDirTable[9] =
	{
		{ PlayerDir::Side,         true  },	// -4：左
		{ PlayerDir::UpDiagonal,   true  },	// -3：左上
		{ PlayerDir::Back,         false },	// -2：上
		{ PlayerDir::UpDiagonal,   false },	// -1：右上
		{ PlayerDir::Side,         false },	//  0：右
		{ PlayerDir::DownDiagonal, false },	//  1：右下
		{ PlayerDir::Front,        false },	//  2：下
		{ PlayerDir::DownDiagonal, true  },	//  3：左下
		{ PlayerDir::Side,         true  },	//  4：左
	};
}

Player::Player():
	drawhandle_(-1),
	x_(0.0f),
	y_(0.0f),
	speed_(0.0f),
	angle_(0.0f),
	isMove_(false),
	sideidle_(0),
	animFrame_(0),
	gunHandle_(-1),
	dir_(PlayerDir::Side),
	isLeft_(false),
	hp_(kMaxHp),
	invincibleFrame_(0),
	dashFrame_(0),
	dashCooldown_(0),
	dashDirX_(0.0f),
	dashDirY_(0.0f),
	afterImages_{},
	afterImageIndex_(0),
	isExist_(false)
{
}

Player::~Player()
{

}

void Player::Init()
{
	// 向きごとに横長の画像を 48×48 に切って読む
	for (int d = 0; d < kDirNum; ++d)
	{
		std::wstring base = kDirPath[d];
		ImageManager::GetInstance().LoadDiv(base + L"_idle.png", kIdleFrameNum, kIdleFrameNum, 1, 48, 48, idleHandle_[d]);
		ImageManager::GetInstance().LoadDiv(base + L"_run.png",  kRunFrameNum,  kRunFrameNum,  1, 48, 48, runHandle_[d]);
		ImageManager::GetInstance().LoadDiv(base + L"_dash.png", kDashFrameNum, kDashFrameNum, 1, 48, 48, dashHandle_[d]);
	}
	gunHandle_ = ImageManager::GetInstance().Load(L"date/Gun/gun_static.png");

	x_ = 100.0f;
	y_ = 100.0f;

	speed_ = 4.0f;
	angle_ = 0.0f;
	isExist_ = true;
}

void Player::End()
{
	// 画像は ImageManager がまとめて片付ける（ここで消すと2回目に映らない）
}

void Player::Update(const Input& input)
{
	if (!isExist_) return;

	if (invincibleFrame_ > 0)
	{
		invincibleFrame_--;
	}
	if (dashCooldown_ > 0)
	{
		dashCooldown_--;
	}

	bool wasMove = isMove_;
	isMove_ = false;

	Vec2 dir = input.GetLeftStick();

	if (dir.SqLength() > 0.0f)
	{
		// スティック：倒した量で速さが変わる（Normalize しない）
	}
	else
	{
		// キーボード・十字キー
		if (input.IsPressed("up"))    dir.y -= kDirUnit;
		if (input.IsPressed("down"))  dir.y += kDirUnit;
		if (input.IsPressed("left"))  dir.x -= kDirUnit;
		if (input.IsPressed("right")) dir.x += kDirUnit;

		dir.Normalize();	// 斜めも同じ速さに
	}

	if (dir.SqLength() > 0.0f) isMove_ = true;

	// --- ダッシュ開始（押した瞬間・クールタイム明け・移動中） ---
	if (input.IsTriggered("dash") && dashCooldown_ == 0 && dir.SqLength() > 0.0f)
	{
		Vec2 dashDir = dir;
		dashDir.Normalize();
		dashDirX_ = dashDir.x;
		dashDirY_ = dashDir.y;
		dashFrame_ = kDashFrame;
		dashCooldown_ = kDashCooldown;
	}

	if (dashFrame_ > 0)
	{
		// ダッシュ中：覚えた向きに進む（入力は無視）
		x_ += dashDirX_ * kDashSpeed;
		y_ += dashDirY_ * kDashSpeed;
		dashFrame_--;
	}
	else
	{
		x_ += dir.x * speed_;
		y_ += dir.y * speed_;
	}

	if (wasMove != isMove_)
	{
		animFrame_ = 0;	// 動き始め・止まった瞬間はコマを最初に
		sideidle_ = 0;
	}
	int frameNum = isMove_ ? kRunFrameNum : kIdleFrameNum;
	animFrame_++;
	if (animFrame_ >= kAnimeInterval)
	{
		animFrame_ = 0;
		sideidle_++;

		if (sideidle_ >= frameNum)
		{
			sideidle_ = 0;
		}
	}
	// ---- 画面外に出さない ----
	if (x_ < 0)
	{
		x_ = 0;
	}
	if (x_ > Game::kScreenWidth - kSize)
	{
		x_ = Game::kScreenWidth - kSize;
	}
	if (y_ < 0)
	{
		y_ = 0;
	}
	if (y_ > Game::kScreenHeight - kSize)
	{
		y_ = Game::kScreenHeight - kSize;
	}

	// ---- 照準 ----
	if (input.IsUsingPad())
	{
		// パッド：右スティックの向き（離したら前の向きのまま）
		Vec2 aim = input.GetRightStick();
		if (aim.SqLength() > 0.0f)
		{
			angle_ = atan2f(aim.y, aim.x);
		}
	}
	else
	{
		// キーマウ：マウスの方向
		int mouseX = 0;
		int mouseY = 0;
		GetMousePoint(&mouseX, &mouseY);

		float dx = mouseX - (x_ + kSize / 2);
		float dy = mouseY - (y_ + kSize / 2);

		angle_ = atan2f(dy, dx);
	}

	UpdateDir();

	// ---- 残像 ----
	for (AfterImage& image : afterImages_)
	{
		if (image.life > 0) image.life--;
	}

	if (IsDashing() && dashFrame_ % kAfterImageInterval == 0)
	{
		AfterImage& image = afterImages_[afterImageIndex_];

		image.x = x_;
		image.y = y_;
		image.handle = dashHandle_[static_cast<int>(dir_)][(kDashFrameNum - 1) - dashFrame_];
		image.isLeft = isLeft_;
		image.life = kAfterImageLife;

		afterImageIndex_ = (afterImageIndex_ + 1) % kAfterImageNum;	// 順番に使い回す
	}
}

void Player::SetAngle(float angle)
{
	angle_ = angle;
	UpdateDir();	// 絵の向きも合わせる
}

void Player::UpdateDir()
{
	// ダッシュ中はダッシュの向き、それ以外は照準の向き
	float angle = IsDashing() ? atan2f(dashDirY_, dashDirX_) : angle_;

	// 45度ずつの番号（-4〜4）。例：50度 → 1（右下）
	int index = static_cast<int>(roundf(angle / (DX_PI_F / 4.0f)));

	const DirInfo& info = kDirTable[index + 4];
	dir_ = info.dir;
	isLeft_ = info.isLeft;
}

void Player::Draw()
{
	if (!isExist_) return;

	int d = static_cast<int>(dir_);
	int handle = isMove_ ? runHandle_[d][sideidle_] : idleHandle_[d][sideidle_];
	if (IsDashing())
	{
		// dashFrame_ 9→1 をコマ 0→8 に直す
		int dashIndex = (kDashFrameNum - 1) - dashFrame_;
		handle = dashHandle_[d][dashIndex];
	}

	bool isVisible = (invincibleFrame_ == 0 || (invincibleFrame_ / kBlinkInterval) % 2 == 0);	// 無敵中は点滅

	bool isGunBehind = (dir_ == PlayerDir::Back || dir_ == PlayerDir::UpDiagonal);	// 上向きは銃を体の後ろに

	// 残像
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 0);
	SetDrawBright(120, 200, 255);
	for (const AfterImage& image : afterImages_)
	{
		if (image.life <= 0) continue;

		int alpha = 150 * image.life / kAfterImageLife;	// 寿命に合わせて薄く
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawRotaGraph(static_cast<int>(image.x + kSize / 2), static_cast<int>(image.y + kSize / 2),
			kDrawSize, 0.0, image.handle, true, image.isLeft);
	}
	SetDrawBright(255, 255, 255);	// 戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 戻す

	if (isVisible && isGunBehind) DrawGun();
	if (isVisible)
	{
		DrawRotaGraph(static_cast<int>(x_ + kSize / 2), static_cast<int>(y_ + kSize / 2),
			kDrawSize, 0.0, handle, true, isLeft_);
	}
	if (isVisible && !isGunBehind) DrawGun();

//	DrawBox(static_cast<int>(x_), static_cast<int>(y_), static_cast<int>(x_) + kSize, static_cast<int>(y_) + kSize, GetColor(255, 0, 0), true);
}

void Player::DrawGun() const
{
	if (gunHandle_ == -1) return;

	// 手の位置
	float centerX = x_ + kSize / 2;
	float centerY = y_ + kSize / 2;
	float handX = centerX + cosf(angle_) * kGunHoldDist;
	float handY = centerY + sinf(angle_) * kGunHoldDist;

	bool isAimLeft = cosf(angle_) < 0.0f;	// 左向きは上下反転

	// グリップを中心に回して描く
	DrawRotaGraph3(static_cast<int>(handX), static_cast<int>(handY),
		kGunGripX, kGunGripY,
		kDrawSize, kDrawSize,
		angle_, gunHandle_, true,
		false, isAimLeft);
}

void Player::GetMuzzlePos(float& outX, float& outY) const
{
	outX = x_ + kSize / 2 + cosf(angle_) * kMuzzleDist;
	outY = y_ + kSize / 2 + sinf(angle_) * kMuzzleDist;
}

int Player::GetSize() const
{
	return kSize;
}

int Player::GetHP() const
{
	return hp_;
}

int Player::GetMaxHp() const
{
	return kMaxHp;
}

void Player::SetHp(int hp)
{
	if (hp <= 0 || hp > kMaxHp) hp = kMaxHp;	// おかしな値なら満タン
	hp_ = hp;
}

void Player::Hit(int damage)
{
	if (invincibleFrame_ > 0) return;	// 無敵中は無視


	hp_ -= damage;
	invincibleFrame_ = kInvincibleFrame;
	if (hp_ <= 0)
	{
		isExist_ = false;
	}
}

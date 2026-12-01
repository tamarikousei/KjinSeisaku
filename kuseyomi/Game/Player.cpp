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
	constexpr int kSize = 20;	// 当たり判定の大きさ（2倍で描いた体の幅 約18 に合わせる。1.5倍のときは 15）
	constexpr double kDrawSize = Game::kCharaScale;	// 描画する画像の大きさ（Game.h で決めた倍率）

	// ---- 銃（gun_static.png：18×14 の右向きの絵） ----
	constexpr float kGunHoldDist = 6.0f;	// 体の真ん中から、銃を持つ手までの距離(px)
	constexpr int kGunGripX = 4;			// 絵の中のグリップ（持ち手）の位置。ここを中心に回す
	constexpr int kGunGripY = 7;			// （縦は絵のちょうど真ん中。上下反転しても位置がずれないように）
	constexpr int kGunMuzzleX = 17;			// 絵の中の銃口の位置（右端）
	// 体の真ん中から銃口までの距離 ＝ 手まで ＋（銃口 − グリップ）× 倍率
	// 例：2倍なら 6 ＋ (17 − 4) × 2 ＝ 32px
	constexpr float kMuzzleDist = kGunHoldDist + (kGunMuzzleX - kGunGripX) * static_cast<float>(Game::kCharaScale);
	constexpr int kAnimeInterval = 8;	// アニメーションのフレームを切り替える間隔（フレーム数）
	constexpr int kMaxHp = 100;	// プレイヤーの最大HP
	constexpr int kInvincibleFrame = 60;	// ダメージを受けた後の無敵時間（フレーム数）
	constexpr int kBlinkInterval = 4;	// 無敵時間中の点滅の間隔（フレーム数）
	constexpr float kDirUnit = 1.0f;	// 向きの1マス分。速さはspeed_で決める 
	constexpr float kDashSpeed = 12.0f; // ダッシュのはやさ
	constexpr int kDashFrame = 10;		// ダッシュが続くフレーム数
	constexpr int kDashCooldown = 45; // 次にダッシュできるまでのフレーム数

	constexpr int kAfterImageInterval = 2;	// ダッシュ中の残像を出す間隔（フレーム数）
	constexpr int kAfterImageLife = 12;	// 残像の寿命（フレーム数）

	// ---- 8方向の絵 ----
	// 向きごとの画像のパスの前半（PlayerDir の順番と同じ）。後ろに "_idle.png" などを付けて使う
	const wchar_t* const kDirPath[] =
	{
		L"date/Player/Back/back",							// Back
		L"date/Player/Up_Diagonal/up_diagonal",				// UpDiagonal
		L"date/Player/Side/side",							// Side
		L"date/Player/Down_Diagonal/down_diagonal",			// DownDiagonal
		L"date/Player/Front/front",							// Front
	};

	// 8方向それぞれで「どの絵を使うか」「左右反転するか」の表
	// 角度を 45度ずつに分けた番号（-4〜4）に 4 を足して、0〜8 の番号で引く
	// （DxLib は下が＋なので、角度は 右=0度、下=90度、上=-90度、左=±180度）
	struct DirInfo
	{
		PlayerDir dir;	// 使う絵
		bool isLeft;	// 左右反転するか
	};
	constexpr DirInfo kDirTable[9] =
	{
		{ PlayerDir::Side,         true  },	// 番号-4：左（-180度）
		{ PlayerDir::UpDiagonal,   true  },	// 番号-3：左上（-135度）
		{ PlayerDir::Back,         false },	// 番号-2：上（-90度）
		{ PlayerDir::UpDiagonal,   false },	// 番号-1：右上（-45度）
		{ PlayerDir::Side,         false },	// 番号 0：右（0度）
		{ PlayerDir::DownDiagonal, false },	// 番号 1：右下（45度）
		{ PlayerDir::Front,        false },	// 番号 2：下（90度）
		{ PlayerDir::DownDiagonal, true  },	// 番号 3：左下（135度）
		{ PlayerDir::Side,         true  },	// 番号 4：左（180度）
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
	// 5つの向きそれぞれについて、横長の画像を 48×48 ずつに切って読み込む
	// 例：d が Front のとき "date/Player/Front/front" ＋ "_idle.png" → idleHandle_[Front][0]〜[3]
	// 読み込みは ImageManager にまかせる（同じ画像は1回しか読まない・片付けもまとめてやってくれる）
	for (int d = 0; d < kDirNum; ++d)
	{
		std::wstring base = kDirPath[d];
		//                                パス                  全部のコマ数    横の数          縦  幅  高さ  入れる先
		ImageManager::GetInstance().LoadDiv(base + L"_idle.png", kIdleFrameNum, kIdleFrameNum, 1, 48, 48, idleHandle_[d]);
		ImageManager::GetInstance().LoadDiv(base + L"_run.png",  kRunFrameNum,  kRunFrameNum,  1, 48, 48, runHandle_[d]);
		ImageManager::GetInstance().LoadDiv(base + L"_dash.png", kDashFrameNum, kDashFrameNum, 1, 48, 48, dashHandle_[d]);
	}
	gunHandle_ = ImageManager::GetInstance().Load(L"date/Gun/gun_static.png");	// 銃（1枚絵）

	x_ = 100.0f;
	y_ = 100.0f;

	speed_ = 4.0f;
	angle_ = 0.0f;
	isExist_ = true;
}

void Player::End()
{
	// 画像の片付けは ImageManager::ReleaseAll（ゲーム終了時）がまとめてやるので、ここでは何もしない
	// ※ ここで DeleteGraph すると、2回目のゲームで「消えた画像」を描こうとして何も映らなくなる
}

void Player::Update(const Input& input)
{
	if (!isExist_) return;

	if (invincibleFrame_ > 0)
	{
		invincibleFrame_--;
	}
	// ダッシュのクールタイムを1フレームずつ減らす
	if (dashCooldown_ > 0)
	{
		dashCooldown_--;
	}

	bool wasMove = isMove_;	// 前のフレームで移動していたかどうかを覚えておく
	isMove_ = false;	// 今のフレームでは移動していない

	Vec2 dir = input.GetLeftStick();	// まず左スティックを見る（倒していなければ (0,0)）

	if (dir.SqLength() > 0.0f)
	{
		// スティックで動かしているとき：倒した量（0〜1）でそのまま速さが変わる（少し倒すとゆっくり）
		// ※ ApplyDeadZone で長さは1以下になっているので、Normalize はしない
	}
	else
	{
		// スティックを倒していないときは、キーボード・十字キー（Input の "up" などの表）を見る
		if (input.IsPressed("up"))    dir.y -= kDirUnit;
		if (input.IsPressed("down"))  dir.y += kDirUnit;
		if (input.IsPressed("left"))  dir.x -= kDirUnit;
		if (input.IsPressed("right")) dir.x += kDirUnit;

		// 斜めでも同じ速さになるように、向きの長さを1にそろえる
		dir.Normalize();
	}

	if (dir.SqLength() > 0.0f) isMove_ = true;	// 少しでも動いていれば「移動中」
	// ※ 絵の向きは、移動の向きではなく照準の向きで決める（Update の最後の UpdateDir）

	// --- ダッシュを始める ---
	// 押した瞬間 + クールタイムが終わっている + 動こうとしている、の時だけ
	if (input.IsTriggered("dash") && dashCooldown_ == 0 && dir.SqLength() > 0.0f)
	{
		Vec2 dashDir = dir;		// 今の向きをコピーする
		dashDir.Normalize();	// 長さを1にそろえる
		dashDirX_ = dashDir.x;	// 向きを覚えておく
		dashDirY_ = dashDir.y;
		dashFrame_ = kDashFrame;// 残りのフレーム : 10
		dashCooldown_ = kDashCooldown;// クールタイム　: 45
	}

	if (dashFrame_ > 0)
	{
		// ダッシュ中：押した瞬間に覚えた向きに、ダッシュの速さで動く（キー入力は無視）
		x_ += dashDirX_ * kDashSpeed;
		y_ += dashDirY_ * kDashSpeed;
		dashFrame_--;	// 残りフレームを1つ減らす（0になったらダッシュ終わり）
	}
	else
	{
		// そろえた向きに、速さを動かす
		x_ += dir.x * speed_;
		y_ += dir.y * speed_;
	}

	if (wasMove != isMove_)
	{
		animFrame_ = 0;	// 移動を始めた瞬間にアニメーションを最初のコマに戻す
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
	// ---- 画面の外に出ないようにする ----
	if (x_ < 0)
	{
		x_ = 0;	// 左端
	}
	if (x_ > Game::kScreenWidth - kSize)
	{
		x_ = Game::kScreenWidth - kSize;	// 右端
	}
	if (y_ < 0)
	{
		y_ = 0;	// 上端
	}
	if (y_ > Game::kScreenHeight - kSize)
	{
		y_ = Game::kScreenHeight - kSize;	// 下端
	}

	// ---- 照準 ----
	if (input.IsUsingPad())
	{
		// パッドのとき：右スティックを倒した方向を向く（行21）
		Vec2 aim = input.GetRightStick();
		if (aim.SqLength() > 0.0f)
		{
			angle_ = atan2f(aim.y, aim.x);
		}
		// 右スティックをはなしたら、最後に向いていた方向のまま（angle_ を変えない）
	}
	else
	{
		// キーマウのとき：マウスの方向を向く
		int mouseX = 0;
		int mouseY = 0;
		GetMousePoint(&mouseX, &mouseY);

		// プレイヤーの真ん中からマウスまでの差
		float dx = mouseX - (x_ + kSize / 2);
		float dy = mouseY - (y_ + kSize / 2);

		// atan2f(Y の差, X の差) で、その方向の角度が求まる
		angle_ = atan2f(dy, dx);
	}

	UpdateDir();	// 照準が決まったので、絵の向きを決める

	// ---- ダッシュ中の残像を出す ----
	// 全部の残像の寿命を1ずつ減らす（0になったら消える）
	for (AfterImage& image : afterImages_)
	{
		if (image.life > 0) image.life--;
	}

	// ダッシュ中で、残像を出す間隔のフレームのときだけ残像を置く
	if (IsDashing() && dashFrame_ % kAfterImageInterval == 0)
	{
		// 次に置く残像の番号を覚えておく
		AfterImage& image = afterImages_[afterImageIndex_];

		// 残像の情報を入れる
		image.x = x_;
		image.y = y_;
		image.handle = dashHandle_[static_cast<int>(dir_)][(kDashFrameNum - 1) - dashFrame_];	// 今のコマの絵
		image.isLeft = isLeft_;
		image.life = kAfterImageLife;	// 寿命をセット

		// 次に置く残像の番号を進める（最後まで行ったら 0 に戻る）
		afterImageIndex_ = (afterImageIndex_ + 1) % kAfterImageNum;
	}
}

void Player::UpdateDir()
{
	// ダッシュ中はダッシュする向き、それ以外は照準の向きに体を向ける
	float angle = IsDashing() ? atan2f(dashDirY_, dashDirX_) : angle_;

	// 角度を 45度（π/4）ずつに分けて、一番近い番号（-4〜4）にする
	// 例：角度 50度 → 50 ÷ 45 ＝ 1.1 → 四捨五入で 1（右下）
	//     角度 -100度 → -100 ÷ 45 ＝ -2.2 → 四捨五入で -2（上）
	int index = static_cast<int>(roundf(angle / (DX_PI_F / 4.0f)));

	// 表は 0〜8 なので、4 を足して引く
	const DirInfo& info = kDirTable[index + 4];
	dir_ = info.dir;
	isLeft_ = info.isLeft;
}

void Player::Draw()
{
	if (!isExist_) return;

	int d = static_cast<int>(dir_);	// 今の向き（配列の番号として使う）
	int handle = isMove_ ? runHandle_[d][sideidle_] : idleHandle_[d][sideidle_];
	if (IsDashing())
	{
		// ダッシュ中は dash の絵に差し替える
		// Draw のときの dashFrame_ は 9 → 8 → … → 1 と減っていくので、
		// 「9 − dashFrame_」でコマ番号 0 → 1 → … → 8 に変える（前から順番に描くため）
		int dashIndex = (kDashFrameNum - 1) - dashFrame_;
		handle = dashHandle_[d][dashIndex];
	}

	bool isVisible = (invincibleFrame_ == 0 || (invincibleFrame_ / kBlinkInterval) % 2 == 0);	// 無敵中の点滅

	// 上・斜め上を向いているときは、銃を体の「後ろ」に描く（先に描くと、あとの体に隠れる）
	bool isGunBehind = (dir_ == PlayerDir::Back || dir_ == PlayerDir::UpDiagonal);

	// ダッシュ中の残像を描く
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 0);	// 半透明にする	
	SetDrawBright(120, 200, 255);
	for (const AfterImage& image : afterImages_)
	{
		if (image.life <= 0) continue;	// 寿命が0以下の残像は描かない

		// 残りの寿命に合わせて薄くする
		int alpha = 150 * image.life / kAfterImageLife;	// 0〜150
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawRotaGraph(static_cast<int>(image.x + kSize / 2), static_cast<int>(image.y + kSize / 2),
			kDrawSize, 0.0, image.handle, true, image.isLeft);
	}
	SetDrawBright(255, 255, 255);	// 元に戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 元に戻す

	if (isVisible && isGunBehind) DrawGun();
	if (isVisible)
	{
		DrawRotaGraph(static_cast<int>(x_ + kSize / 2), static_cast<int>(y_ + kSize / 2),
			kDrawSize, 0.0, handle, true, isLeft_);	// 左寄りの向きなら反転する
	}
	if (isVisible && !isGunBehind) DrawGun();

//	DrawBox(static_cast<int>(x_), static_cast<int>(y_), static_cast<int>(x_) + kSize, static_cast<int>(y_) + kSize, GetColor(255, 0, 0), true);
}

void Player::DrawGun() const
{
	if (gunHandle_ == -1) return;

	// 手の位置 ＝ 体の真ん中から、照準の向きに kGunHoldDist だけ進んだところ
	float centerX = x_ + kSize / 2;
	float centerY = y_ + kSize / 2;
	float handX = centerX + cosf(angle_) * kGunHoldDist;
	float handY = centerY + sinf(angle_) * kGunHoldDist;

	// 左を向いているとき（cos がマイナス）は、銃を上下反転する
	// （反転しないと、左を狙ったときに銃がひっくり返って見える）
	bool isAimLeft = cosf(angle_) < 0.0f;

	// DrawRotaGraph3：回す中心（グリップ）を、絵の中の位置で決められる版
	DrawRotaGraph3(static_cast<int>(handX), static_cast<int>(handY),
		kGunGripX, kGunGripY,				// 絵の中の回す中心（グリップ）
		kDrawSize, kDrawSize,				// 横・縦の倍率
		angle_, gunHandle_, true,
		false, isAimLeft);					// 左右反転なし・上下反転は左向きのときだけ
}

void Player::GetMuzzlePos(float& outX, float& outY) const
{
	// 体の真ん中から、照準の向きに kMuzzleDist だけ進んだところが銃口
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

void Player::Hit(int damage)
{
	if (invincibleFrame_ > 0) return;	// 無敵時間中はダメージを受けない


	hp_ -= damage;
	invincibleFrame_ = kInvincibleFrame;	// 無敵時間をリセット
	if (hp_ <= 0)
	{
		isExist_ = false;
	}
}

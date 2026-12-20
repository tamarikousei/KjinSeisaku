#include <DxLib.h>
#include <cmath>
#include "PlayerGun.h"
#include "Player.h"
#include "ShotManager.h"
#include "../Input.h"

namespace
{
	constexpr float kShotSpeed = 8.0f;		// 弾の速さ

	constexpr int kPlayerShotInterval = 8;	// 連射の間隔（1秒に7.5発）

	constexpr int kAmmoMax = PlayerGun::kAmmoMax;
	constexpr int kReloadFrame = 90;		// リロード時間（1.5秒）

	// 照準（絵は tools/make_cursor.ps1 で作る）
	constexpr double kCursorScale = 2.0;	// 描く倍率
	constexpr int kCursorSpread = 10;		// 真ん中からカギまで（px）
	constexpr int kCursorKick = 4;			// 撃った瞬間に枠が開く量（px）
	constexpr int kKickFrame = 6;			// 枠が戻るまで（連射の間隔より短く）
	constexpr float kPadCursorDist = 120.0f;	// パッドのときの自機から照準まで
}

PlayerGun::PlayerGun() :
	shotCooldown_(0),
	ammo_(kAmmoMax),
	reloadFrame_(0),
	kickFrame_(0),
	isPad_(false),
	cornerHandle_(LoadGraph(L"date/UI/Cursor/cursor_corner.png")),
	dotHandle_(LoadGraph(L"date/UI/Cursor/cursor_dot.png"))
{
}

PlayerGun::~PlayerGun()
{
	DeleteGraph(cornerHandle_);
	DeleteGraph(dotHandle_);
}

void PlayerGun::Update(const Input& input, const Player& player, ShotManager& shots)
{
	isPad_ = input.IsUsingPad();

	// 照準の枠を戻す（リロード中の return より前）
	if (kickFrame_ > 0)
	{
		kickFrame_--;
	}

	if (shotCooldown_ > 0)
	{
		shotCooldown_--;
	}

	// リロード中は撃てない。終わったら満タン
	if (reloadFrame_ > 0)
	{
		reloadFrame_--;
		if (reloadFrame_ == 0)
		{
			ammo_ = kAmmoMax;
		}
		return;
	}

	if (shotCooldown_ > 0) return;
	if (!input.IsPressed("shot")) return;		// 押しっぱなしで連射

	float centerX, centerY;
	player.GetMuzzlePos(centerX, centerY);

	// 撃てたときだけ待ち時間と弾数を進める
	if (shots.FireAngle(centerX, centerY, player.GetAngle(), kShotSpeed, GetColor(255, 255, 0)))
	{
		shotCooldown_ = kPlayerShotInterval;
		kickFrame_ = kKickFrame;	// 照準の枠を開く
		ammo_--;
		if (ammo_ <= 0)
		{
			reloadFrame_ = kReloadFrame;	// 撃ち切ったら自動リロード
		}
	}
}

float PlayerGun::GetReloadRate() const
{
	if (reloadFrame_ <= 0) return 1.0f;
	return static_cast<float>(kReloadFrame - reloadFrame_) / kReloadFrame;
}

void PlayerGun::DrawCursor(const Player& player) const
{
	// 照準の真ん中を決める
	int cx = 0;
	int cy = 0;
	if (isPad_)
	{
		// パッドのとき：自機の真ん中から、向いている方向に kPadCursorDist だけ先
		float centerX = player.GetX() + player.GetSize() / 2;
		float centerY = player.GetY() + player.GetSize() / 2;
		cx = static_cast<int>(centerX + cosf(player.GetAngle()) * kPadCursorDist);
		cy = static_cast<int>(centerY + sinf(player.GetAngle()) * kPadCursorDist);
	}
	else
	{
		GetMousePoint(&cx, &cy);	// キーマウのとき：マウスの場所
	}

	// 撃った直後は枠を開く（kickFrame_ が kKickFrame → 0 で、kCursorKick → 0 px）
	int spread = kCursorSpread + kCursorKick * kickFrame_ / kKickFrame;

	// 色：ふだんは素材の一番明るい水色。リロード中は灰色（撃てないことがわかるように）
	if (reloadFrame_ > 0)
	{
		SetDrawBright(110, 110, 120);
	}
	else
	{
		SetDrawBright(203, 219, 252);
	}

	// 四すみのカギ：左上の絵を 90度ずつ回して描く（DxLib の角度は時計回り）
	// 左上 → 右上 → 右下 → 左下 の順
	const int signX[4] = { -1, 1, 1, -1 };
	const int signY[4] = { -1, -1, 1, 1 };
	for (int i = 0; i < 4; ++i)
	{
		DrawRotaGraph(cx + signX[i] * spread, cy + signY[i] * spread,
			kCursorScale, DX_PI / 2 * i, cornerHandle_, true);
	}
	DrawRotaGraph(cx, cy, kCursorScale, 0.0, dotHandle_, true);

	SetDrawBright(255, 255, 255);	// 必ず元に戻す！
}

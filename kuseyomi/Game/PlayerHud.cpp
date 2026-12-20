#include <DxLib.h>
#include <algorithm>
#include "PlayerHud.h"
#include "Player.h"
#include "PlayerGun.h"
#include "../Random.h"
#include "../Game.h"

namespace
{
	// ---- パネル ----
	constexpr int kPanelX = 12;
	constexpr int kPanelY = 12;
	constexpr int kPanelW = 320;
	constexpr int kPanelH = 72;
	constexpr int kPanelAlpha = 200;	// 背景の濃さ
	constexpr int kBorder = 2;			// 枠の太さ（ドットの大きさ）
	constexpr int kHookLen = 10;		// 四すみのカギの長さ
	constexpr int kScanlineGap = 3;		// 走査線の間隔
	constexpr int kScanlineAlpha = 40;

	// ---- 中身の位置（パネルの左上から） ----
	constexpr int kLabelX = 12;			// 「HP」「AMMO」
	constexpr int kGaugeX = 60;			// ブロックの左端
	constexpr int kHeaderY = 6;			// 一番上の行（STATUS と %）
	constexpr int kLineY = 22;			// 区切り線
	constexpr int kHpY = 28;
	constexpr int kAmmoY = 50;

	// ---- HP のブロック ----
	constexpr int kHpPerBlock = 10;		// 1ブロック ＝ HP10（敵の弾1発ぶん）
	constexpr int kBlockW = 22;
	constexpr int kBlockH = 14;
	constexpr int kBlockGap = 3;
	constexpr float kMidRate = 0.5f;	// これ以下で黄色
	constexpr float kLowRate = 0.3f;	// これ以下で赤く点滅
	constexpr int kLowBlink = 8;		// 点滅の間隔

	// ---- 減った分（白く残して遅れて縮む） ----
	constexpr int kTrailWait = 24;		// 縮み始めるまで
	constexpr float kTrailSpeed = 0.8f;	// 1フレームに縮む HP

	// ---- 被弾 ----
	constexpr int kHitFrame = 14;		// 枠が赤い長さ
	constexpr int kHitShake = 2;		// パネルの揺れ（px）

	// ---- 弾数 ----
	constexpr int kPipW = 8;
	constexpr int kPipH = 12;
	constexpr int kPipGap = 4;
	constexpr int kReloadBlink = 10;
	constexpr int kAmmoLow = 3;			// これ以下で数字と弾が赤く点滅
	constexpr int kAmmoNumGap = 12;		// 弾の列から数字まで
	constexpr int kAmmoNumY = -7;		// 数字の上下の位置（弾の列の上端から）
	constexpr int kBigFontSize = 22;	// 弾数の数字の大きさ

	// ---- 色（素材の4色 ＋ ゲージの色） ----
	// GetColor は DxLib の初期化の後でないと正しくないので、RGB で持っておいて描くときに変換する
	struct Rgb { int r, g, b; };
	constexpr Rgb kDark = { 34, 32, 52 };		// 一番暗い
	constexpr Rgb kMid = { 57, 76, 98 };		// 暗い青
	constexpr Rgb kLight = { 203, 219, 252 };	// 一番明るい
	constexpr Rgb kHit = { 235, 70, 70 };		// 被弾・ピンチ
	constexpr Rgb kHpOk = { 100, 230, 190 };	// HP ふつう（青緑）
	constexpr Rgb kHpMid = { 255, 214, 90 };	// HP 半分以下（黄）
	constexpr Rgb kHpLowDim = { 140, 40, 50 };	// ピンチの点滅の暗いほう
	constexpr Rgb kTrail = { 255, 250, 235 };	// 減った分（白）
	constexpr Rgb kAmmo = { 255, 214, 90 };		// 弾（自機の弾と同じ黄色）
	constexpr Rgb kReload = { 120, 200, 255 };	// リロードのゲージ

	unsigned int ToColor(const Rgb& c) { return GetColor(c.r, c.g, c.b); }

	// 角を1ドット欠いた枠（ドット絵らしく）
	void DrawPixelFrame(int left, int top, int right, int bottom, const Rgb& rgb)
	{
		unsigned int color = ToColor(rgb);
		DrawBox(left + kBorder, top, right - kBorder, top + kBorder, color, true);			// 上
		DrawBox(left + kBorder, bottom - kBorder, right - kBorder, bottom, color, true);	// 下
		DrawBox(left, top + kBorder, left + kBorder, bottom - kBorder, color, true);		// 左
		DrawBox(right - kBorder, top + kBorder, right, bottom - kBorder, color, true);		// 右
	}

	// 四すみのカギ（照準と同じ形。パネルの少し外側）
	void DrawHooks(int left, int top, int right, int bottom, const Rgb& rgb)
	{
		unsigned int color = ToColor(rgb);
		int l = left - kBorder * 2;
		int t = top - kBorder * 2;
		int r = right + kBorder * 2;
		int b = bottom + kBorder * 2;
		// 左上
		DrawBox(l, t, l + kHookLen, t + kBorder, color, true);
		DrawBox(l, t, l + kBorder, t + kHookLen, color, true);
		// 右上
		DrawBox(r - kHookLen, t, r, t + kBorder, color, true);
		DrawBox(r - kBorder, t, r, t + kHookLen, color, true);
		// 左下
		DrawBox(l, b - kBorder, l + kHookLen, b, color, true);
		DrawBox(l, b - kHookLen, l + kBorder, b, color, true);
		// 右下
		DrawBox(r - kHookLen, b - kBorder, r, b, color, true);
		DrawBox(r - kBorder, b - kHookLen, r, b, color, true);
	}

	// ゲージの1マス（下地＋中身＋上のふちの光）
	void DrawCell(int left, int top, int w, int h, int fillW, const Rgb& rgb)
	{
		DrawBox(left, top, left + w, top + h, ToColor(kDark), true);
		if (fillW > 0)
		{
			DrawBox(left, top, left + fillW, top + h, ToColor(rgb), true);
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 110);
			DrawBox(left, top, left + fillW, top + kBorder, ToColor(kLight), true);	// 上のふちを明るく
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}
		DrawBox(left, top, left + w, top + h, ToColor(kMid), false);
	}
}

PlayerHud::PlayerHud() :
	fontHandle_(CreateFontToHandle(Game::kFontName, 12, 1, DX_FONTTYPE_NORMAL)),
	bigFontHandle_(CreateFontToHandle(Game::kFontName, kBigFontSize, 3, DX_FONTTYPE_NORMAL)),
	frame_(0),
	lastHp_(0),
	trailHp_(0.0f),
	trailWait_(0),
	hitFrame_(0)
{
}

PlayerHud::~PlayerHud()
{
	DeleteFontToHandle(fontHandle_);
	DeleteFontToHandle(bigFontHandle_);
}

void PlayerHud::Init(const Player& player)
{
	frame_ = 0;
	lastHp_ = player.GetHP();
	trailHp_ = static_cast<float>(lastHp_);
	trailWait_ = 0;
	hitFrame_ = 0;
}

void PlayerHud::Update(const Player& player)
{
	frame_++;
	int hp = player.GetHP();

	// 減った：枠を赤くして、白い分はしばらく待ってから縮める
	if (hp < lastHp_)
	{
		hitFrame_ = kHitFrame;
		trailWait_ = kTrailWait;
	}
	lastHp_ = hp;

	if (trailHp_ < hp) trailHp_ = static_cast<float>(hp);	// 増えたらすぐ合わせる
	if (trailWait_ > 0)
	{
		trailWait_--;
	}
	else if (trailHp_ > hp)
	{
		trailHp_ = (std::max)(trailHp_ - kTrailSpeed, static_cast<float>(hp));
	}

	if (hitFrame_ > 0) hitFrame_--;
}

void PlayerHud::Draw(const Player& player, const PlayerGun& gun) const
{
	// 被弾した直後は少し揺らす
	int ox = 0;
	int oy = 0;
	if (hitFrame_ > 0)
	{
		ox = Random::Int(-kHitShake, kHitShake);
		oy = Random::Int(-kHitShake, kHitShake);
	}
	int left = kPanelX + ox;
	int top = kPanelY + oy;
	int right = left + kPanelW;
	int bottom = top + kPanelH;

	// 背景
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kPanelAlpha);
	DrawBox(left, top, right, bottom, ToColor(kDark), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 一番上の行：左に「STATUS」、右に HP の %
	int maxHp = player.GetMaxHp();
	int percent = (std::max)(player.GetHP(), 0) * 100 / maxHp;
	DrawStringToHandle(left + kLabelX, top + kHeaderY, L"STATUS", ToColor(kMid), fontHandle_);
	wchar_t text[32];
	swprintf_s(text, L"LIFE %3d%%", percent);
	int textW = GetDrawStringWidthToHandle(text, static_cast<int>(wcslen(text)), fontHandle_);
	const Rgb& percentColor = (percent <= kLowRate * 100) ? kHit : kLight;
	DrawStringToHandle(right - kLabelX - textW, top + kHeaderY, text, ToColor(percentColor), fontHandle_);
	DrawBox(left + kLabelX, top + kLineY, right - kLabelX, top + kLineY + 1, ToColor(kMid), true);	// 区切り線

	DrawHp(left, top, player);
	DrawAmmo(left, top, gun);

	// 走査線（パネル全体にうすく横線）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kScanlineAlpha);
	for (int y = top; y < bottom; y += kScanlineGap)
	{
		DrawBox(left, y, right, y + 1, GetColor(0, 0, 0), true);
	}
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 枠と四すみのカギ（被弾中は赤）
	const Rgb& frameColor = (hitFrame_ > 0) ? kHit : kMid;
	const Rgb& hookColor = (hitFrame_ > 0) ? kHit : kLight;
	DrawPixelFrame(left, top, right, bottom, frameColor);
	DrawHooks(left, top, right, bottom, hookColor);
}

void PlayerHud::DrawHp(int x, int y, const Player& player) const
{
	int hp = (std::max)(player.GetHP(), 0);
	int maxHp = player.GetMaxHp();
	float rate = static_cast<float>(hp) / maxHp;

	// 残りの割合で色を変える。ピンチは赤く点滅
	Rgb color = kHpOk;
	if (rate <= kLowRate)
	{
		color = ((frame_ / kLowBlink) % 2 == 0) ? kHit : kHpLowDim;
	}
	else if (rate <= kMidRate)
	{
		color = kHpMid;
	}

	DrawStringToHandle(x + kLabelX, y + kHpY + 1, L"HP", ToColor((rate <= kLowRate) ? kHit : kLight), fontHandle_);

	int blockNum = maxHp / kHpPerBlock;
	for (int i = 0; i < blockNum; i++)
	{
		int left = x + kGaugeX + i * (kBlockW + kBlockGap);
		int top = y + kHpY;
		int blockMin = i * kHpPerBlock;	// このブロックの始まりの HP

		// このブロックにどれだけ入っているか（0〜kHpPerBlock → 0〜幅）
		int fillW = kBlockW * std::clamp(hp - blockMin, 0, kHpPerBlock) / kHpPerBlock;
		int trailW = static_cast<int>(kBlockW * std::clamp(trailHp_ - blockMin, 0.0f, static_cast<float>(kHpPerBlock)) / kHpPerBlock);

		DrawCell(left, top, kBlockW, kBlockH, trailW, kTrail);	// 先に白（減った分）
		if (fillW > 0)
		{
			DrawCell(left, top, kBlockW, kBlockH, fillW, color);	// 上から今の HP
		}
	}
}

void PlayerHud::DrawAmmo(int x, int y, const PlayerGun& gun) const
{
	DrawStringToHandle(x + kLabelX, y + kAmmoY - 1, L"AMMO", ToColor(kLight), fontHandle_);

	int left = x + kGaugeX;
	int top = y + kAmmoY;
	int fullW = PlayerGun::kAmmoMax * (kPipW + kPipGap) - kPipGap;
	int numX = left + fullW + kAmmoNumGap;	// 数字の左端

	if (gun.GetReloadFrame() > 0)
	{
		// リロード中：1本のゲージ＋点滅する「RELOAD」
		int fillW = static_cast<int>(fullW * gun.GetReloadRate());
		DrawCell(left, top, fullW, kPipH, fillW, kReload);
		if ((frame_ / kReloadBlink) % 2 == 0)
		{
			DrawStringToHandle(numX, top, L"RELOAD", ToColor(kReload), fontHandle_);
		}
		return;
	}

	// 残りが少ないときは赤く点滅
	int ammo = gun.GetAmmo();
	Rgb color = kAmmo;
	if (ammo <= kAmmoLow && (frame_ / kLowBlink) % 2 == 0)
	{
		color = kHit;
	}

	// ふだん：残りは黄色、使った分は暗い
	for (int i = 0; i < PlayerGun::kAmmoMax; i++)
	{
		int pipLeft = left + i * (kPipW + kPipGap);
		DrawCell(pipLeft, top, kPipW, kPipH, (i < ammo) ? kPipW : 0, color);
	}

	// 大きな数字「12」＋小さく「/12」（見ただけで残りがわかるように）
	wchar_t num[8];
	swprintf_s(num, L"%2d", ammo);
	DrawStringToHandle(numX, top + kAmmoNumY, num, ToColor(color), bigFontHandle_);
	int numW = GetDrawStringWidthToHandle(num, static_cast<int>(wcslen(num)), bigFontHandle_);
	wchar_t maxText[8];
	swprintf_s(maxText, L"/%d", PlayerGun::kAmmoMax);
	DrawStringToHandle(numX + numW + 2, top, maxText, ToColor(kMid), fontHandle_);
}

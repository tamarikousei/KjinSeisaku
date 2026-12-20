#include <DxLib.h>
#include <memory>

#include "../Input.h"

#include "SceneController.h"
#include "GameScene.h"
#include "ResultScene.h"
#include "AnalysisScene.h"
#include "../Game/Enemy.h"
#include "../Game/AimMarks.h"
#include "../Game/AimAssist.h"
#include "../Game/Collision.h"
#include "../Game.h"
#include "../Random.h"

// ゲーム中の処理を順番に呼ぶ係
// 分けたもの：WaveManager（ウェーブ）、PlayerGun（銃）、AimMarks（予告）、Collision（当たり判定）

namespace
{
	constexpr int kPlayerShotMax = 40;		// 自機の弾の最大数
	constexpr int kEnemyShotMax = 60;		// 敵の弾の最大数
	constexpr int kPlayerShotDamage = 1;

	constexpr int kEnemyShotInterval = 120;	// 敵が撃つ間隔（2秒）
	constexpr float kEnemyShotSpeed = 5.0f;
	constexpr int kEnemyShotDamage = 10;
	constexpr int kEnemyBodyDamage = 10;		// 体当たり
	constexpr int kZoneDamage = 15;			// ゾーン爆撃（予告が長いぶん弾より痛い）
	constexpr int kShakeFrame = 10;			// 爆発で画面が揺れる長さ
	constexpr float kShakePower = 6.0f;		// 揺れの大きさ（px。だんだん小さく）

	constexpr int kRecordInterval = 6;		// 記録の間隔（0.1秒）
	constexpr float kDodgeNearDist = 150.0f;	// この距離に敵の弾があるときだけよけ方を記録

	// ---- 見切り（ダッシュですり抜けたら敵がスロー） ----
	constexpr int kSlowFrame = 60;			// スローの長さ（敵は半分の速さ）
	constexpr int kSlowTintAlpha = 50;		// 画面の青の濃さ
	constexpr const wchar_t* kJustText = L"PREDICTION FAILED";
	constexpr int kJustTextFrame = 45;		// 文字を出す時間
	constexpr int kJustTextSize = 24;

	constexpr bool kPadAimAssist = true;	// パッドの照準アシスト（false で今までどおり）

	constexpr int kFadeInterval = 30;		// フェードの長さ
	constexpr int kEndWaitFrame = 60;		// 決着からフェードまで
	// ---- デバッグ（Debug ビルドだけ true） ----
#ifdef _DEBUG
	constexpr bool kIsDebugBuild = true;
#else
	constexpr bool kIsDebugBuild = false;
#endif
	constexpr bool kDebugInvincible = kIsDebugBuild;	// 無敵（未使用）

	// ---- デバッグ表示（右上） ----
	constexpr bool kDebugInfo = false;	// 12/20 一旦オフ（戻すときは kIsDebugBuild）
	constexpr int kDebugW = 300;
	constexpr int kDebugX = Game::kScreenWidth - kDebugW - 10;
	constexpr int kDebugY = 10;
	constexpr int kDebugLineH = 18;			// 1行の高さ
	constexpr int kDebugPad = 8;			// 内側の余白
	constexpr int kDebugBgAlpha = 160;		// 背景の黒の濃さ
	constexpr float kFps = 60.0f;

	// 使用中の弾の数
	int CountActiveShots(ShotManager& shots)
	{
		int count = 0;
		for (const Shot& shot : shots.GetShots())
		{
			if (shot.IsExist()) count++;
		}
		return count;
	}

}

// ================ 状態ごとの Update ================

void GameScene::FadeInUpdate(Input&)
{
	if (--stateFrame_ <= 0)
	{
		update_ = &GameScene::NormalUpdate;
		draw_ = &GameScene::NormalDraw;
		stateFrame_ = 0;
	}
}

void GameScene::NormalUpdate(Input& input)
{
	playFrame_++;
	background_.Update();
	player_.Update(input);

	// パッドで右スティックを倒しているときだけ、向きの近くの敵に合わせる
	if (kPadAimAssist && input.IsUsingPad() && input.GetRightStick().SqLength() > 0.0f)
	{
		float angle = player_.GetAngle();
		float centerX = player_.GetX() + player_.GetSize() / 2.0f;
		float centerY = player_.GetY() + player_.GetSize() / 2.0f;
		if (AimAssist::Apply(centerX, centerY, angle, enemyManager_.GetEnemies()))
		{
			player_.SetAngle(angle);
		}
	}

	if (!player_.IsDashing()) isJustDodgeUsed_ = false;	// ダッシュが終わったら見切りをリセット

	// ---- 見切りのスロー：敵は2フレームに1回だけ動かす ----
	bool isEnemyFrame = true;
	if (slowFrame_ > 0)
	{
		slowFrame_--;
		isEnemyFrame = (slowFrame_ % 2 == 0);
	}

	if (shakeFrame_ > 0) shakeFrame_--;

	// デバッグ表示用に入力を写しておく
	debugIsPad_ = input.IsUsingPad();
	debugLeftStick_ = input.GetLeftStick();
	debugRightStick_ = input.GetRightStick();

	RecordPlayer();
	gun_.Update(input, player_, playerShots_);
	hud_.Update(player_);
	playerShots_.Update();

	if (isEnemyFrame)
	{
		enemyManager_.Update();
		EnemyShoot();
		enemyShots_.Update();
		if (zones_.Update() > 0)
		{
			shakeFrame_ = kShakeFrame;	// 爆発したら画面を揺らす
		}
	}

	CheckHit();

	// ---- ウェーブの流れ ----
	switch (waveManager_.Update(enemyManager_))
	{
	case WaveEvent::NextWave:
		learnMap_.WaveEndDecay();
		break;

	case WaveEvent::NextArea:
		learnMap_.WaveEndDecay();
		// 解析画面をかぶせる（GetArea() はもう次の区画なので -1）
		controller_.PushScene(std::make_shared<AnalysisScene>(controller_, waveManager_.GetArea() - 1, learnMap_, dodgeMap_));
		break;

	case WaveEvent::AllClear:
		isClear_ = true;
		break;

	default:
		break;
	}

	// 決着したら少し待つ
	if (isClear_ || isGameOver_)
	{
		update_ = &GameScene::EndWaitUpdate;
		stateFrame_ = 0;
	}
}

void GameScene::EndWaitUpdate(Input&)
{
	if (++stateFrame_ >= kEndWaitFrame)
	{
		update_ = &GameScene::FadeOutUpdate;
		draw_ = &GameScene::FadeDraw;
		stateFrame_ = 0;
	}
}

void GameScene::FadeOutUpdate(Input&)
{
	if (++stateFrame_ >= kFadeInterval)
	{
		controller_.ChangeScene(std::make_shared<ResultScene>(controller_, isClear_, playFrame_));
		return;	// このシーンはもう消えている
	}
}

// ================ NormalUpdate の中身 ================

void GameScene::RecordPlayer()
{
	// 0.1秒ごとに記録
	if (playFrame_ % kRecordInterval == 0)
	{
		float centerX = player_.GetX() + player_.GetSize() / 2;
		float centerY = player_.GetY() + player_.GetSize() / 2;
		learnMap_.Record(centerX, centerY);

		// よけ方：敵の弾が近いときだけ、動いた向きを記録
		float moveX = player_.GetX() - prevRecordX_;
		float moveY = player_.GetY() - prevRecordY_;
		if (IsEnemyShotNear())
		{
			dodgeMap_.Record(moveX, moveY);
		}
		prevRecordX_ = player_.GetX();
		prevRecordY_ = player_.GetY();
	}

	learnMap_.Decay();
	dodgeMap_.Decay();
}

bool GameScene::IsEnemyShotNear() const
{
	float playerX = player_.GetX() + player_.GetSize() / 2.0f;
	float playerY = player_.GetY() + player_.GetSize() / 2.0f;

	for (const Shot& shot  : enemyShots_.GetShots())
	{
		if (!shot.IsExist())continue;

		float dx = shot.GetX() + shot.GetSize() / 2.0f - playerX;
		float dy = shot.GetY() + shot.GetSize() / 2.0f - playerY;

		if (dx * dx + dy * dy < kDodgeNearDist * kDodgeNearDist)
		{
			return true;
		}
	}
	return false;
}

void GameScene::EnemyShoot()
{
	float playerCenterX = player_.GetX() + player_.GetSize() / 2.0f;
	float playerCenterY = player_.GetY() + player_.GetSize() / 2.0f;

	AimInfo info = { playerCenterX, playerCenterY, learnMap_, dodgeMap_, kEnemyShotSpeed, player_.GetSpeed() };

	for (auto& enemy : enemyManager_.GetEnemies())
	{
		bool isAiming = enemy->IsAttacking() && !enemy->IsDying();	// 構え中か

		// 構えが終わったら狙いを忘れる
		if (!isAiming)
		{
			enemy->ClearAim();
		}

		// 予告：構えた瞬間に狙う場所を決める（1回の構えで1回だけ）
		if (isAiming && enemy->GetAimStyle() != AimStyle::None
			&& !enemy->HasAim() && !enemy->HasFiredThisAttack())
		{
			float aimX, aimY;
			enemy->GetAimPos(info, aimX, aimY);
			enemy->LockAim(aimX, aimY, playerCenterX, playerCenterY);

			// ゾーン爆撃（ボスの狙撃の番）：構えと同時によくいるマスを光らせる
			int zoneNum = enemy->GetZoneNum();
			if (zoneNum > 0)
			{
				AddZones(zoneNum, playerCenterX, playerCenterY);
			}
		}

		// 構え中は狙う方を向く
		if (isAiming)
		{
			enemy->FaceTo(enemy->HasAim() ? enemy->GetAimX() : playerCenterX);
		}

		if (!enemy->IsReadyToShoot()) continue;

		ShootFrom(*enemy, info);
		enemy->ResetShotTimer(kEnemyShotInterval);
		enemy->ClearAim();
		enemy->OnShot();	// ResetShotTimer より後（ボスが上書きする）
	}
}

void GameScene::ShootFrom(const Enemy& enemy, const AimInfo& info)
{
	float centerX = enemy.GetX() + enemy.GetSize() / 2.0f;
	float centerY = enemy.GetY() + enemy.GetSize() / 2.0f;

	// 全方向（設置型）
	int radialNum = enemy.GetRadialNum();
	if (radialNum > 0)
	{
		float step = DX_PI_F * 2.0f / radialNum;
		float start = Random::Float(0.0f, step);	// すき間が固定されないようにずらす
		for (int i = 0; i < radialNum; i++)
		{
			enemyShots_.FireAngle(centerX, centerY, start + step * i, kEnemyShotSpeed, enemy.GetShotColor());
		}
		return;
	}

	// 予告した場所があればそこ、なければ今聞く
	float aimX, aimY;
	if (enemy.HasAim())
	{
		aimX = enemy.GetAimX();
		aimY = enemy.GetAimY();
	}
	else
	{
		enemy.GetAimPos(info, aimX, aimY);
	}

	enemyShots_.FireTo(centerX, centerY, aimX, aimY, kEnemyShotSpeed, enemy.GetShotColor());

	// 予告した弾のほかの弾（ボスの回避読み：逃げ道をふさぐ）
	float extraX[Enemy::kExtraShotMax];
	float extraY[Enemy::kExtraShotMax];
	int extraNum = enemy.GetExtraShots(info, extraX, extraY);
	for (int i = 0; i < extraNum; i++)
	{
		enemyShots_.FireTo(centerX, centerY, extraX[i], extraY[i], kEnemyShotSpeed, enemy.GetShotColor());
	}
}

void GameScene::AddZones(int num, float playerX, float playerY)
{
	if (num > ZoneManager::kZoneMax) num = ZoneManager::kZoneMax;

	float cellX[ZoneManager::kZoneMax];
	float cellY[ZoneManager::kZoneMax];
	int found = learnMap_.PickHotCells(playerX, playerY, num, cellX, cellY);

	// 記録がないときは今いるマス
	if (found == 0)
	{
		cellX[0] = static_cast<float>(static_cast<int>(playerX / LearnMap::kCellSize) * LearnMap::kCellSize);
		cellY[0] = static_cast<float>(static_cast<int>(playerY / LearnMap::kCellSize) * LearnMap::kCellSize);
		found = 1;
	}

	for (int i = 0; i < found; i++)
	{
		zones_.Add(cellX[i], cellY[i]);
	}
}

void GameScene::CheckHit()
{
	// A：自機の弾 → 敵
	Collision::CheckShotsToEnemies(playerShots_, enemyManager_, kPlayerShotDamage);

	// B：敵の弾 → 自機
	bool isJustDodge = Collision::CheckShotsToPlayer(enemyShots_, player_, kEnemyShotDamage);

	// 見切り（1回のダッシュで1回だけ）
	if (isJustDodge && !isJustDodgeUsed_)
	{
		slowFrame_ = kSlowFrame;
		isJustDodgeUsed_ = true;
	}

	// C：敵の体 → 自機
	Collision::CheckEnemiesToPlayer(enemyManager_, player_, kEnemyBodyDamage);

	// D：ゾーン爆撃 → 自機（ダッシュ中は弾と同じくすり抜ける）
	float playerCenterX = player_.GetX() + player_.GetSize() / 2.0f;
	float playerCenterY = player_.GetY() + player_.GetSize() / 2.0f;
	if (!player_.IsDashing() && zones_.IsHit(playerCenterX, playerCenterY, player_.GetSize() / 2.0f))
	{
		player_.Hit(kZoneDamage);
	}

	if (!player_.IsExist())
	{
		isGameOver_ = true;
	}
}

// ================ Draw ================

void GameScene::NormalDraw()
{
	// ---- ゲームの世界：揺らすので、一度 worldScreen_ に描いてからずらして写す ----
	SetDrawScreen(worldScreen_);
	ClearDrawScreen();

	background_.Draw();

	learnMap_.DrawDebug();	// ヒートマップ
	zones_.DrawUnder(playFrame_);	// ゾーン爆撃の予告・焦げ跡
	AimMarks::Draw(enemyManager_.GetEnemies(), playFrame_);	// 予告

	player_.Draw();
	playerShots_.Draw();

	enemyManager_.Draw();
	enemyShots_.Draw();

	zones_.DrawOver();	// 爆発は一番上

	SetDrawScreen(DX_SCREEN_BACK);
	int shakeX = 0;
	int shakeY = 0;
	if (shakeFrame_ > 0)
	{
		float power = kShakePower * shakeFrame_ / kShakeFrame;	// だんだん小さく
		shakeX = static_cast<int>(Random::Float(-power, power));
		shakeY = static_cast<int>(Random::Float(-power, power));
	}
	DrawGraph(shakeX, shakeY, worldScreen_, false);

	// ---- ここから下は揺らさない（画面の効果・UI） ----
	DrawSlowEffect();


	hud_.Draw(player_, gun_);	// 左上：HP と弾数
	waveManager_.Draw(enemyManager_);
	DrawDebugInfo();
	gun_.DrawCursor(player_);	// 照準は一番上に描く

	if (isGameOver_)
	{
		DrawString(580, 340, L"GAME OVER", GetColor(255, 0, 0));
	}
	if (isClear_)
	{
		DrawString(600, 340, L"CLEAR!", GetColor(255, 255, 0));
	}
}

void GameScene::DrawSlowEffect()
{
	if (slowFrame_ <= 0) return;

	// 画面を青く（だんだん薄く）
	int alpha = kSlowTintAlpha * slowFrame_ / kSlowFrame;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, GetColor(80, 140, 255), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 自機の上に「PREDICTION FAILED」
	int elapsed = kSlowFrame - slowFrame_;
	if (elapsed < kJustTextFrame)
	{
		int oldSize = GetFontSize();
		SetFontSize(kJustTextSize);
		const wchar_t* text = kJustText;
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		int x = static_cast<int>(player_.GetX() + player_.GetSize() / 2.0f) - textW / 2;
		int y = static_cast<int>(player_.GetY()) - 70;
		DrawString(x, y, text, GetColor(150, 230, 255));
		SetFontSize(oldSize);	// 必ず戻す
	}
}

void GameScene::DrawDebugInfo()
{
	if (!kDebugInfo) return;

	constexpr int kLineNum = 12;	// 行数（増やしたら合わせる）
	int bgH = kDebugPad * 2 + kLineNum * kDebugLineH;

	// 半透明の黒い枠
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kDebugBgAlpha);
	DrawBox(kDebugX, kDebugY, kDebugX + kDebugW, kDebugY + bgH, GetColor(0, 0, 0), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	int x = kDebugX + kDebugPad;
	int y = kDebugY + kDebugPad;
	unsigned int white = GetColor(255, 255, 255);
	unsigned int gray = GetColor(170, 170, 170);
	unsigned int yellow = GetColor(255, 255, 0);

	// FPS
	DrawFormatString(x, y, white, L"FPS      : %.1f", GetFPS());
	y += kDebugLineH;

	// プレイ時間
	int sec = playFrame_ / 60;
	DrawFormatString(x, y, white, L"TIME     : %d:%02d", sec / 60, sec % 60);
	y += kDebugLineH;

	// 入力機器
	DrawFormatString(x, y, debugIsPad_ ? yellow : white, L"INPUT    : %s", debugIsPad_ ? L"PAD" : L"KEY+MOUSE");
	y += kDebugLineH;

	// スティック
	DrawFormatString(x, y, gray, L"L STICK  : %+.2f, %+.2f", debugLeftStick_.x, debugLeftStick_.y);
	y += kDebugLineH;
	DrawFormatString(x, y, gray, L"R STICK  : %+.2f, %+.2f", debugRightStick_.x, debugRightStick_.y);
	y += kDebugLineH;

	// 自機
	DrawFormatString(x, y, white, L"PLAYER   : %4.0f, %4.0f  HP %d/%d",
		player_.GetX(), player_.GetY(), player_.GetHP(), player_.GetMaxHp());
	y += kDebugLineH;

	// 弾数
	if (gun_.GetReloadFrame() > 0)
	{
		DrawFormatString(x, y, yellow, L"AMMO     : RELOAD %.1fs", gun_.GetReloadFrame() / kFps);
	}
	else
	{
		DrawFormatString(x, y, white, L"AMMO     : %d/%d", gun_.GetAmmo(), PlayerGun::kAmmoMax);
	}
	y += kDebugLineH;

	// 画面の弾の数
	DrawFormatString(x, y, gray, L"SHOTS    : P %d/%d  E %d/%d",
		CountActiveShots(playerShots_), kPlayerShotMax, CountActiveShots(enemyShots_), kEnemyShotMax);
	y += kDebugLineH;

	// ウェーブ
	int waveLeft = waveManager_.GetWaveLeftFrame();
	DrawFormatString(x, y, white, L"WAVE     : %d-%d/%d  LEFT %.1fs%s",
		waveManager_.GetArea(), waveManager_.GetWave(), WaveManager::kWavePerArea,
		waveLeft / kFps, waveLeft == 0 ? L" (STOP)" : L"");
	y += kDebugLineH;

	// 敵の数・倒した数
	DrawFormatString(x, y, white, L"ENEMY    : %d  KILL %d  WAVE %d/%d",
		enemyManager_.GetEnemyCount(), enemyManager_.GetKillCount(),
		waveManager_.GetWaveKill(enemyManager_), waveManager_.GetKillTarget());
	y += kDebugLineH;

	// よけ方（弾が近いと黄色）
	unsigned int dodgeColor = IsEnemyShotNear() ? yellow : white;
	DrawFormatString(x, y, dodgeColor, L"DODGE    : R%.0f DR%.0f D%.0f DL%.0f",
		dodgeMap_.GetCount(0), dodgeMap_.GetCount(1), dodgeMap_.GetCount(2), dodgeMap_.GetCount(3));
	y += kDebugLineH;
	DrawFormatString(x, y, dodgeColor, L"           L%.0f UL%.0f U%.0f UR%.0f STOP%.0f",
		dodgeMap_.GetCount(4), dodgeMap_.GetCount(5), dodgeMap_.GetCount(6), dodgeMap_.GetCount(7),
		dodgeMap_.GetCount(DodgeMap::kStopIndex));
}

void GameScene::FadeDraw()
{
	NormalDraw();
	float rate = static_cast<float>(stateFrame_) / static_cast<float>(kFadeInterval);
	DrawFadeCover(rate);
}

// ================ 外から呼ばれる関数 ================

GameScene::GameScene(SceneController& ctrl) :
	Scene(ctrl),
	playerShots_(kPlayerShotMax),
	enemyShots_(kEnemyShotMax),
	prevRecordX_(0.0f),				// 下で入れ直す
	prevRecordY_(0.0f),
	debugIsPad_(false),
	debugLeftStick_(),
	debugRightStick_(),
	playFrame_(0),
	stateFrame_(kFadeInterval),
	isGameOver_(false),
	isClear_(false),
	slowFrame_(0),
	isJustDodgeUsed_(false),
	shakeFrame_(0),
	worldScreen_(MakeScreen(Game::kScreenWidth, Game::kScreenHeight)),
	update_(&GameScene::FadeInUpdate),	// 最初はフェードイン
	draw_(&GameScene::FadeDraw)
{
	player_.Init();
	playerShots_.Init();
	enemyShots_.Init();

	// 自機の弾は上向きの絵なので π/2 回す
	playerShots_.SetImage(L"date/Gun/base_bullet.png", DX_PI / 2);
	// 敵の弾：白い丸に敵の色を掛ける
	enemyShots_.SetOrbImage(L"date/Enemy/Shot/enemy_shot.png", L"date/Enemy/Shot/enemy_shot_shine.png");
	learnMap_.Init();
	dodgeMap_.Init();
	prevRecordX_ = player_.GetX();
	prevRecordY_ = player_.GetY();
	background_.Init();
	hud_.Init(player_);

	enemyManager_.SetLearnMap(&learnMap_);	// 設置型の出現位置用

	waveManager_.Init(enemyManager_);

	// Windows の矢印カーソルを隠す（代わりに PlayerGun::DrawCursor が照準のドット絵を描く）
	SetMouseDispFlag(FALSE);
}

GameScene::~GameScene()
{
	player_.End();
	DeleteGraph(worldScreen_);

	// タイトルやリザルトに戻ったら、カーソルをまた出す
	SetMouseDispFlag(TRUE);
}

void GameScene::Update(Input& input)
{
	(this->*update_)(input);
}

void GameScene::Draw()
{
	(this->*draw_)();
}

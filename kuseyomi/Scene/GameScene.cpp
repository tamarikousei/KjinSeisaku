#include <DxLib.h>
#include <cmath>
#include <memory>

#include "../Input.h"

#include "SceneController.h"
#include "GameScene.h"
#include "ResultScene.h"
#include "AnalysisScene.h"
#include "../Game/Enemy.h"
#include "../Game/EnemyBoss.h"	// ボスの最大 HP（EnemyBoss::kMaxHp）を HP バーに使う
#include "../Game/Collision.h"
#include "../Game/WaveData.h"
#include "../Game.h"
#include "../Random.h"

namespace
{
	constexpr int kPlayerShotMax = 40;		// プレイヤーの弾の最大数（連射で画面に約32発出るので余裕をもって40）
	constexpr int kEnemyShotMax = 60;		// 敵の弾の最大数（ボスが怒ると1回に18発撃つので、40 から増やした）
	constexpr int kPlayerShotDamage = 1;	// プレイヤーの弾が敵に当たったときのダメージ

	constexpr float kShotSpeed = 8.0f;		// プレイヤーの弾の速さ

	constexpr int kEnemyShotInterval = 120;	// 敵1体が弾を撃つ間隔（2秒。敵が増えたので前の60より長く）
	constexpr float kEnemyShotSpeed = 5.0f;	// 敵の弾の速さ

	constexpr int kStartWave = 2;			// 【デバッグ】区画の中の何ウェーブ目から始めるか（1 か 2。ボスを早く見たいときは 2。提出前は必ず 1）

	constexpr int kAreaMax = 5;				// 区画の数
	constexpr int kWavePerArea = 2;			// 1つの区画の中のウェーブの数 
	constexpr int kStartArea = 1;			// [デバッグ用]何区画目から始めるか

// [区画][ウェーブ] の表。区画が進むほど、敵が多く・強くなる
	// 倒す数, 同時の最大数, 狙撃(%), 回避(%), 設置(%)（3つ足して 100 以下。残りが普通の敵）
	constexpr WaveData kWaveTable[kAreaMax][kWavePerArea] =
	{
		{	// 区画1：練習 → 狙撃の紹介
			{  5, 3,  0,  0,  0 },
			{  8, 4, 25,  0,  0 },
		},
		{	// 区画2：回避学習型の紹介
			{  8, 4, 30,  0,  0 },
			{ 10, 5, 35, 20,  0 },
		},
		{	// 区画3：設置型の紹介
			{ 10, 5, 35, 20,  0 },
			{ 12, 6, 35, 25, 15 },
		},
		{	// 区画4
			{ 12, 6, 35, 25, 15 },
			{ 13, 7, 40, 30, 15 },
		},
		{	// 区画5：最終
			{ 13, 7, 40, 30, 15 },
			{ 14, 8, 40, 30, 20 },
		},
	};	constexpr int kWaveTimeFrame = 1800;	// 1ウェーブで敵が出てくる時間（30秒 × 60fps）
	constexpr int kWaveBannerFrame = 120;	// 「WAVE　〇/〇」を表示する時間（2秒 × 60fps）
	constexpr int kEnemyShotDamage = 10;		// 敵の弾が当たったときのダメージ

	// ---- ボス ----
	constexpr int kBossBannerFrame = 150;	// ボスが出たときに「WARNING」を出しておく時間（2.5秒）
	constexpr int kBossBarW = 600;			// ボスの HP バーの幅
	constexpr int kBossBarH = 14;			// ボスの HP バーの高さ
	constexpr int kBossBarX = (Game::kScreenWidth - kBossBarW) / 2;	// 左端（画面の真ん中にそろえる。(1280 - 600) / 2 = 340）
	constexpr int kBossBarY = Game::kScreenHeight - 34;				// 上端（画面の下。ボスは上にいるので、絵とかぶらないように）

	constexpr int kRecordInterval = 6;		// 学習：記録する間隔（60fps × 0.1秒 = 6フレーム）
	constexpr float kDodgeNearDist = 150.0f;	// よけ方の学習：敵の弾がこの距離（px）より近いときだけ記録する（弾の速さ 5px なら約0.5秒で届く距離）

	// ---- 見切り（ダッシュで敵の弾をすり抜けたら、敵がスローになる） ----
	constexpr int kSlowFrame = 60;			// スローが続くフレーム数（1秒）。この間、敵と敵の弾は半分の速さ
	constexpr int kSlowTintAlpha = 50;		// スロー中に画面にかける青の濃さ（始まった瞬間が一番濃く、だんだん薄くなる）
	// 見切りの文字は、敵の解析システムの側から見た「予測失敗」にする（世界観「解析される」に合わせる）
	constexpr const wchar_t* kJustText = L"PREDICTION FAILED";
	constexpr int kJustTextFrame = 45;		// 見切りの文字を出しておくフレーム数
	constexpr int kJustTextSize = 24;		// 見切りの文字の大きさ（英語で長いので 32 より小さめ。横幅 約200px）

	// ---- 予告（学習する敵が構えた瞬間に「ここを狙っている」を見せる） ----
	constexpr float kAimMarkRadius = 14.0f;	// 照準マークの円の半径
	constexpr float kAimPulseSpeed = 0.3f;	// 照準の点滅の速さ（大きいほど速い）
	constexpr int kAimLineAlpha = 90;		// 敵から照準への線の濃さ
	constexpr float kArrowHeadSize = 12.0f;	// 回避学習型の矢印の、先っぽの三角の大きさ

	// 矢印を描く（x1, y1 → x2, y2。先っぽに三角を付ける）
	void DrawArrow(float x1, float y1, float x2, float y2, unsigned int color)
	{
		float dx = x2 - x1;
		float dy = y2 - y1;
		float len = sqrtf(dx * dx + dy * dy);
		if (len < 1.0f) return;	// ほとんど長さがない（＝「止まる」を読まれた）ときは描かない

		// 向き（長さ1）と、それに直角な向き
		float nx = dx / len;
		float ny = dy / len;
		float px = -ny;
		float py = nx;

		DrawLineAA(x1, y1, x2, y2, color, 3.0f);	// 棒
		// 先っぽの三角（矢の先から少し戻ったところを、左右に広げる）
		float baseX = x2 - nx * kArrowHeadSize;
		float baseY = y2 - ny * kArrowHeadSize;
		DrawTriangleAA(x2, y2,
			baseX + px * kArrowHeadSize * 0.6f, baseY + py * kArrowHeadSize * 0.6f,
			baseX - px * kArrowHeadSize * 0.6f, baseY - py * kArrowHeadSize * 0.6f,
			color, true);
	}

	constexpr int kFadeInterval = 30;		// フェードにかけるフレーム数
	constexpr int kEndWaitFrame = 60;		// 決着してからフェードアウトを始めるまでの待ち時間
	// ---- デバッグ用のスイッチ（Debug ビルドだけ true、Release ビルドでは自動で false） ----
	// _DEBUG は、Visual Studio で「Debug」を選んでビルドしたときだけ決まっている名前
	// （プロジェクトのプロパティ → C/C++ → プリプロセッサ に書いてある）
#ifdef _DEBUG
	constexpr bool kIsDebugBuild = true;	// Debug ビルド
#else
	constexpr bool kIsDebugBuild = false;	// Release ビルド（提出用）
#endif
	constexpr bool kDebugInvincible = kIsDebugBuild;	// デバッグ用：無敵モード（※今はまだどこからも使われていない）

	// プレイヤーが次に撃てるまでのフレーム数（8 で 1秒に7.5発）
	// 前は 5（1秒に12発）で速すぎたので遅くした。12発を撃ち切るのに 約1.6秒
	constexpr int kPlayerShotInterval = 8;

	// ---- 弾数と自動リロード（連打だけで勝てないようにする） ----
	constexpr int kAmmoMax = 12;			// 1回のリロードで撃てる弾の数（連射なら約1.6秒で撃ち切る）
	constexpr int kReloadFrame = 90;		// 撃ち切ってから、また撃てるまでのフレーム数（1.5秒 × 60fps）

	// 弾数の表示（HPバーのすぐ下）
	constexpr int kAmmoX = 10;				// 左端
	constexpr int kAmmoY = 32;				// 上端（HPバーは y=10〜26）
	constexpr int kAmmoW = 14;				// 弾1発ぶんの四角の幅
	constexpr int kAmmoH = 14;				// 弾1発ぶんの四角の高さ
	constexpr int kAmmoGap = 6;				// 四角と四角のすき間

	// ---- デバッグ情報の表示（画面右上） ----
	constexpr bool kDebugInfo = kIsDebugBuild;	// 右上にいろいろな数字を出すか（Debug ビルドだけ出る。Release では自動で消える）
	constexpr int kDebugW = 300;			// 枠の幅
	constexpr int kDebugX = Game::kScreenWidth - kDebugW - 10;	// 枠の左端（画面の右から10pxあける）
	constexpr int kDebugY = 10;				// 枠の上端
	constexpr int kDebugLineH = 18;			// 1行の高さ（DxLib の標準の文字は16px ＋ すき間2px）
	constexpr int kDebugPad = 8;			// 枠の内側の余白
	constexpr int kDebugBgAlpha = 160;		// 枠の黒の濃さ（0＝透明 〜 255＝真っ黒）
	constexpr float kFps = 60.0f;			// フレーム数を秒に直すときに使う

	// 使用中の弾が何発あるか数える
	int CountActiveShots(ShotManager& shots)
	{
		int count = 0;
		for (const Shot& shot : shots.GetShots())
		{
			if (shot.IsExist()) count++;
		}
		return count;
	}

	// ※ 円と円の当たり判定（IsHitCircle）は Collision クラスに引っ越した（Game/Collision.cpp）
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
	background_.Update();	// 星をゆっくり流す
	player_.Update(input);	// 移動・照準に入力を使うので渡す
	if (!player_.IsDashing()) isJustDodgeUsed_ = false;	// ダッシュが終わったら、次のダッシュでまた見切りができる

	// ---- 見切りのスロー ----
	// スロー中は、敵と敵の弾を2フレームに1回だけ動かす（＝半分の速さに見える）。自機はふつうの速さ
	bool isEnemyFrame = true;	// このフレームで敵を動かすか
	if (slowFrame_ > 0)
	{
		slowFrame_--;
		isEnemyFrame = (slowFrame_ % 2 == 0);	// 残りが偶数のフレームだけ動かす
	}

	// デバッグ表示用に、入力の様子を覚えておく（Draw には input が渡ってこないため）
	debugIsPad_ = input.IsUsingPad();
	debugLeftStick_ = input.GetLeftStick();
	debugRightStick_ = input.GetRightStick();

	RecordPlayer();
	PlayerShoot(input);
	playerShots_.Update();	// プレイヤーの弾を全部動かす

	if (isEnemyFrame)
	{
		enemyManager_.Update();	// 出現・全部の敵の動き・やられた敵の削除
		EnemyShoot();
		enemyShots_.Update();	// 敵の弾を全部動かす
	}

	CheckHit();

	// ---- ウェーブの流れ ----
	waveFrame_++;	// 今のウェーブの経過時間を1フレーム進める
	if (isBossWave_) bossFrame_++;	// ボスが出てからの時間（「WARNING」の表示に使う）

	// このウェーブで倒した数 = 今の合計 − ウェーブが始まったときの合計（例：9 − 5 = 4体）
	int waveKill = enemyManager_.GetKillCount() - waveStartKill_;
	bool isTimeUp = (waveFrame_ >= kWaveTimeFrame);						// 30秒たった
	bool isKillDone = (waveKill >= kWaveTable[waveArea_ - 1][wave_ - 1].killCount);	// 倒す数に届いた（表は 0 番からなので wave_ - 1）
	bool isSpawnStop = isTimeUp || isKillDone;							// どちらか片方でも満たせば出現を止める

	// 時間が来たか、倒す数に届いたら、もう敵を出さない
	if (isSpawnStop)
	{
		enemyManager_.SetSpawnEnabled(false);
	}

	// 出現が止まっていて、しかも敵が全部いなくなったら → ウェーブ終了
	if (isSpawnStop && enemyManager_.GetEnemyCount() == 0)
	{
		if (wave_ >= kWavePerArea)	// 区画の最後のウェーブ（WAVE 2）が終わった
		{
			if (!isBossWave_)
			{
				enemyManager_.SpawnBoss();	// ボスを1体出す
				isBossWave_ = true;			// ボスの番になった
				bossFrame_ = 0;				// 「WARNING」の表示を最初から
				// waveFrame_ は戻さない（戻すと時間切れの判定が false に戻り、ボスを倒してもクリアにならないことがある）
			}
			else	// ボスの番で、敵が0体 ＝ ボスを倒した（else がないと、ボスを出した同じフレームでここも動いてしまう）
			{
				if (waveArea_ >= kAreaMax)// 最後の区画
				{
					isClear_ = true;	// 全部の区画が終わった → クリア
				}
				else
				{
					waveArea_++;			// 次の区画へ
					wave_ = 1;				// ウェーブは1から
					waveFrame_ = 0;			// 時間をリセット
					waveStartKill_ = enemyManager_.GetKillCount();	// 今の合計を覚える（次のウェーブはここから数える）
					isBossWave_ = false;	// ボスの番は終わり（戻さないと、次の区画でボスが出ない）
					enemyManager_.SetWaveData(kWaveTable[waveArea_ - 1][wave_ - 1]);
					enemyManager_.SetSpawnEnabled(true);	// また敵を出す
					learnMap_.WaveEndDecay();	// 区画が変わっても、記録は ×0.8 で引き継ぐ

				// 解析画面をゲームの上にかぶせる（ゲームはそのあいだ止まる。閉じると区画の WAVE 1 から続く）
				controller_.PushScene(std::make_shared<AnalysisScene>(controller_));
				}
			}
		}
		else
		{
			wave_++;								// 次のウェーブへ
			waveFrame_ = 0;							// 時間をリセット
			waveStartKill_ = enemyManager_.GetKillCount();	// 今の合計を覚える（次のウェーブはここから数える）
			// 表は 0 番から始まるので、WAVE 2 なら kWaveTable[1] を渡す（wave_ - 1）
			enemyManager_.SetWaveData(kWaveTable[waveArea_ - 1][wave_ - 1]);
			enemyManager_.SetSpawnEnabled(true);	// また敵を出す
			learnMap_.WaveEndDecay();	// ウェーブが終わったときに、記録をまとめて薄くする
		}
	}

	// 決着がついたら「少し待つ」状態へ
	if (isClear_ || isGameOver_)
	{
		update_ = &GameScene::EndWaitUpdate;
		stateFrame_ = 0;
	}
}

void GameScene::EndWaitUpdate(Input&)
{
	// 「CLEAR!」「GAME OVER」を少し見せてから、フェードアウトへ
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
		// ChangeScene の後はこのシーンが消えているので、すぐ return
		controller_.ChangeScene(std::make_shared<ResultScene>(controller_, isClear_, playFrame_));
		return;
	}
}

// ================ NormalUpdate の中身 ================

void GameScene::RecordPlayer()
{
	// 0.1秒ごとに、プレイヤーの真ん中がいるマスを数える
	if (playFrame_ % kRecordInterval == 0)
	{
		float centerX = player_.GetX() + player_.GetSize() / 2;
		float centerY = player_.GetY() + player_.GetSize() / 2;
		learnMap_.Record(centerX, centerY);

		// ---- よけ方の学習：敵の弾が近くにあるときだけ、よける方向を記録する ----
		// 前に記録した位置と今の位置の差を求める（前の位置は、Init で決まった位置を覚えておいたもの）
		float moveX = player_.GetX() - prevRecordX_;
		float moveY = player_.GetY() - prevRecordY_;
		// 敵の弾が近くにあるときだけ、よける方向を記録する（敵の弾が近くにないときは、よける必要がないので記録しない）
		if (IsEnemyShotNear())
		{
			dodgeMap_.Record(moveX, moveY);
		}
		// 次の「動いた量」を覚えておく
		prevRecordX_ = player_.GetX();
		prevRecordY_ = player_.GetY();
	}

	learnMap_.Decay();	// 学習データを少し薄くする（毎フレーム）
	dodgeMap_.Decay();	// よけ方の学習データも少し薄くする（毎フレーム）
}

bool GameScene::IsEnemyShotNear() const
{
	float playerX = player_.GetX() + player_.GetSize() / 2.0f;
	float playerY = player_.GetY() + player_.GetSize() / 2.0f;

	for (const Shot& shot  : enemyShots_.GetShots())
	{
		if (!shot.IsExist())continue;	// 存在していない弾は無視

		// 弾の中心座標
		float dx = shot.GetX() + shot.GetSize() / 2.0f - playerX;
		float dy = shot.GetY() + shot.GetSize() / 2.0f - playerY;

		// 距離の2乗どうしで比べる
		if (dx * dx + dy * dy < kDodgeNearDist * kDodgeNearDist)
		{
			return true;	// 近くにある
		}	
	}
	return false;	// 近くにない
}

void GameScene::PlayerShoot(Input& input)
{
	// クールタイムを1減らす（0 より小さくはしない）
	if (shotCooldown_ > 0)
	{
		shotCooldown_--;
	}

	// リロード中：残り時間を1減らし、0 になったら弾を満タンに戻す。リロード中は撃てない
	if (reloadFrame_ > 0)
	{
		reloadFrame_--;
		if (reloadFrame_ == 0)
		{
			ammo_ = kAmmoMax;
		}
		return;
	}

	if (shotCooldown_ > 0) return;				// まだ待ち中なら撃たない
	if (!input.IsPressed("shot")) return;		// 押している間ずっと撃てる（押しっぱなしで連射）

	// 銃口から撃つ（弾の大きさのずらしは ShotManager がやってくれる）
	float centerX, centerY;
	player_.GetMuzzlePos(centerX, centerY);

	// 撃てたときだけ、次に撃てるまで待たせる（弾が全部使用中なら次のフレームでまた試す）
	if (playerShots_.FireAngle(centerX, centerY, player_.GetAngle(), kShotSpeed, GetColor(255, 255, 0)))
	{
		shotCooldown_ = kPlayerShotInterval;
		ammo_--;					// 1発使った
		if (ammo_ <= 0)
		{
			reloadFrame_ = kReloadFrame;	// 撃ち切ったら自動でリロード開始
		}
	}
}

void GameScene::DrawDebugInfo()
{
	if (!kDebugInfo) return;

	constexpr int kLineNum = 12;	// 下で描く行の数（行を増やしたらここも増やす）
	int bgH = kDebugPad * 2 + kLineNum * kDebugLineH;	// 枠の高さ

	// 半透明の黒い枠（後ろのヒートマップや敵が少し透けて見える）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, kDebugBgAlpha);
	DrawBox(kDebugX, kDebugY, kDebugX + kDebugW, kDebugY + bgH, GetColor(0, 0, 0), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);	// 元に戻す（戻さないと、このあと描くもの全部が半透明になる）

	int x = kDebugX + kDebugPad;
	int y = kDebugY + kDebugPad;
	unsigned int white = GetColor(255, 255, 255);
	unsigned int gray = GetColor(170, 170, 170);
	unsigned int yellow = GetColor(255, 255, 0);

	// 1行描いたら y を1行ぶん下げる、をくり返す
	// ① FPS（60 近くなら正常。下がっていたら処理が重い）
	DrawFormatString(x, y, white, L"FPS      : %.1f", GetFPS());
	y += kDebugLineH;

	// ② プレイ時間（分:秒）
	int sec = playFrame_ / 60;
	DrawFormatString(x, y, white, L"TIME     : %d:%02d", sec / 60, sec % 60);	// %02d は「2けた・足りなければ0で埋める」
	y += kDebugLineH;

	// ③ 今の入力機器（パッドをさわると PAD、マウスを動かすと KEY+MOUSE に変わるはず）
	DrawFormatString(x, y, debugIsPad_ ? yellow : white, L"INPUT    : %s", debugIsPad_ ? L"PAD" : L"KEY+MOUSE");
	y += kDebugLineH;

	// ④⑤ スティックの値（デッドゾーン処理のあと。倒していないなら 0.00）
	DrawFormatString(x, y, gray, L"L STICK  : %+.2f, %+.2f", debugLeftStick_.x, debugLeftStick_.y);	// %+.2f は「符号付き・小数2けた」
	y += kDebugLineH;
	DrawFormatString(x, y, gray, L"R STICK  : %+.2f, %+.2f", debugRightStick_.x, debugRightStick_.y);
	y += kDebugLineH;

	// ⑥ 自機の位置と HP
	DrawFormatString(x, y, white, L"PLAYER   : %4.0f, %4.0f  HP %d/%d",
		player_.GetX(), player_.GetY(), player_.GetHP(), player_.GetMaxHp());
	y += kDebugLineH;

	// ⑦ 弾数（リロード中なら残り秒も）
	if (reloadFrame_ > 0)
	{
		DrawFormatString(x, y, yellow, L"AMMO     : RELOAD %.1fs", reloadFrame_ / kFps);
	}
	else
	{
		DrawFormatString(x, y, white, L"AMMO     : %d/%d", ammo_, kAmmoMax);
	}
	y += kDebugLineH;

	// ⑧ 画面にある弾の数（最大数に近づいていたら、最大数を増やす目安）
	DrawFormatString(x, y, gray, L"SHOTS    : P %d/%d  E %d/%d",
		CountActiveShots(playerShots_), kPlayerShotMax, CountActiveShots(enemyShots_), kEnemyShotMax);
	y += kDebugLineH;

	// ⑨ ウェーブ（残り時間。0 になったら敵が出なくなり、全滅でつぎのウェーブ）
	int waveLeft = kWaveTimeFrame - waveFrame_;
	if (waveLeft < 0) waveLeft = 0;
	DrawFormatString(x, y, white, L"WAVE     : %d/%d  LEFT %.1fs%s",
		wave_, kWavePerArea, waveLeft / kFps, waveLeft == 0 ? L" (STOP)" : L"");
	y += kDebugLineH;

	// ⑩ 敵の数と倒した数
	// 「WAVE 3/10」= このウェーブで倒した数 / 倒す数（表の値）
	DrawFormatString(x, y, white, L"ENEMY    : %d  KILL %d  WAVE %d/%d",
		enemyManager_.GetEnemyCount(), enemyManager_.GetKillCount(),
		enemyManager_.GetKillCount() - waveStartKill_, kWaveTable[waveArea_ - 1][wave_ - 1].killCount);
	y += kDebugLineH;

	// ⑪⑫ よけ方の学習（敵の弾が近いあいだは黄色。数字が大きい向きが「よけるクセ」）
	// R=右 DR=右下 D=下 DL=左下 L=左 UL=左上 U=上 UR=右上 STOP=止まる
	unsigned int dodgeColor = IsEnemyShotNear() ? yellow : white;
	DrawFormatString(x, y, dodgeColor, L"DODGE    : R%.0f DR%.0f D%.0f DL%.0f",
		dodgeMap_.GetCount(0), dodgeMap_.GetCount(1), dodgeMap_.GetCount(2), dodgeMap_.GetCount(3));
	y += kDebugLineH;
	DrawFormatString(x, y, dodgeColor, L"           L%.0f UL%.0f U%.0f UR%.0f STOP%.0f",
		dodgeMap_.GetCount(4), dodgeMap_.GetCount(5), dodgeMap_.GetCount(6), dodgeMap_.GetCount(7),
		dodgeMap_.GetCount(DodgeMap::kStopIndex));
}

void GameScene::DrawAmmo()
{
	if (reloadFrame_ > 0)
	{
		// リロード中：弾12発ぶんの幅のゲージが、だんだん黄色でうまっていく
		int fullW = kAmmoMax * (kAmmoW + kAmmoGap) - kAmmoGap;	// 四角12個ぶんの幅
		int doneW = fullW * (kReloadFrame - reloadFrame_) / kReloadFrame;	// たまった割合（0 → fullW）
		DrawBox(kAmmoX, kAmmoY, kAmmoX + fullW, kAmmoY + kAmmoH, GetColor(80, 80, 80), true);
		DrawBox(kAmmoX, kAmmoY, kAmmoX + doneW, kAmmoY + kAmmoH, GetColor(255, 255, 0), true);
		DrawString(kAmmoX + fullW + 8, kAmmoY, L"RELOAD", GetColor(255, 255, 0));
		return;
	}

	// ふだん：残っている弾は黄色、使った弾は灰色の四角で並べる
	for (int i = 0; i < kAmmoMax; ++i)
	{
		int left = kAmmoX + i * (kAmmoW + kAmmoGap);	// i 個目の四角の左端
		unsigned int color = (i < ammo_) ? GetColor(255, 255, 0) : GetColor(80, 80, 80);
		DrawBox(left, kAmmoY, left + kAmmoW, kAmmoY + kAmmoH, color, true);
	}
}

void GameScene::EnemyShoot()
{
	float playerCenterX = player_.GetX() + player_.GetSize() / 2.0f;
	float playerCenterY = player_.GetY() + player_.GetSize() / 2.0f;

	// 敵が狙う場所を決めるための情報（自機の真ん中・場所の学習・よけ方の学習）
	AimInfo info = { playerCenterX, playerCenterY, learnMap_, dodgeMap_ };

	// 全部の敵を見て、撃てる敵（攻撃アニメが発射のコマまで来た敵）にだけ撃たせる
	for (auto& enemy : enemyManager_.GetEnemies())
	{
		bool isAiming = enemy->IsAttacking() && !enemy->IsDying();	// 構えている最中か

		// 構えていない（被弾で構えが中断された・やられ中など）なら、覚えた狙いは忘れる
		if (!isAiming)
		{
			enemy->ClearAim();
		}

		// 予告：学習する敵は、構えた瞬間に狙う場所を決めて覚える（撃つまで DrawAimMarks で見せる）
		// 「まだ覚えていない」かつ「この構えでまだ撃っていない」ときだけ（撃ったあとに決め直さないように）
		if (isAiming && enemy->GetAimStyle() != AimStyle::None
			&& !enemy->HasAim() && !enemy->HasFiredThisAttack())
		{
			float aimX, aimY;
			enemy->GetAimPos(info, aimX, aimY);
			enemy->LockAim(aimX, aimY, playerCenterX, playerCenterY);
		}

		// 構えている間は、狙う方を向かせる（予告があれば狙う場所、なければ自機）
		if (isAiming)
		{
			enemy->FaceTo(enemy->HasAim() ? enemy->GetAimX() : playerCenterX);
		}

		if (!enemy->IsReadyToShoot()) continue;

		ShootFrom(*enemy, info);
		enemy->ResetShotTimer(kEnemyShotInterval);	// 次に撃てるまで待たせる
		enemy->ClearAim();	// 撃ったので予告を消す
		enemy->OnShot();	// 撃ったことを敵に知らせる（ボスはここで次の攻撃に進む。ResetShotTimer より後に呼ぶ）
	}
}

void GameScene::ShootFrom(const Enemy& enemy, const AimInfo& info)
{
	// 敵の真ん中から撃つ
	float centerX = enemy.GetX() + enemy.GetSize() / 2.0f;
	float centerY = enemy.GetY() + enemy.GetSize() / 2.0f;

	// 全方向に撃つ敵（設置型）：まわりに同じ間隔で1発ずつ撃つ
	int radialNum = enemy.GetRadialNum();
	if (radialNum > 0)
	{
		float step = DX_PI_F * 2.0f / radialNum;	// 1発ごとの角度の間（8発なら 45度）
		// 毎回同じ向きだと「弾が来ないすき間」が決まってしまうので、スタートの角度をランダムにずらす
		float start = Random::Float(0.0f, step);
		for (int i = 0; i < radialNum; i++)
		{
			enemyShots_.FireAngle(centerX, centerY, start + step * i, kEnemyShotSpeed, GetColor(255, 255, 255));
		}
		return;
	}

	// 狙う場所（真ん中）
	// 予告で覚えた場所があればそこへ（予告と違う場所に撃つと、読み合いにならないため）
	// なければ、敵に「どこ狙う？」と今聞く（普通の敵は、撃つ瞬間の自機を狙う）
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

	// 真ん中どうしを渡せば、弾の大きさのずらしは ShotManager がやってくれる
	// 色は白＝「絵の色をそのまま使う」（敵の弾の絵はもともと赤いので、色を掛けない）
	enemyShots_.FireTo(centerX, centerY, aimX, aimY, kEnemyShotSpeed, GetColor(255, 255, 255));
}

void GameScene::CheckHit()
{
	// ---- 当たり判定A：プレイヤーの弾 → 敵 ----
	Collision::CheckShotsToEnemies(playerShots_, enemyManager_, kPlayerShotDamage);

	// ---- 当たり判定B：敵の弾 → プレイヤー ----
	bool isJustDodge = Collision::CheckShotsToPlayer(enemyShots_, player_, kEnemyShotDamage);

	// 見切り：ダッシュで敵の弾をすり抜けたら、スローを始める（1回のダッシュで1回だけ）
	if (isJustDodge && !isJustDodgeUsed_)
	{
		slowFrame_ = kSlowFrame;
		isJustDodgeUsed_ = true;
	}

	// 当たり判定のあとで、プレイヤーがやられていたらゲームオーバー
	if (!player_.IsExist())
	{
		isGameOver_ = true;
	}
}

// ================ Draw ================

void GameScene::NormalDraw()
{
	// 背景（紺色 ＋ 星空 ＋ 惑星）。一番最初に描く
	background_.Draw();

	// 学習データ（ヒートマップとマス目）は、背景のすぐ上に描く
	learnMap_.DrawDebug();
	DrawAimMarks();		// 予告（線・矢印・照準・光るマス。ヒートマップの上、キャラの下）

	player_.Draw();
	playerShots_.Draw();	// プレイヤーの弾を全部描く

	enemyManager_.Draw();
	enemyShots_.Draw();		// 敵の弾を全部描く

	DrawSlowEffect();	// 見切りのスロー中の見た目（キャラの上、HP などの表示の下）


	DrawBox(10,10,250,26,GetColor(80,80,80),true);
	int hpWidth = 240*player_.GetHP()/player_.GetMaxHp();
	DrawBox(10,10,10+hpWidth,26,GetColor(0,255,0),true);
	DrawAmmo();		// 残りの弾数（HPバーの下）
	DrawBoss();		// ボスの HP バーと「WARNING」（ボスの番だけ）
	DrawDebugInfo();	// デバッグ情報（右上。kDebugInfo が false なら何も描かない）
//	DrawString(0, 0, L"GameScene", GetColor(255, 255, 255));
//	DrawFormatString(0, 16, GetColor(255, 255, 255), L"FRAME:%d", playFrame_);
//	DrawFormatString(0, 32, GetColor(255, 255, 255), L"倒した数:%d / %d",
//		enemyManager_.GetKillCount(), kClearKillCount);
	// ウェーブが始まってから少しのあいだだけ「WAVE 2/5」のように表示する
	if (waveFrame_ < kWaveBannerFrame)
	{
		// %d には、うしろに書いた数が順番に入る（1つ目の %d → wave_、2つ目の %d → kWavePerArea）
		DrawFormatString(600, 300, GetColor(255, 255, 255), L"WAVE %d/%d", wave_, kWavePerArea);
	}
	if (isGameOver_)
	{
		DrawString(580, 340, L"GAME OVER", GetColor(255, 0, 0));
	}
	if (isClear_)
	{
		DrawString(600, 340, L"CLEAR!", GetColor(255, 255, 0));
	}
}

void GameScene::DrawAimMarks()
{
	// 照準をゆっくり点滅させて目立たせる（sin は -1〜1 なので、0〜1 に直す）
	float pulse = 0.5f + 0.5f * sinf(playFrame_ * kAimPulseSpeed);

	for (const auto& enemy : enemyManager_.GetEnemies())
	{
		if (!enemy->HasAim()) continue;	// 狙う場所を決めていない敵は描かない

		float aimX = enemy->GetAimX();
		float aimY = enemy->GetAimY();
		float enemyX = enemy->GetX() + enemy->GetSize() / 2.0f;
		float enemyY = enemy->GetY() + enemy->GetSize() / 2.0f;
		AimStyle style = enemy->GetAimStyle();

		// 色：狙撃型（マスを読む）は赤、回避学習型（よけ方を読む）は緑
		unsigned int color = (style == AimStyle::Cell) ? GetColor(255, 70, 70) : GetColor(80, 255, 140);

		if (style == AimStyle::Cell)
		{
			// 狙うマスを光らせる（「よくいる場所を覚えられている」が見える）
			int left = static_cast<int>(aimX) / LearnMap::kCellSize * LearnMap::kCellSize;	// マスの左上
			int top = static_cast<int>(aimY) / LearnMap::kCellSize * LearnMap::kCellSize;
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 40 + static_cast<int>(50 * pulse));
			DrawBox(left, top, left + LearnMap::kCellSize, top + LearnMap::kCellSize, color, true);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			DrawBox(left, top, left + LearnMap::kCellSize, top + LearnMap::kCellSize, color, false);
		}
		else if (style == AimStyle::Lead)
		{
			// 構えたときの自機から、「よけた先」への矢印（「よける向きを読まれている」が見える）
			// 「止まる」を読まれたときは長さ0なので、矢印は出ずに自機に照準だけが出る
			DrawArrow(enemy->GetAimFromX(), enemy->GetAimFromY(), aimX, aimY, color);
		}

		// 敵から狙う場所への細い線（どの敵が狙っているか）
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, kAimLineAlpha);
		DrawLineAA(enemyX, enemyY, aimX, aimY, color, 1.0f);
		SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

		// 照準マーク（円 ＋ 上下左右の短い線）
		float r = kAimMarkRadius + 4.0f * pulse;
		DrawCircleAA(aimX, aimY, r, 24, color, false, 2.0f);
		DrawLineAA(aimX - r - 6.0f, aimY, aimX - r + 6.0f, aimY, color, 2.0f);	// 左
		DrawLineAA(aimX + r - 6.0f, aimY, aimX + r + 6.0f, aimY, color, 2.0f);	// 右
		DrawLineAA(aimX, aimY - r - 6.0f, aimX, aimY - r + 6.0f, color, 2.0f);	// 上
		DrawLineAA(aimX, aimY + r - 6.0f, aimX, aimY + r + 6.0f, color, 2.0f);	// 下
	}
}

void GameScene::DrawBoss()
{
	if (!isBossWave_) return;	// ボスの番でなければ何も描かない

	// ---- 「WARNING」（出てきてから kBossBannerFrame の間だけ、点滅させる） ----
	if (bossFrame_ < kBossBannerFrame && (bossFrame_ / 15) % 2 == 0)	// 15フレームごとに表示・非表示を切り替える
	{
		int oldSize = GetFontSize();
		SetFontSize(40);
		const wchar_t* text = L"WARNING : ANALYZER CORE";	// 世界観「解析される」に合わせて、ボス＝解析の本体
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		DrawString((Game::kScreenWidth - textW) / 2, 300, text, GetColor(255, 60, 60));
		SetFontSize(oldSize);	// 必ず元に戻す！
	}

	// ---- HP バー（画面の下の真ん中） ----
	// ボスを探す（いなければ＝もう消えたなら、バーは描かない）
	for (const auto& enemy : enemyManager_.GetEnemies())
	{
		if (!enemy->IsBoss()) continue;

		// 残りの割合で幅を決める（例：HP 30 / 100 なら 600 × 30 / 100 = 180px）
		int hpW = kBossBarW * enemy->GetHp() / EnemyBoss::kMaxHp;
		// 半分を切ったら（怒り）赤、それまでは紫
		unsigned int color = (enemy->GetHp() <= EnemyBoss::kMaxHp / 2) ? GetColor(255, 60, 60) : GetColor(200, 0, 255);

		DrawBox(kBossBarX, kBossBarY, kBossBarX + kBossBarW, kBossBarY + kBossBarH, GetColor(60, 60, 60), true);	// 下地
		DrawBox(kBossBarX, kBossBarY, kBossBarX + hpW, kBossBarY + kBossBarH, color, true);					// 残り
		DrawBox(kBossBarX, kBossBarY, kBossBarX + kBossBarW, kBossBarY + kBossBarH, GetColor(255, 255, 255), false);	// 枠
		DrawString(kBossBarX, kBossBarY - 18, L"ANALYZER CORE", GetColor(255, 255, 255));
		break;	// ボスは1体だけなので、見つけたら終わり
	}
}

void GameScene::DrawSlowEffect()
{
	if (slowFrame_ <= 0) return;

	// 画面全体を青くする（始まった瞬間が一番濃く、スローが終わるにつれて薄くなる）
	int alpha = kSlowTintAlpha * slowFrame_ / kSlowFrame;
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
	DrawBox(0, 0, Game::kScreenWidth, Game::kScreenHeight, GetColor(80, 140, 255), true);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 始まってから kJustTextFrame の間だけ、自機の上に「PREDICTION FAILED」を出す
	int elapsed = kSlowFrame - slowFrame_;	// スローが始まってからのフレーム数
	if (elapsed < kJustTextFrame)
	{
		int oldSize = GetFontSize();	// 元の文字の大きさを覚えておく
		SetFontSize(kJustTextSize);
		const wchar_t* text = kJustText;
		int textW = GetDrawStringWidth(text, static_cast<int>(wcslen(text)));
		int x = static_cast<int>(player_.GetX() + player_.GetSize() / 2.0f) - textW / 2;	// 自機の真上の真ん中
		int y = static_cast<int>(player_.GetY()) - 70;
		DrawString(x, y, text, GetColor(150, 230, 255));
		SetFontSize(oldSize);	// 必ず元に戻す！（戻さないと、ほかの文字も大きくなる）
	}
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
	playerShots_(kPlayerShotMax),	// プレイヤーの弾を kPlayerShotMax 個用意する
	enemyShots_(kEnemyShotMax),		// 敵の弾を kEnemyShotMax 個用意する
	shotCooldown_(0),				// 最初からすぐ撃てる（ヘッダーの順番にそろえて一番上へ）
	ammo_(kAmmoMax),				// 最初は弾が満タン
	reloadFrame_(0),				// 最初はリロードしていない
	prevRecordX_(0.0f),				// 位置はコンストラクタの中で、player_.Init() のあとに入れ直す
	prevRecordY_(0.0f),
	debugIsPad_(false),				// デバッグ表示用（NormalUpdate で毎フレーム入れ直す）
	debugLeftStick_(),
	debugRightStick_(),
	playFrame_(0),
	stateFrame_(kFadeInterval),
	waveArea_(kStartArea),	// 最初は kStartArea 区画目から（ふつうは 1）
	wave_(kStartWave),				// 最初は kStartWave ウェーブ目から（ふつうは 1。表示「WAVE 1/○」にそのまま使える）
	waveFrame_(0),					// まだ時間はたっていない（0 から増えていく）
	waveStartKill_(0),				// 最初はまだ1体も倒していない
	isBossWave_(false),				// 最初はボスの番ではない
	bossFrame_(0),
	isGameOver_(false),
	isClear_(false),
	slowFrame_(0),					// 最初はスローしていない
	isJustDodgeUsed_(false),
	// 最初の状態は「フェードイン」
	update_(&GameScene::FadeInUpdate),
	draw_(&GameScene::FadeDraw)
{
	// 前の SceneMain::Init() の中身
	player_.Init();
	playerShots_.Init();
	enemyShots_.Init();

	// 弾の絵（素材：Alien Takeover）
	// 自機の弾は上向きの絵なので、π/2（90度）回して「飛ぶ向き = 絵の上」にそろえる
	// 敵の弾は右向きの絵なので、ずれは 0
	playerShots_.SetImage(L"date/Gun/base_bullet.png", DX_PI / 2);
	enemyShots_.SetImage(L"date/Enemy/Slitherer/slitherer_projectile.png", 0.0);
	learnMap_.Init();
	dodgeMap_.Init();
	prevRecordX_ = player_.GetX();	// 最初の位置（Init で決まった位置）を覚えておく
	prevRecordY_ = player_.GetY();
	background_.Init();

	// 設置型を「よくいるマス」に出せるように、場所の学習を敵の管理役に見せる
	enemyManager_.SetLearnMap(&learnMap_);

	// 最初のウェーブのデータを敵の管理役に渡す（表は 0 番から。kStartWave が 1 なら kWaveTable[0] = WAVE 1）
	enemyManager_.SetWaveData(kWaveTable[kStartArea - 1][kStartWave - 1]);
}

GameScene::~GameScene()
{
	// 前の SceneMain::End() の中身
	player_.End();
}

void GameScene::Update(Input& input)
{
	(this->*update_)(input);
}

void GameScene::Draw()
{
	(this->*draw_)();
}

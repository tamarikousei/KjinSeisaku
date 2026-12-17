#include <DxLib.h>
#include <memory>

#include "../Input.h"

#include "SceneController.h"
#include "GameScene.h"
#include "ResultScene.h"
#include "AnalysisScene.h"
#include "../Game/Enemy.h"
#include "../Game/AimMarks.h"
#include "../Game/Collision.h"
#include "../Game.h"
#include "../Random.h"

// GameScene は「ゲーム中の全部を、決まった順番で呼ぶ係」
// 中身が大きいものは、別のクラスに分けてある（12/14 に分けた）
//   ・ウェーブと区画の流れ、ボスの表示 … WaveManager（Game/WaveManager.cpp）
//   ・自機の銃（弾数・リロード）       … PlayerGun（Game/PlayerGun.cpp）
//   ・予告の見た目                     … AimMarks（Game/AimMarks.cpp）
//   ・当たり判定                       … Collision（Game/Collision.cpp）
// ※ デバッグ用の kStartWave / kStartArea は WaveManager.cpp の先頭に引っ越した

namespace
{
	constexpr int kPlayerShotMax = 40;		// プレイヤーの弾の最大数（連射で画面に約32発出るので余裕をもって40）
	constexpr int kEnemyShotMax = 60;		// 敵の弾の最大数（ボスが怒ると1回に18発撃つので、40 から増やした）
	constexpr int kPlayerShotDamage = 1;	// プレイヤーの弾が敵に当たったときのダメージ

	constexpr int kEnemyShotInterval = 120;	// 敵1体が弾を撃つ間隔（2秒。敵が増えたので前の60より長く）
	constexpr float kEnemyShotSpeed = 5.0f;	// 敵の弾の速さ
	constexpr int kEnemyShotDamage = 10;		// 敵の弾が当たったときのダメージ
	constexpr int kEnemyBodyDamage = 10;		// 敵の体に当たったときのダメージ（体当たり。今は弾と同じ）

	constexpr int kRecordInterval = 6;		// 学習：記録する間隔（60fps × 0.1秒 = 6フレーム）
	constexpr float kDodgeNearDist = 150.0f;	// よけ方の学習：敵の弾がこの距離（px）より近いときだけ記録する（弾の速さ 5px なら約0.5秒で届く距離）

	// ---- 見切り（ダッシュで敵の弾をすり抜けたら、敵がスローになる） ----
	constexpr int kSlowFrame = 60;			// スローが続くフレーム数（1秒）。この間、敵と敵の弾は半分の速さ
	constexpr int kSlowTintAlpha = 50;		// スロー中に画面にかける青の濃さ（始まった瞬間が一番濃く、だんだん薄くなる）
	// 見切りの文字は、敵の解析システムの側から見た「予測失敗」にする（世界観「解析される」に合わせる）
	constexpr const wchar_t* kJustText = L"PREDICTION FAILED";
	constexpr int kJustTextFrame = 45;		// 見切りの文字を出しておくフレーム数
	constexpr int kJustTextSize = 24;		// 見切りの文字の大きさ（英語で長いので 32 より小さめ。横幅 約200px）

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
	gun_.Update(input, player_, playerShots_);	// 押していたら撃つ（弾数・リロードも gun_ の中）
	playerShots_.Update();	// プレイヤーの弾を全部動かす

	if (isEnemyFrame)
	{
		enemyManager_.Update();	// 出現・全部の敵の動き・やられた敵の削除
		EnemyShoot();
		enemyShots_.Update();	// 敵の弾を全部動かす
	}

	CheckHit();

	// ---- ウェーブの流れ（中身は WaveManager。ここでは「起きたこと」に合わせて動くだけ） ----
	switch (waveManager_.Update(enemyManager_))
	{
	case WaveEvent::NextWave:
		learnMap_.WaveEndDecay();	// ウェーブが終わったときに、記録をまとめて薄くする
		break;

	case WaveEvent::NextArea:
		learnMap_.WaveEndDecay();	// 区画が変わっても、記録は ×0.8 で引き継ぐ
		// 解析画面をゲームの上にかぶせる（ゲームはそのあいだ止まる。閉じると区画の WAVE 1 から続く）
		// GetArea() はもう次の区画になっているので、終わった区画は GetArea() - 1
		controller_.PushScene(std::make_shared<AnalysisScene>(controller_, waveManager_.GetArea() - 1, learnMap_, dodgeMap_));
		break;

	case WaveEvent::AllClear:
		isClear_ = true;	// 全部の区画が終わった → クリア
		break;

	default:	// None・BossAppear（ボスを出すのは WaveManager がやっている）
		break;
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

		// 予告：学習する敵は、構えた瞬間に狙う場所を決めて覚える（撃つまで AimMarks で見せる）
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
			enemyShots_.FireAngle(centerX, centerY, start + step * i, kEnemyShotSpeed, enemy.GetShotColor());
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
	// 色は敵の種類の色（何を読んで撃ってきたかが、弾の色でわかる）
	enemyShots_.FireTo(centerX, centerY, aimX, aimY, kEnemyShotSpeed, enemy.GetShotColor());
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

	// ---- 当たり判定C：敵の体 → プレイヤー（体当たり） ----
	// 弾で無敵時間が始まっていたら、Player::Hit の中でダメージなしになる（二重に減らない）
	Collision::CheckEnemiesToPlayer(enemyManager_, player_, kEnemyBodyDamage);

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
	AimMarks::Draw(enemyManager_.GetEnemies(), playFrame_);	// 予告（線・矢印・照準・光るマス。ヒートマップの上、キャラの下）

	player_.Draw();
	playerShots_.Draw();	// プレイヤーの弾を全部描く

	enemyManager_.Draw();
	enemyShots_.Draw();		// 敵の弾を全部描く

	DrawSlowEffect();	// 見切りのスロー中の見た目（キャラの上、HP などの表示の下）


	DrawBox(10,10,250,26,GetColor(80,80,80),true);
	int hpWidth = 240*player_.GetHP()/player_.GetMaxHp();
	DrawBox(10,10,10+hpWidth,26,GetColor(0,255,0),true);
	gun_.Draw();		// 残りの弾数（HPバーの下）
	waveManager_.Draw(enemyManager_);	// 「WAVE 1/2」と、ボスの番ならボスの HP バー・「WARNING」
	DrawDebugInfo();	// デバッグ情報（右上。kDebugInfo が false なら何も描かない）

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
	if (gun_.GetReloadFrame() > 0)
	{
		DrawFormatString(x, y, yellow, L"AMMO     : RELOAD %.1fs", gun_.GetReloadFrame() / kFps);
	}
	else
	{
		DrawFormatString(x, y, white, L"AMMO     : %d/%d", gun_.GetAmmo(), PlayerGun::kAmmoMax);
	}
	y += kDebugLineH;

	// ⑧ 画面にある弾の数（最大数に近づいていたら、最大数を増やす目安）
	DrawFormatString(x, y, gray, L"SHOTS    : P %d/%d  E %d/%d",
		CountActiveShots(playerShots_), kPlayerShotMax, CountActiveShots(enemyShots_), kEnemyShotMax);
	y += kDebugLineH;

	// ⑨ ウェーブ（残り時間。0 になったら敵が出なくなり、全滅でつぎのウェーブ）
	int waveLeft = waveManager_.GetWaveLeftFrame();
	DrawFormatString(x, y, white, L"WAVE     : %d-%d/%d  LEFT %.1fs%s",
		waveManager_.GetArea(), waveManager_.GetWave(), WaveManager::kWavePerArea,
		waveLeft / kFps, waveLeft == 0 ? L" (STOP)" : L"");
	y += kDebugLineH;

	// ⑩ 敵の数と倒した数
	// 「WAVE 3/10」= このウェーブで倒した数 / 倒す数（表の値）
	DrawFormatString(x, y, white, L"ENEMY    : %d  KILL %d  WAVE %d/%d",
		enemyManager_.GetEnemyCount(), enemyManager_.GetKillCount(),
		waveManager_.GetWaveKill(enemyManager_), waveManager_.GetKillTarget());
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
	prevRecordX_(0.0f),				// 位置はコンストラクタの中で、player_.Init() のあとに入れ直す
	prevRecordY_(0.0f),
	debugIsPad_(false),				// デバッグ表示用（NormalUpdate で毎フレーム入れ直す）
	debugLeftStick_(),
	debugRightStick_(),
	playFrame_(0),
	stateFrame_(kFadeInterval),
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
	// 敵の弾は、素材と同じ色で作った丸いドット絵（白い体に、敵の色を掛ける）
	// 前の赤い絵（slitherer_projectile.png）は、ほかの色を掛けても黒っぽくなるだけなので使わない
	enemyShots_.SetOrbImage(L"date/Enemy/Shot/enemy_shot.png", L"date/Enemy/Shot/enemy_shot_shine.png");
	learnMap_.Init();
	dodgeMap_.Init();
	prevRecordX_ = player_.GetX();	// 最初の位置（Init で決まった位置）を覚えておく
	prevRecordY_ = player_.GetY();
	background_.Init();

	// 設置型を「よくいるマス」に出せるように、場所の学習を敵の管理役に見せる
	enemyManager_.SetLearnMap(&learnMap_);

	// 最初のウェーブのデータを敵の管理役に渡す
	waveManager_.Init(enemyManager_);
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

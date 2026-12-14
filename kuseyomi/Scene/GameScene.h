#pragma once
#include "Scene.h"
#include "../Game/Player.h"
#include "../Game/ShotManager.h"
#include "../Game/EnemyManager.h"
#include "../Game/LearnMap.h"
#include "../Game/DodgeMap.h"
#include "../Game/Background.h"
#include "../Game/WaveManager.h"
#include "../Game/PlayerGun.h"
#include "../Vec2.h"

class Enemy;
struct AimInfo;	// 参照で受け取るだけなので、中身（Enemy.h）はいらない

// ゲーム中のシーン（前の SceneMain の中身を引っ越したもの）
class GameScene : public Scene
{
private:
	Player player_;						// プレイヤー
	ShotManager playerShots_;			// プレイヤーの弾（最大数は GameScene.cpp の kPlayerShotMax）
	EnemyManager enemyManager_;			// 敵の出現と管理（何体でも出せる）
	ShotManager enemyShots_;			// 敵の弾（最大数は GameScene.cpp の kEnemyShotMax）
	LearnMap learnMap_;					// 学習データ（マスごとの滞在回数）
	DodgeMap dodgeMap_;					// 学習データ（弾が近いときに、どっちへよけたか）
	float prevRecordX_;					// 前に記録したときのプレイヤーの位置（動いた量を出すのに使う）
	float prevRecordY_;
	Background background_;				// 背景（紺色 ＋ 星空 ＋ 惑星）
	WaveManager waveManager_;			// ウェーブと区画の流れ・ボスの表示
	PlayerGun gun_;						// 自機の銃（連射・弾数・リロード）

	// ---- デバッグ表示用（Draw では input を使えないので、Update で写しておく） ----
	bool debugIsPad_;		// パッドで遊んでいるか
	Vec2 debugLeftStick_;	// 左スティックの値
	Vec2 debugRightStick_;	// 右スティックの値
	int playFrame_;		// ゲームが始まってからのフレーム数（記録・敵の射撃・タイムに使う）
	int stateFrame_;	// フェードや待ち時間に使うカウンタ
	bool isGameOver_;	// プレイヤーがやられたか
	bool isClear_;		// 決まった数の敵を倒したか
	int slowFrame_;			// 見切りのスローの残りフレーム数（0 ならスローしていない）
	bool isJustDodgeUsed_;	// 今のダッシュで、もう見切りが起きたか（1回のダッシュで1回だけにする）

	// ---- 状態ごとの Update / Draw（TitleScene と同じしくみ） ----
	using UpdateFunc_t = void (GameScene::*)(Input&);
	using DrawFunc_t = void (GameScene::*)();
	UpdateFunc_t update_;
	DrawFunc_t draw_;

	void FadeInUpdate(Input&);			// フェードイン中
	void NormalUpdate(Input& input);	// ゲーム中
	void EndWaitUpdate(Input&);			// 決着してから少し待つ
	void FadeOutUpdate(Input&);			// フェードアウト中 → リザルトへ

	void NormalDraw();	// 通常
	void FadeDraw();	// フェード中（通常 ＋ 黒いセロファン）

	// ---- NormalUpdate の中身を、役割ごとに分けたもの ----
	// （ウェーブの流れ → WaveManager、自機の銃 → PlayerGun、予告の見た目 → AimMarks に引っ越した）
	void RecordPlayer();				// 学習：プレイヤーの居場所を記録する
	bool IsEnemyShotNear() const;		// 敵の弾がプレイヤーの近くにあるか
	void EnemyShoot();					// 撃てる敵に撃たせる
	void ShootFrom(const Enemy& enemy, const AimInfo& info);	// 敵1体から1発撃つ（予告で覚えた場所があればそこへ）
	void CheckHit();					// 当たり判定（中身は Collision クラスにまかせる）
	void DrawDebugInfo();				// デバッグ情報を右上に描く
	void DrawSlowEffect();				// 見切りのスロー中の見た目（画面を青く・「PREDICTION FAILED」の文字）

public:
	GameScene(SceneController& ctrl);
	~GameScene();

	void Update(Input& input) override;
	void Draw() override;
};

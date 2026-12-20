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
#include "../Game/ZoneManager.h"
#include "../Game/PlayerHud.h"
#include "../Game/PlayData.h"
#include "../Vec2.h"

class Enemy;
struct AimInfo;

// ゲーム中のシーン
class GameScene : public Scene
{
private:
	Player player_;
	ShotManager playerShots_;
	EnemyManager enemyManager_;
	ShotManager enemyShots_;
	LearnMap learnMap_;					// 居場所の記録
	DodgeMap dodgeMap_;					// よけ方の記録
	float prevRecordX_;					// 前回記録した位置
	float prevRecordY_;
	Background background_;
	WaveManager waveManager_;
	PlayerGun gun_;
	ZoneManager zones_;					// 予測ゾーン爆撃
	PlayerHud hud_;						// 左上の HP と弾数

	// ---- デバッグ表示用（Update で写す） ----
	bool debugIsPad_;
	Vec2 debugLeftStick_;
	Vec2 debugRightStick_;
	int playFrame_;		// ゲーム開始からのフレーム数
	int stateFrame_;	// フェード・待ち時間用
	bool isGameOver_;
	bool isClear_;
	int slowFrame_;			// スローの残り
	bool isJustDodgeUsed_;	// このダッシュで見切り済みか
	int shakeFrame_;		// 画面の揺れの残り
	int worldScreen_;		// ゲームの世界を描く画面（揺らすため。UI は描かない）

	// ---- リトライ・成績 ----
	AreaStartData areaStart_;	// 今の区画が始まったときの状態（リトライで戻す）
	int killBase_;			// リトライ前までに倒した数（enemyManager_ の数に足す）
	int readShot_;			// 読んで撃たれた数（合計）
	int readHit_;			// そのうち当たった数（合計）
	int areaReadShot_;		// この区画の分（解析画面に出す）
	int areaReadHit_;

	// ---- 連携（設置型でよけさせた先を、回避学習型が撃つ） ----
	int comboFrame_;		// 設置型が撃ってから、連携で撃つまでの残り（0 なら連携なし）
	int linkFrame_;			// 連携の線を描く残り
	float linkFromX_;		// 連携の線（撃った敵 → 狙った場所）
	float linkFromY_;
	float linkToX_;
	float linkToY_;

	bool isUpdatedThisFrame_;	// このフレームに Update されたか（ポーズ中は false → 照準を描かない）

	// ---- 状態ごとの Update / Draw ----
	using UpdateFunc_t = void (GameScene::*)(Input&);
	using DrawFunc_t = void (GameScene::*)();
	UpdateFunc_t update_;
	DrawFunc_t draw_;

	void FadeInUpdate(Input&);
	void NormalUpdate(Input& input);
	void EndWaitUpdate(Input&);			// 決着後の待ち → リザルトを上に重ねる

	void NormalDraw();
	void FadeDraw();

	// ---- NormalUpdate の中身 ----
	void RecordPlayer();				// 居場所・よけ方を記録
	bool IsEnemyShotNear() const;
	void EnemyShoot();					// 撃てる敵に撃たせる
	void ShootFrom(const Enemy& enemy, const AimInfo& info);	// 敵1体から撃つ
	void AddZones(int num, float playerX, float playerY);	// よくいるマスにゾーンを出す
	void FireCombo(const AimInfo& info);	// 連携：回避学習型によけた先を撃たせる
	void CheckHit();
	void SaveAreaStart();				// 今の状態を「区画の始まり」として覚える
	ResultData MakeResult() const;		// リザルトに渡すもの
	void Setup(const AreaStartData* retry);	// コンストラクタの中身（retry が nullptr なら最初から）
	void DrawLink();					// 連携の線
	void DrawDebugInfo();				// 右上のデバッグ表示
	void DrawSlowEffect();				// スロー中の見た目

public:
	GameScene(SceneController& ctrl);
	GameScene(SceneController& ctrl, const AreaStartData& retry);	// リトライ：区画の始まりから
	~GameScene();

	void Update(Input& input) override;
	void Draw() override;
};

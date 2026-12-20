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

	// ---- 状態ごとの Update / Draw ----
	using UpdateFunc_t = void (GameScene::*)(Input&);
	using DrawFunc_t = void (GameScene::*)();
	UpdateFunc_t update_;
	DrawFunc_t draw_;

	void FadeInUpdate(Input&);
	void NormalUpdate(Input& input);
	void EndWaitUpdate(Input&);			// 決着後の待ち
	void FadeOutUpdate(Input&);			// → リザルトへ

	void NormalDraw();
	void FadeDraw();

	// ---- NormalUpdate の中身 ----
	void RecordPlayer();				// 居場所・よけ方を記録
	bool IsEnemyShotNear() const;
	void EnemyShoot();					// 撃てる敵に撃たせる
	void ShootFrom(const Enemy& enemy, const AimInfo& info);	// 敵1体から撃つ
	void AddZones(int num, float playerX, float playerY);	// よくいるマスにゾーンを出す
	void CheckHit();
	void DrawDebugInfo();				// 右上のデバッグ表示
	void DrawSlowEffect();				// スロー中の見た目

public:
	GameScene(SceneController& ctrl);
	~GameScene();

	void Update(Input& input) override;
	void Draw() override;
};

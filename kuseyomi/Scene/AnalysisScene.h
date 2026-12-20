#pragma once
#include "Scene.h"
#include "../Game/DodgeMap.h"	// kDirNum

class LearnMap;

// 解析画面：区画の終わりにゲームの上にかぶせる（決定で PopScene → ゲーム再開）
// よくいる場所・よけ方のくせ・読まれた率を見せる
class AnalysisScene : public Scene
{
private:
	int frame_;					// 出てからのフレーム数
	int clearArea_;				// 終わった区画
	const LearnMap& learnMap_;	// GameScene の記録を見るだけ

	// ---- 最初に1回だけ集計 ----
	bool hasPlaceData_;
	float maxCount_;		// 一番濃いマスの回数
	int hotRow_;			// 一番濃いマス
	int hotCol_;
	int hotRegion_;			// 一番いた場所（3×3 の 0〜8）
	int hotRegionRate_;		// その割合（%）

	bool hasDodgeData_;
	int dodgeRate_[DodgeMap::kDirNum];	// 向きごとの割合（%）
	int topDodgeDir_;					// 一番多い向き

	int readShot_;		// この区画で読んで撃たれた数
	int readHit_;		// そのうち当たった数

	bool isPad_;			// ボタン案内をパッド用にするか
	int smallFontHandle_;	// ボタン案内の文字

	void AnalyzePlace();
	void AnalyzeDodge(const DodgeMap& dodgeMap);

	void DrawHeatmap() const;	// 左：ミニマップ
	void DrawPlace() const;		// 右上：よくいる場所
	void DrawDodge() const;		// 右下：よけ方の棒グラフ
	void DrawReadRate() const;	// 一番下：読まれた率

public:
	AnalysisScene(SceneController& ctrl, int clearArea, const LearnMap& learnMap, const DodgeMap& dodgeMap,
		int readShot, int readHit);
	~AnalysisScene();

	void Update(Input& input) override;
	void Draw() override;
};

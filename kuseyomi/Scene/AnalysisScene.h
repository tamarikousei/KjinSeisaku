#pragma once
#include "Scene.h"
#include "../Game/DodgeMap.h"	// DodgeMap::kDirNum（向きの数）を配列の大きさに使うため

class LearnMap;	// 「LearnMap というクラスがある」とだけ伝える（中身は .cpp で include する）

// 解析画面：区画の終わりに、ゲームの上にかぶせて出す（PushScene）
// 決定ボタンで PopScene すると、ゲームが止まったところから続く
// 「あなたはここにいがち」「こっちへよけがち」を見せて、敵が何を読んでいるかをプレイヤーに伝える
class AnalysisScene : public Scene
{
private:
	int frame_;					// 出てからのフレーム数（最初の1秒はボタンを受けつけない、に使う）
	int clearArea_;				// 解析した区画の番号（いま終わった区画。表示用）
	const LearnMap& learnMap_;	// 居場所の記録（GameScene のものを見せてもらう。書きかえないので const）

	// ---- 作ったときに1回だけ計算しておく結果（解析画面のあいだはゲームが止まっていて、記録は変わらないため） ----
	bool hasPlaceData_;		// 居場所の記録があるか（全部0なら false）
	float maxCount_;		// 一番濃いマスの回数（ミニマップの色の濃さの基準にする）
	int hotRow_;			// 一番濃いマス（縦）
	int hotCol_;			// 一番濃いマス（横）
	int hotRegion_;			// 一番いた場所（画面を 3×3 に分けた番号 0〜8。0:左上 … 4:真ん中 … 8:右下）
	int hotRegionRate_;		// その場所にいた割合（%）

	bool hasDodgeData_;					// よけ方の記録があるか（全部0なら false）
	int dodgeRate_[DodgeMap::kDirNum];	// 向きごとの割合（%）
	int topDodgeDir_;					// 一番多いよけ方の向き（0〜8）

	void AnalyzePlace();						// 居場所の記録を集計する
	void AnalyzeDodge(const DodgeMap& dodgeMap);	// よけ方の記録を集計する

	void DrawHeatmap() const;	// 左：居場所のミニマップ
	void DrawPlace() const;		// 右上：よくいる場所を言葉で出す
	void DrawDodge() const;		// 右下：よけ方のくせを棒グラフで出す

public:
	// clearArea：いま終わった区画の番号　learnMap / dodgeMap：GameScene が持っている記録
	AnalysisScene(SceneController& ctrl, int clearArea, const LearnMap& learnMap, const DodgeMap& dodgeMap);

	void Update(Input& input) override;
	void Draw() override;
};

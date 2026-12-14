#pragma once
#include <string>
#include <vector>
#include "Shot.h"

// 弾をまとめて管理するクラス
// ・決まった数の弾を最初に用意しておき、空いている弾を使い回す
// ・全部の弾を動かす・描く
// ・撃つときは「真ん中の位置」を渡すだけでいい（弾の大きさのずらしはここでやる）
//
// プレイヤーの弾用と、敵の弾用で、1つずつ作って使う
class ShotManager
{
public:
	// 弾のリストの型。長いので名前を付けておく
	using Shots_t = std::vector<Shot>;

	// maxNum : 同時に画面に出せる弾の最大数
	explicit ShotManager(int maxNum);

	void Init();	// 全部の弾を「使っていない」状態にする
	void Update();	// 全部の弾を動かす
	void Draw();	// 全部の弾を描く

	// 弾の絵を決める（Init のあとに1回呼ぶ。呼ばなければ、色付きの丸で描く）
	// path        : 絵のパス
	// angleOffset : 絵の向きのずれ（絵が右向きなら 0、上向きなら π/2）
	void SetImage(const std::wstring& path, double angleOffset);

	// 丸いドット絵の弾にする（敵の弾）。体の絵に弾の色を掛けて、光の絵を上から重ねる。回さない
	// 絵は tools/make_shots.ps1 で作る
	void SetOrbImage(const std::wstring& bodyPath, const std::wstring& shinePath);

	// 角度を指定して1発撃つ
	// centerX, centerY : 弾の真ん中を出したい位置
	// 空いている弾がなくて撃てなかったときは false を返す
	bool FireAngle(float centerX, float centerY, float angle, float speed, unsigned int color);

	// 目標に向かって1発撃つ
	// centerX, centerY : 弾の真ん中を出したい位置
	// targetCenterX, targetCenterY : 狙う場所の真ん中
	// 空いている弾がなくて撃てなかったときは false を返す
	bool FireTo(float centerX, float centerY, float targetCenterX, float targetCenterY, float speed, unsigned int color);

	Shots_t& GetShots();	// 全部の弾（当たり判定に使う）
	const Shots_t& GetShots() const;	// 全部の弾（読むだけ。const の関数から使う）

private:
	Shot* FindFreeShot();	// 使っていない弾を1つ探す（なければ nullptr）

	Shots_t shots_;	// 弾の入れ物（最初に maxNum 個作っておく）
	int handle_;			// 弾の絵（-1 なら四角を描く）
	double angleOffset_;	// 絵の向きのずれ
	int shineHandle_;		// 丸い弾の光の絵（-1 ならふつうの弾。SetOrbImage で入る）
};

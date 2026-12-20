#pragma once
#include <string>
#include <vector>
#include "Shot.h"

// 弾をまとめて管理（最初に用意して使い回す）
// 自機用・敵用で1つずつ作る
class ShotManager
{
public:
	using Shots_t = std::vector<Shot>;

	explicit ShotManager(int maxNum);	// 同時に出せる最大数

	void Init();
	void Update();
	void Draw();

	// 弾の絵（angleOffset：絵の向きのずれ）
	void SetImage(const std::wstring& path, double angleOffset);

	// 丸いドット絵の弾（敵用。tools/make_shots.ps1 で作る）
	void SetOrbImage(const std::wstring& bodyPath, const std::wstring& shinePath);

	// 撃つ（位置は真ん中で渡す。空きがなければ false）
	bool FireAngle(float centerX, float centerY, float angle, float speed, unsigned int color);
	// isRead：読んで撃った弾（読まれた率に数える）
	bool FireTo(float centerX, float centerY, float targetCenterX, float targetCenterY, float speed, unsigned int color, bool isRead = false);

	Shots_t& GetShots();
	const Shots_t& GetShots() const;

private:
	Shot* FindFreeShot();	// 空いている弾（なければ nullptr）

	Shots_t shots_;
	int handle_;			// 弾の絵（-1 なら丸）
	double angleOffset_;
	int shineHandle_;		// 丸い弾の光（-1 ならふつうの弾）
};

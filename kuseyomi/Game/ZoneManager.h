#pragma once

// 予測ゾーン爆撃：よくいるマスを光らせて、少したったらマスまるごと爆発させる
// 予告（赤く点滅）→ 爆発（当たる）→ 焦げ跡（だんだん消える）
class ZoneManager
{
public:
	static constexpr int kZoneMax = 12;	// 同時に出せる数（焦げ跡が残るぶん多め）

	ZoneManager();
	~ZoneManager();

	void Init();
	void Add(float x, float y);	// x, y：マスの左上
	int Update();				// このフレームに爆発した数を返す（画面の揺れに使う）
	void DrawUnder(int frame) const;	// 予告と焦げ跡（自機や敵より下）。frame：点滅用
	void DrawOver() const;				// フラッシュと炎（自機や敵より上）

	// 爆発中のゾーンに、円（自機）が重なっているか
	bool IsHit(float centerX, float centerY, float radius) const;

private:
	static constexpr int kAnimNum = 8;	// 爆発のコマ数

	struct Zone
	{
		float x;		// マスの左上
		float y;
		int timer;		// 出てからのフレーム数
		bool isExist;
	};
	Zone zones_[kZoneMax];

	int animHandles_[kAnimNum];	// 爆発の絵（tools/make_explosion.ps1）
	int scorchHandle_;			// 焦げ跡の絵

	bool IsBlasting(const Zone& zone) const;	// 当たる間か
	void DrawWarning(const Zone& zone, int frame) const;
};

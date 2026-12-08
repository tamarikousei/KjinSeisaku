#pragma once

// ゲーム画面の背景（紺色 ＋ 星空 ＋ 惑星）
// 素材：date/Background（Alien_Takeover の Environment/Background から持ってきたもの）
class Background
{
public:
	Background();

	void Init();	// 画像を読み込む
	void Update();	// 星をゆっくり流す
	void Draw() const;

private:
	int starsHandle_;	// 星空（透明の上に星が散っている 256×256。画面に敷き詰めて使う）
	int planetBigHandle_;	// 大きい惑星（輪っかつき）
	int planetSmallHandle_;	// 小さい惑星
	float scroll_;	// 星が流れた距離（px）

	void DrawStars(float scroll, int offset, int alpha) const;	// 星を1枚ぶん敷き詰める
};

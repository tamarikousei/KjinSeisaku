#pragma once

// 背景（紺色 ＋ 星空 ＋ 惑星）
class Background
{
public:
	Background();

	void Init();	// 画像を読む
	void Update();	// 星を流す
	void Draw() const;

private:
	int starsHandle_;	// 星空（256×256 を敷き詰める）
	int planetBigHandle_;	// 大きい惑星
	int planetSmallHandle_;	// 小さい惑星
	float scroll_;	// 流れた距離

	void DrawStars(float scroll, int offset, int alpha) const;
};

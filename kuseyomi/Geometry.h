#pragma once
// 2次元ベクトル
struct Vector2 {
	float x, y;
	void Normalize();	// 長さを1にする

	Vector2 Normalized()const;

	float Length()const;

	Vector2 operator-(const Vector2& right)const;	// 引き算

	Vector2 operator-()const;	// 向きを逆に

	Vector2 operator*(float scale)const;
	Vector2 operator/(float div)const;

	void operator+=(const Vector2& vec);
	void operator-=(const Vector2& vec);
	void operator*=(float scale);
	void operator/=(float div);

};

float Dot(const Vector2& lvec, const Vector2& rvec);	// 内積

Vector2 operator+(const Vector2& left, const Vector2& right);

using Position2 = Vector2;	// 座標用の別名

// 大きさ（縦横）
struct Size {
	int w;
	int h;
};
float DegreeToRadian(float degree);	// 度 → ラジアン

// 円
struct Circle {
	Position2 pos;// 中心
	float radius;
	void Draw(unsigned int color);// デバッグ用
};

// 矩形
struct Rect {

};

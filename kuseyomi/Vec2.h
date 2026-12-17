#pragma once
#include <cmath>

class Vec2
{
public:
	float x;
	float y;

public:
	Vec2() : Vec2(0.0f,0.0f) {}
	Vec2(float x_, float y_):
		x(x_),
		y(y_)
	{}

	// 長さの2乗
	float SqLength() const
	{
		return (x * x) + (y * y);
	}

	float Length() const
	{
		return sqrtf(SqLength());
	}

	// 長さを1にする（0 ならそのまま）
	void Normalize()
	{
		float len = Length();
		if (len == 0.0f)	return;
		x /= len;
		y /= len;
	}
};
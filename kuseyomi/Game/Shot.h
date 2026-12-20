#pragma once
class Shot
{
public:
	Shot();
	~Shot();

	void Init();
	void End();
	void Update();
	// handle：-1 なら丸で描く / angleOffset：絵の向きのずれ
	void Draw(int handle, double angleOffset);
	// 丸いドット絵の弾（回さない）。body に色を掛け、shine を重ねる
	void DrawOrb(int bodyHandle, int shineHandle);

	float GetX() const { return x_; }
	float GetY() const { return y_; }
	bool IsExist() const { return isExist_; }
	bool IsRead() const { return isRead_; }			// 読んで撃った弾か（読まれた率に使う）
	void SetRead(bool isRead) { isRead_ = isRead; }
	int GetSize() const;

	void Fire(float x, float y);	// 真上に撃つ
	void FireAngle(float x, float y, float angle, float speed, unsigned int color);
	void FireTo(float x, float y, float targetX, float targetY, float speed, unsigned int color);

	void Erase();

private:

	float x_;
	float y_;
	float speed_;
	float vx_; // 1フレームの移動量
	float vy_;
	unsigned int color_;

	bool isExist_;
	bool isRead_;

};


#pragma once
class Shot
{
public:
	Shot();
	~Shot();

	void Init();
	void End();
	void Update();
	// handle      : 弾の絵（-1 なら、色付きの丸＋白い芯で描く）
	// angleOffset : 絵の向きのずれ（絵が右向きなら 0、上向きなら π/2）
	void Draw(int handle, double angleOffset);
	// 丸いドット絵の弾（敵の弾）を描く。回さない（ドット絵を回すとガタガタになるので）
	// bodyHandle  : 体の絵（color_ を掛ける）
	// shineHandle : 光の絵（色を掛けずに上から重ねる）
	void DrawOrb(int bodyHandle, int shineHandle);

	float GetX() const { return x_; }//X座標を取得する
	float GetY() const { return y_; }//Y座標を取得する
	bool IsExist() const { return isExist_; }//存在しているかどうかを取得する
	int GetSize() const;//大きさを取得する

	void Fire(float x, float y);//弾を発射する（真上に飛ぶ）
	void FireAngle(float x, float y, float angle, float speed, unsigned int color);//角度を指定して発射する
	void FireTo(float x, float y, float targetX, float targetY, float speed, unsigned int color);//目標に向かって発射する

	void Erase();//弾を消す（何かに当たったときに呼ぶ）

private:

	float x_; //X座標
	float y_; //Y座標
	float speed_; //移動速度
	float vx_; //1フレームにXに進む量
	float vy_; //1フレームにYに進む量
	unsigned int color_; //弾の色

	bool isExist_; //存在フラグ

};


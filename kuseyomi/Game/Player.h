#pragma once

class Input;	// Update で受け取るだけなので、中身（#include）はいらない。「そういうクラスがある」とだけ伝える

enum class AnimType
{
	Idle,
	Run,
	Dash,
	Hurt,
	Die,
	Num,
};

// 自機の絵の向き（素材のフォルダ1つ＝1つの向き）
// 絵はどれも「右寄り」なので、左寄りの向きは左右反転して作る（5方向 ＋ 反転 ＝ 8方向）
enum class PlayerDir
{
	Back,			// 上（背中）      … date/Player/Back
	UpDiagonal,		// 右上（斜め後ろ） … date/Player/Up_Diagonal
	Side,			// 右              … date/Player/Side
	DownDiagonal,	// 右下（斜め前）   … date/Player/Down_Diagonal
	Front,			// 下（正面）      … date/Player/Front
	Num,			// 向きの数（配列の大きさに使う）
};


class Player
{
public:
	 Player();
	 ~Player();

	 void Init();
	 void End();
	 void Update(const Input& input);	// 入力（キーマウ・パッド）は Input から受け取る
	 void Draw();

	 float GetX() const { return x_; }//X座標を取得する
	 float GetY() const { return y_; }//Y座標を取得する
	 float GetAngle() const { return angle_; }//向いている角度を取得する
	 bool IsExist() const { return isExist_; }//存在しているかどうかを取得する
	 bool IsDashing() const { return dashFrame_ > 0; }//ダッシュ中かどうかを取得する（残りフレームがあればダッシュ中）
	 int GetSize() const;//大きさを取得する

	 int GetHP()const;
	 int GetMaxHp()const;

	 void Hit(int damage);//敵の弾が当たったときに呼ぶ

	 // 銃口の位置（弾をここから出す）
	 void GetMuzzlePos(float& outX, float& outY) const;

private:
	int drawhandle_;
	float x_; //X座標
	float y_; //Y座標
	float speed_; //移動速度
	float angle_; //向いている角度（ラジアン。0が右、時計回りに増える）

	static constexpr int kDirNum = static_cast<int>(PlayerDir::Num);	// 向きの数（5）
	static constexpr int kIdleFrameNum = 4;	// idle のコマ数（192 ÷ 48 = 4）
	static constexpr int kRunFrameNum = 6;	// run のコマ数（288 ÷ 48 = 6）
	static constexpr int kDashFrameNum = 10;	// dash のコマ数（480 ÷ 48 = 10）
	// 画像ハンドル。[向き][コマ番号] の2次元配列（例：runHandle_[Front][2] は「正面の run の3コマ目」）
	int idleHandle_[kDirNum][kIdleFrameNum];
	int runHandle_[kDirNum][kRunFrameNum];
	int dashHandle_[kDirNum][kDashFrameNum];
	bool isMove_;	// 移動中かどうか（移動中なら true、止まっているなら false）
	int sideidle_;	// idle / run のコマの番号
	int animFrame_;	// アニメーションのフレーム番号（0〜kIdleFrameNum-1）
	int gunHandle_;	// 銃の画像ハンドル（照準の向きに回して描く）
	PlayerDir dir_;	// 今の絵の向き（照準の向きから決める）
	bool isLeft_;	// 左右反転するか（左寄りの向きなら true）

	void UpdateDir();	// 照準（ダッシュ中はダッシュ）の向きから、dir_ と isLeft_ を決める
	void DrawGun() const;	// 銃を照準の向きに回して描く（体の前に描くか後ろに描くかは Draw で決める）

	int hp_;	// HP（0〜kMaxHp）
	int invincibleFrame_;	// ダメージを受けた後の無敵時間の残りフレーム数
	int dashFrame_;// ダッシュの残りフレーム数
	int dashCooldown_;// 次にダッシュできるまでの残りフレーム数
	float dashDirX_;// ダッシュする向き
	float dashDirY_;// ↑と同じ

	struct AfterImage
	{
		float x;		// 置いたときのx
		float y;		// 置いたときのy
		int handle;		// 置いたときの画像ハンドル
		bool isLeft;		// 置いたときの左右反転フラグ
		int life;		// 置いたときの残りフレーム数（0になったら消える）
	};
	static constexpr int kAfterImageNum = 5;	// 残像の数
	AfterImage afterImages_[kAfterImageNum];	// 残像の情報
	int afterImageIndex_;	// 次に置く残像の番号（0〜kAfterImageNum-1）


	bool isExist_; //存在フラグ

};


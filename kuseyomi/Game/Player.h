#pragma once

class Input;

enum class AnimType
{
	Idle,
	Run,
	Dash,
	Hurt,
	Die,
	Num,
};

// 自機の絵の向き（左寄りは反転で作る → 8方向）
enum class PlayerDir
{
	Back,			// 上
	UpDiagonal,		// 右上
	Side,			// 右
	DownDiagonal,	// 右下
	Front,			// 下
	Num,
};


class Player
{
public:
	 Player();
	 ~Player();

	 void Init();
	 void End();
	 void Update(const Input& input);
	 void Draw();

	 float GetX() const { return x_; }
	 float GetY() const { return y_; }
	 float GetAngle() const { return angle_; }
	 float GetSpeed() const { return speed_; }
	 void SetAngle(float angle);	// 照準の向きを外から変える（照準アシスト用）
	 bool IsExist() const { return isExist_; }
	 bool IsDashing() const { return dashFrame_ > 0; }
	 int GetSize() const;

	 int GetHP()const;
	 int GetMaxHp()const;
	 void SetHp(int hp);	// リトライで区画の始まりの HP に戻す

	 void Hit(int damage);	// ダメージを受ける（無敵中は無視）

	 void GetMuzzlePos(float& outX, float& outY) const;	// 銃口の位置

private:
	int drawhandle_;
	float x_;
	float y_;
	float speed_;
	float angle_; // 照準の角度（ラジアン）

	static constexpr int kDirNum = static_cast<int>(PlayerDir::Num);
	static constexpr int kIdleFrameNum = 4;
	static constexpr int kRunFrameNum = 6;
	static constexpr int kDashFrameNum = 10;
	// [向き][コマ]
	int idleHandle_[kDirNum][kIdleFrameNum];
	int runHandle_[kDirNum][kRunFrameNum];
	int dashHandle_[kDirNum][kDashFrameNum];
	bool isMove_;
	int sideidle_;	// 今のコマ番号
	int animFrame_;	// コマ送りのタイマー
	int gunHandle_;
	PlayerDir dir_;	// 絵の向き
	bool isLeft_;	// 左右反転

	void UpdateDir();	// 照準の向きから dir_ と isLeft_ を決める
	void DrawGun() const;

	int hp_;
	int invincibleFrame_;	// 無敵の残り
	int dashFrame_;// ダッシュの残り
	int dashCooldown_;// 次のダッシュまで
	float dashDirX_;// ダッシュの向き
	float dashDirY_;

	struct AfterImage
	{
		float x;
		float y;
		int handle;
		bool isLeft;
		int life;		// 残り（0 で消える）
	};
	static constexpr int kAfterImageNum = 5;
	AfterImage afterImages_[kAfterImageNum];
	int afterImageIndex_;	// 次に使う残像


	bool isExist_;

};


#pragma once
#include <string>
#include <vector>

class LearnMap;

class DodgeMap;

// 敵のアニメの種類
enum class EnemyAnim
{
	Move,	// 移動（ループ）
	Attack,	// 攻撃（1回）
	Hit,	// 被弾（1回）
	Die,	// やられ
	Num,	// 種類の数
};

// 予告の見せ方
enum class AimStyle
{
	None,	// 予告なし
	Cell,	// マスを読む（狙撃型）
	Lead,	// よけ方を読む（回避学習型）
	// ボスは攻撃に合わせて上のどれかを返す
};

struct AimInfo
{
		float playerX_;		// 自機の真ん中
		float playerY_;
		const LearnMap& learnMap_;	// 居場所の記録
		const DodgeMap& dodgeMap_;	// よけ方の記録
		float shotSpeed_;		// 敵の弾の速さ（先読みの距離に使う）
		float playerSpeed_;		// 自機の速さ
};


// 全部の敵の親クラス
// 親：位置・大きさ・HP・アニメなど共通のもの
// 子：動き方・撃ち方
class Enemy
{
public:
	// x, y：出現位置（左上） / color：種類の色（体・弾）
	// 普通＝水色、狙撃＝赤、回避＝緑、設置＝オレンジ
	Enemy(float x, float y, int size, int hp, unsigned int color, float speed);

	virtual ~Enemy() {}	// 子のデストラクタも呼ばれるように virtual

	virtual void Update() = 0;	// 動き（子で必ず書く）

	virtual void GetAimPos(const AimInfo& info, float& outX, float& outY)const = 0;

	void UpdateDying();	// やられ中の処理
	void UpdateAnim();	// コマを進める

	virtual void Draw() const;	// 今のコマを描く（画像がなければ四角）

	void OnHit(int damage);	// 弾が当たった

	// ---- 射撃タイマー ----
	// タイマー0 → 攻撃アニメ → 発射のコマで撃てる → 撃つ
	void TickShotTimer();					// 毎フレーム呼ぶ
	bool IsReadyToShoot() const;			// 今撃てるか
	void ResetShotTimer(int frame);			// 撃った後に次までの時間をセット
	bool IsAttacking() const { return anim_ == EnemyAnim::Attack; }
	void FaceTo(float targetX);				// targetX の方を向く
	bool HasFiredThisAttack() const { return hasFired_; }

	// ---- 撃ち方（子で上書き） ----
	virtual int GetRadialNum() const { return 0; }	// 全方向の弾数（0 なら狙って1発）
	virtual bool IsStationary() const { return false; }	// 動かない敵か
	virtual int GetZoneNum() const { return 0; }	// 構えたときに光らせるマスの数（0 ならゾーン爆撃なし）
	virtual int GetShotZoneNum() const { return 0; }	// 撃ったときに光らせるマスの数（設置型）

	// 予告した弾のほかに撃つ弾の狙う場所（数を返す。最大 kExtraShotMax）
	static constexpr int kExtraShotMax = 2;
	virtual int GetExtraShots(const AimInfo& info, float outX[], float outY[]) const { return 0; }
	virtual bool IsBoss() const { return false; }
	virtual void OnShot() {}	// 撃った直後に呼ばれる（ボスの攻撃切り替え用）
	virtual unsigned int GetShotColor() const { return color_; }	// 弾の色

	// ---- 予告 ----
	virtual AimStyle GetAimStyle() const { return AimStyle::None; }
	void LockAim(float aimX, float aimY, float fromX, float fromY);	// 狙う場所を決める（from は自機の真ん中）
	void ClearAim() { hasAim_ = false; }
	bool HasAim() const { return hasAim_; }
	float GetAimX() const { return aimX_; }
	float GetAimY() const { return aimY_; }
	float GetAimFromX() const { return aimFromX_; }
	float GetAimFromY() const { return aimFromY_; }

	bool IsDead() const { return isDead_; }
	bool IsDying() const { return isDying_; }
	float GetX() const { return x_; }		// 左上
	float GetY() const { return y_; }
	int GetSize() const { return size_; }
	int GetHp() const { return hp_; }

protected:
	float x_;				// 左上
	float y_;
	int size_;				// 大きさ(px)
	int hp_;
	unsigned int color_;	// 種類の色
	bool isDead_;			// 消えた
	bool isDying_;			// やられアニメ中
	int deathTimer_;			// やられアニメの残り
	int shotTimer_;			// 次に撃つまでの残り

	float speed_;			// px/フレーム

	// ---- アニメ ----
	std::vector<int> animHandles_[static_cast<int>(EnemyAnim::Num)];	// 種類ごとのコマ（空なら絵なし）
	EnemyAnim anim_;		// 今のアニメ
	int animTimer_;			// アニメ開始からのフレーム数
	bool isLeft_;			// 左向き（反転して描く）
	double drawScale_;		// 描く倍率
	int fireFrame_;			// 何コマ目で撃つか
	bool hasFired_;			// この攻撃でもう撃ったか

	// ---- 予告 ----
	bool hasAim_;
	float aimX_;			// 狙う場所
	float aimY_;
	float aimFromX_;		// 決めたときの自機の位置
	float aimFromY_;

	bool MoveTo(float targetX, float targetY);	// 目的地へ動く（着いたら true）

	// よけた先をどれだけ先読みするか（弾が届くまでに自機が動ける距離。上限・下限あり）
	float CalcLeadDist(const AimInfo& info) const;

	virtual unsigned int GetBodyColor() const { return color_; }	// 体の色（ボスは怒りで赤）

	// 横一列の画像をアニメとして読む（ボスは frameSize 72）
	void LoadAnim(EnemyAnim type, const std::wstring& path, int frameNum, int frameSize = 48);

private:
	void PlayAnim(EnemyAnim type);	// アニメを最初から流す
	bool HasAnim(EnemyAnim type) const;
	int GetAnimHandle() const;		// 今描くコマ（-1 なら絵なし）
};

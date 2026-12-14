#pragma once
#include <string>
#include <vector>

class LearnMap;

class DodgeMap;

// 敵のアニメーションの種類（自機の AnimType と名前がかぶらないように EnemyAnim にしている）
enum class EnemyAnim
{
	Move,	// 移動中（ずっとくり返す）
	Attack,	// 撃ったとき（1回だけ流して Move に戻る）
	Hit,	// 弾が当たったとき（1回だけ流して Move に戻る）
	Die,	// やられたとき（やられ中のタイマーに合わせて流す）
	Num,	// 種類の数（配列の大きさに使う）
};

// 予告（構えた瞬間に「ここを狙っている」を見せる）の見せ方
enum class AimStyle
{
	None,	// 予告なし（何も覚えない敵。撃つ瞬間の自機を狙う）
	Cell,	// マスを読む（狙撃型）：狙うマスを光らせて、照準を出す
	Lead,	// よけ方を読む（回避学習型）：自機から「よけた先」への矢印と、照準を出す
	// ボスは専用の見せ方を持たず、今の攻撃に合わせて Cell / Lead / None を返す（EnemyBoss::GetAimStyle）
};

struct AimInfo
{
		float playerX_;		// 真ん中
		float playerY_;		// 真ん中
		const LearnMap& learnMap_;	// 学習マップ（敵が撃つときに使う）
		const DodgeMap& dodgeMap_;	// よけ方マップ（敵の弾が近いあいだは黄色で表示）
};


// すべての敵の「親」になるクラス（基底クラス）
// 狙撃型・設置型・ボスなどは、全部これを継承して作る
//
// 親が持つもの：どの敵にも共通するもの（位置・大きさ・HP・やられたか）
// 子に任せるもの：敵ごとに違うもの（動き方・撃ち方）
class Enemy
{
public:
	// x, y  : 出現する位置（左上）
	// size  : 大きさ(px)
	// hp    : 体力
	// color : 敵の種類の色（体に掛ける色・弾の色。画像が読み込めなかったときは、この色の四角を描く）
	//         何を読んで撃つかで色を分ける：普通＝水色、狙撃（居場所）＝赤、回避（よけ方）＝緑、設置（全方向）＝オレンジ
	Enemy(float x, float y, int size, int hp, unsigned int color, float speed);

	// 親クラスのデストラクタは virtual にしておく
	// （親の型で持っている子を消すとき、子のデストラクタもちゃんと呼ばれるように）
	virtual ~Enemy() {}

	// 毎フレームの動き。中身は敵ごとに違うので、子クラスで必ず書く
	// 「= 0」を付けると「純粋仮想関数」になり、親クラスだけでは実体を作れなくなる
	virtual void Update() = 0;

	virtual void GetAimPos(const AimInfo& info, float& outX, float& outY)const = 0;

	void UpdateDying();	// やられたときのアニメーション用の Update
	void UpdateAnim();	// アニメーションのコマを進める（やられ中も含めて毎フレーム呼ぶ）

	// 描画。親が「今のアニメのコマを描く」という基本の描き方を持っておく
	// 画像がないときは、代わりに color_ の四角を描く
	// 子クラスで違う描き方をしたいときだけ、上書き（override）すればいい
	virtual void Draw() const;

	// 弾が当たったときに呼ぶ。damage の分だけ HP を減らし、0 になったらやられる
	void OnHit(int damage);

	// ---- 射撃タイマー（敵1体ずつが持つ。全員が同時に撃たないように） ----
	// 流れ：タイマーが0になる → 攻撃アニメを始める（構え） → 発射のコマで「撃てる」になる → 撃つ
	void TickShotTimer();					// 毎フレーム呼ぶ。タイマーを1減らし、0になったら攻撃アニメを始める
	bool IsReadyToShoot() const;			// 攻撃アニメが発射のコマまで来ていたら「撃てる」（攻撃の絵がない敵は、タイマーが0なら撃てる）
	void ResetShotTimer(int frame);			// 撃ったあとに呼ぶ。次に撃てるまでのフレーム数をセット
	bool IsAttacking() const { return anim_ == EnemyAnim::Attack; }	// 攻撃アニメ中か
	void FaceTo(float targetX);				// targetX の方を向く（撃つ方向に体を向けるため）
	bool HasFiredThisAttack() const { return hasFired_; }	// 今の攻撃アニメで、もう撃ったか

	// ---- 撃ち方の種類（子クラスで上書きする） ----
	// 全方向に何発撃つか。0 なら「狙う場所へ1発」（ふつうの敵）、8 なら8方向に1発ずつ（設置型）
	virtual int GetRadialNum() const { return 0; }
	// 動かない敵か（設置型）。同じ場所に何体も重ならないように、同時に出す数を決めるのに使う
	virtual bool IsStationary() const { return false; }
	// ボスか（GameScene が、ボスの HP バーを出すのに使う）
	virtual bool IsBoss() const { return false; }
	// 弾を撃った直後に呼ばれる。ふだんは何もしない（ボスが「次の攻撃へ進む」のに使う）
	// GetAimPos や GetRadialNum は const で中身を変えられないので、数字を進めるのはここでやる
	virtual void OnShot() {}
	// 弾の色。ふだんは敵の色と同じ（ボスは今の攻撃に合わせて変える）
	virtual unsigned int GetShotColor() const { return color_; }

	// ---- 予告（構えた瞬間に狙う場所を決めて、撃つまで見せる） ----
	// 予告の見せ方。何も覚えない敵は None のまま。学習する敵は子クラスで上書きする
	virtual AimStyle GetAimStyle() const { return AimStyle::None; }
	// 狙う場所を決めて覚える。fromX, fromY は、そのときの自機の真ん中（矢印の根元に使う）
	void LockAim(float aimX, float aimY, float fromX, float fromY);
	void ClearAim() { hasAim_ = false; }	// 覚えた場所を忘れる（撃ったあと・構えが中断されたとき）
	bool HasAim() const { return hasAim_; }	// 狙う場所を覚えているか
	float GetAimX() const { return aimX_; }	// 狙う場所（真ん中）
	float GetAimY() const { return aimY_; }
	float GetAimFromX() const { return aimFromX_; }	// 決めたときの自機の真ん中
	float GetAimFromY() const { return aimFromY_; }

	bool IsDead() const { return isDead_; }	// やられたか
	bool IsDying() const { return isDying_; }	// やられたときのアニメーション中かどうか
	float GetX() const { return x_; }		// X座標（左上）
	float GetY() const { return y_; }		// Y座標（左上）
	int GetSize() const { return size_; }	// 大きさ
	int GetHp() const { return hp_; }		// 残りの体力

protected:
	// protected：外からは触れないが、子クラスからは触れる
	// （子クラスの Update で x_ や y_ を動かすため）
	float x_;				// X座標（左上）
	float y_;				// Y座標（左上）
	int size_;				// 大きさ(px)
	int hp_;				// 体力
	unsigned int color_;	// 描くときの色
	bool isDead_;			// やられたか
	bool isDying_;			// やられたときのアニメーション中かどうか
	int deathTimer_;			// やられたときのアニメーション用のタイマー（0 でアニメ終了）
	int shotTimer_;			// 次に撃てるまでのフレーム数（0 で撃てる）

	float speed_;			// 移動速度（px/フレーム）

	// ---- アニメーション ----
	// 種類ごとのコマのハンドル（EnemyAnim の数だけ箱がある。空なら「その画像はない」）
	std::vector<int> animHandles_[static_cast<int>(EnemyAnim::Num)];
	EnemyAnim anim_;		// 今流しているアニメ
	int animTimer_;			// 今のアニメが始まってからのフレーム数
	bool isLeft_;			// 左向きか（左に動いたら true。画像を左右反転して描く）
	double drawScale_;		// 絵を何倍で描くか（ふだんは Game::kCharaScale。ボスは大きくする）
	int fireFrame_;			// 攻撃アニメの何コマ目で弾を出すか（子クラスで決める。例：腕を振り下ろすコマ）
	bool hasFired_;			// 今の攻撃アニメで、もう撃ったか（1回の攻撃で2発出ないように）

	// ---- 予告 ----
	bool hasAim_;			// 狙う場所を覚えているか
	float aimX_;			// 狙う場所（真ん中）
	float aimY_;
	float aimFromX_;		// 狙う場所を決めたときの自機の真ん中
	float aimFromY_;

	// 目的の位置に向かってspeed_
	bool MoveTo(float targetX, float targetY);	// targetX, targetY まで speed_ の速さで動く。到達したら true を返す

	// 体の絵に掛ける色（SetDrawBright に渡す）。ふだんは敵の色（ボスは怒りのときだけ赤くする）
	virtual unsigned int GetBodyColor() const { return color_; }

	// 横一列に並んだ画像（1コマ frameSize×frameSize）を読み込んで、type のアニメとして登録する
	// 子クラスのコンストラクタで呼ぶ（例：LoadAnim(EnemyAnim::Move, L"date/Enemy/Walker/walker_run.png", 6)）
	// frameSize を省くと 48（素材の敵の大きさ）。ボスの絵は 72 なので、ボスだけ渡す
	void LoadAnim(EnemyAnim type, const std::wstring& path, int frameNum, int frameSize = 48);

private:
	void PlayAnim(EnemyAnim type);	// アニメを切り替えて、最初のコマから流す
	bool HasAnim(EnemyAnim type) const;	// そのアニメの画像があるか
	int GetAnimHandle() const;		// 今描くコマのハンドル（-1 なら画像なし）
};

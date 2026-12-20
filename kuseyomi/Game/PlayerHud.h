#pragma once

class Player;
class PlayerGun;

// 左上のパネル：HP（10個のブロック）と弾数
// 見た目は「解析される」雰囲気：暗いパネル＋四すみのカギ（照準と同じ形）＋走査線
class PlayerHud
{
public:
	PlayerHud();
	~PlayerHud();

	void Init(const Player& player);
	void Update(const Player& player);	// 減った分を遅れて縮める・被弾の反応
	void Draw(const Player& player, const PlayerGun& gun) const;

private:
	void DrawHp(int x, int y, const Player& player) const;
	void DrawAmmo(int x, int y, const PlayerGun& gun) const;

	int fontHandle_;	// 小さい文字（毎フレーム SetFontSize すると重いので、作っておく）
	int bigFontHandle_;	// 弾数の大きい数字
	int frame_;			// 点滅用
	int lastHp_;		// 前のフレームの HP（減ったかを見る）
	float trailHp_;		// 白く残す HP（遅れて今の HP まで縮む）
	int trailWait_;		// 縮み始めるまでの残り
	int hitFrame_;		// 被弾してからの残り（枠が赤くなって揺れる）
};

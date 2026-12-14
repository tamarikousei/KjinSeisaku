#pragma once
#include "EnemyManager.h"	// 敵のリストの型（EnemyManager::Enemies_t）を使うため

// 予告の見た目（前は GameScene の DrawAimMarks にあった）
// 学習する敵が構えた瞬間に「ここを狙っている」を描く
// ・狙撃型（マスを読む）：狙うマスを赤く光らせる
// ・回避学習型（よけ方を読む）：構えたときの自機から「よけた先」への緑の矢印
// ・どちらも：敵から狙う場所への細い線と、照準マーク
//
// 覚えておくデータがないので、Collision と同じく中身は全部 static
class AimMarks
{
public:
	// enemies：全部の敵（狙う場所を覚えている敵だけ描く）
	// frame  ：ゲームが始まってからのフレーム数（照準の点滅に使う）
	static void Draw(const EnemyManager::Enemies_t& enemies, int frame);

private:
	// 矢印を描く（x1, y1 → x2, y2。先っぽに三角を付ける）
	static void DrawArrow(float x1, float y1, float x2, float y2, unsigned int color);
};

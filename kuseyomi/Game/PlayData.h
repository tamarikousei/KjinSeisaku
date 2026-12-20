#pragma once
#include "LearnMap.h"
#include "DodgeMap.h"

// 区画が始まったときの状態（リトライでここに戻す）
struct AreaStartData
{
	int area = 1;			// 何区画目か（1 から）
	int hp = 0;				// 自機の HP（0 なら満タンで始める）
	int playFrame = 0;		// それまでのプレイ時間
	int killCount = 0;		// それまでに倒した数
	int readShot = 0;		// それまでに読んで撃たれた数
	int readHit = 0;		// そのうち当たった数
	LearnMap learnMap;		// 居場所の記録
	DodgeMap dodgeMap;		// よけ方の記録
};

// リザルト画面に渡すもの
struct ResultData
{
	bool isClear = false;
	int area = 1;			// 最後にいた区画
	int playFrame = 0;		// プレイ時間（フレーム）
	int killCount = 0;		// 倒した数
	int readShot = 0;		// 読んで撃たれた数（予告つきの弾・ゾーン）
	int readHit = 0;		// そのうち当たった数
	AreaStartData retry;	// リトライ用（最後の区画の始まり）
};

// 読まれた率（%）。撃たれていなければ 0
inline int GetReadRate(int readShot, int readHit)
{
	if (readShot <= 0) return 0;
	return readHit * 100 / readShot;
}

#pragma once

// 1ウェーブ分の中身
struct WaveData
{
	int killCount;		// この数だけ倒したらウェーブ終わり
	int maxEnemies;		// 同時に出ていられる敵の最大数
	int sniperRate;		// 狙撃が出る確率
	int dodgeRate;		// 回避学習型が出る確率（%）
	int turretRate;		// 設置型が出る確率（%）。sniperRate・dodgeRate と足して 100 以下にする（残りが普通の敵）
};


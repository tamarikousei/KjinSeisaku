#pragma once

// 1ウェーブ分の設定
struct WaveData
{
	int killCount;		// 倒す数
	int maxEnemies;		// 同時に出る最大数
	int sniperRate;		// 狙撃型（%）
	int dodgeRate;		// 回避学習型（%）
	int turretRate;		// 設置型（%）。3つで 100 以下、残りは普通
};


#pragma once
#include "EnemyManager.h"	// Enemies_t

// パッドの照準アシスト（右スティックの向きの近くに敵がいたら、その敵に合わせる）
// データを持たないので全部 static
class AimAssist
{
public:
	// fromX, fromY：自機の真ん中 / angle：スティックの角度（合わせたら書きかえる）
	// 合わせる敵がいたら true
	static bool Apply(float fromX, float fromY, float& angle, const EnemyManager::Enemies_t& enemies);
};

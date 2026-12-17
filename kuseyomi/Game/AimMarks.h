#pragma once
#include "EnemyManager.h"	// Enemies_t

// 予告の見た目（狙うマス・よけた先の矢印・照準）
// データを持たないので全部 static
class AimMarks
{
public:
	// frame：点滅用のフレーム数
	static void Draw(const EnemyManager::Enemies_t& enemies, int frame);

private:
	static void DrawArrow(float x1, float y1, float x2, float y2, unsigned int color);
};

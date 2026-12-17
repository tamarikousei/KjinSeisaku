#include "Random.h"
#include <random>

namespace
{
	// 乱数のもと（最初の1回だけ作る）
	std::mt19937& GetEngine()
	{
		static std::mt19937 engine(std::random_device{}());	// 毎回ちがう種
		return engine;
	}
}

float Random::Float(float min, float max)
{
	std::uniform_real_distribution<float> dist(min, max);
	return dist(GetEngine());
}

int Random::Int(int min, int max)
{
	std::uniform_int_distribution<int> dist(min, max);
	return dist(GetEngine());
}

#pragma once
#include <random>

class Random
{
public:
	static void Init()
	{
		s_RandomEngine.seed(std::random_device()());//生成一个随机数种子，随机整数
	}

	static float Float()
	{
		static std::uniform_real_distribution<float> dist(0.0f, 1.0f);
		return dist(s_RandomEngine);//相当于在[0,1]区间随机生成一个数
	}
private:
	static std::mt19937 s_RandomEngine;//声明了一个静态对象，但是未实例化对象

};

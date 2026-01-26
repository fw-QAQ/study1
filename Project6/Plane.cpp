#include "Plane.h"
#include "Bullet.h" 

// 析构函数：释放子弹内存
Plane::~Plane()
{
	for (auto& bullet : bullets)
	{
		delete bullet;
		bullet = nullptr;
	}
	bullets.clear();
}

// 清理无效子弹
void Plane::clearInvalidBullets()
{
	for (auto it = bullets.begin(); it != bullets.end();)
	{
		if ((*it)->isDelete)
		{
			delete* it;
			*it = nullptr;
			it = bullets.erase(it);
		}
		else
		{
			++it;
		}
	}
}
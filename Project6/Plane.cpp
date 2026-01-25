#include "Plane.h"
#include "Bullet.h" 

// 飞机基类析构函数：释放所有子弹内存
Plane::~Plane()
{
    // 析构时释放所有子弹内存，避免泄漏
    for (auto& bullet : bullets)
    {
        delete bullet;
        bullet = nullptr;
    }
    bullets.clear();
}

// 清理无效子弹（核心内存管理逻辑）
void Plane::clearInvalidBullets()
{
    for (auto it = bullets.begin(); it != bullets.end();)
    {
        if ((*it)->isDelete)
        {
            delete* it;   // 释放子弹内存
            *it = nullptr;
            it = bullets.erase(it); // 从容器移除
        }
        else
        {
            ++it;
        }
    }
}
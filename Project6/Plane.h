#pragma once
#include <graphics.h>
#include <vector>

// 前向声明Bullet类
class Bullet;

class Plane
{
public:
    int p_x, p_y;           // 飞机坐标
    int p_w, p_h;           // 飞机宽高
    int p_speed=10;            // 飞机移动速度
    int p_hp=100;               // 飞机血量

    std::vector<Bullet*> bullets; // 飞机的子弹容器

    // 构造函数
    Plane(int x, int y, int w, int h, int speed, int hp)
        : p_x(x), p_y(y), p_w(w), p_h(h), p_speed(speed), p_hp(hp)
    {
    }

    virtual ~Plane();

    // 纯虚函数：更新逻辑
    virtual void UPDATE() = 0;

    // 纯虚函数：绘制飞机
    virtual void DRAW() = 0;

    // 发射子弹（从飞机中上部生成子弹）
    virtual void shoot() = 0;

    // 清理无效子弹（飞出屏幕/碰撞后销毁，释放内存）
    void clearInvalidBullets();
    //受到伤害
    virtual void take_damage(int damage);
};
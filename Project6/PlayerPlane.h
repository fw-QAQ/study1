#pragma once
#include "Plane.h"
#include "Bullet.h"

class PlayerPlane : public Plane
{
public:
    // 构造函数：初始化玩家战机
    PlayerPlane() : Plane(/*传入参数*/)
    {
    }

    // 更新逻辑（处理WASD移动）
    void UPDATE() ;

    // 绘制玩家战机
    void DRAW() ;

    // 发射子弹（空格触发，子弹从飞机中上部生成）
    void shoot() ;
    //受到伤害
    void take_damage(int damage);
};
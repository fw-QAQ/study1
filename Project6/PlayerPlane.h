#pragma once
#include "Plane.h"
#include "Bullet.h"

class PlayerPlane : public Plane
{
public:

    enum class PlaneType
    {
        Invalid = 0,
        PLAYER1,
        PLAYER2,
        PLAYER3
    };

    PlaneType p_Type; // 飞机类型

    // 构造函数：初始化玩家战机
    //s: 移动速度   
    PlayerPlane(int x = 221, int y = 826, int w = 50, int h = 35, int xspeed = 5, int yspeed = 5, int hp = 100) :
        Plane(x, y, w, h, xspeed, yspeed, hp) {

        loadimage(&player1, _T("./Asset/plane/player_plane_1.png"),w,h,1);
    }
    ~PlayerPlane() = default;
    // 飞机类型初始化

    
    void UPDATE(int playerX = 0, int playerY = 0)override;
    void DRAW()override;
    void shoot()override;
    IMAGE player1;
    // 受击逻辑
    void take_damage(int damage)override;
    //玩家飞机最初选择
    void PlaneTypeInit(PlaneType type);
    //吸血逻辑
    void vampireHeal(int damageDealt);
};
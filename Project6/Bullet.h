#pragma once
#include <graphics.h>
#include <iostream>
#include <string>
#include "view.h"
using namespace std;
class Plane;
// 子弹类型枚举（四种核心类型）
enum class BulletType {
    PLAYER_NORMAL,  // 玩家1普通子弹
    PLAYER_HEAL,  // 玩家2吸血子弹
    PLAYER_SCATTER,  // 玩家3散射子弹
    ENEMY_NORMAL,   // 敌机1普通子弹
    ENEMY_ATTACK,   // 敌机2高伤子弹
    ENEMY_SCATTER   // 敌机3散射子弹
};
class Bullet
{
public:
    int b_x, b_y;//子弹的坐标
    int b_damage = 5;//子弹的伤害
    int b_w, b_h;//子弹的宽度和高度
    int b_speed = 20;//子弹的移动速度(子弹移动速度（玩家子弹为负，敌机为正）)
    bool isDelete;//用于判断是否可以销毁
    IMAGE bullet_img;//子弹图片
    BulletType b_type;//当前子弹类型
    int b_scatter_x_speed = 0;// 散射子弹的X轴偏移速度（默认0）
    Bullet(int damage = 5, int w = 10, int h = 10, int speed = 20, int x = 0, int y = 0, BulletType type= BulletType::PLAYER_NORMAL)
        : b_damage(damage), b_w(w), b_h(h), b_speed(speed), b_x(x), b_y(y), isDelete(false), b_type(type)
    {
        // 根据子弹类型加载对应图片+适配默认属性
        switch (type) 
        {
        case BulletType::PLAYER_NORMAL:
            loadimage(&this->bullet_img, _T("./Asset/bullet/player_bullet/player_bullet_1.png"), w, h);
            break;
        case BulletType::ENEMY_NORMAL:
            loadimage(&this->bullet_img, _T("./Asset/bullet/enemy_bullet/enemy_bullet_1.png"), w, h);
            break;
        case BulletType::PLAYER_HEAL:
            loadimage(&this->bullet_img, _T("./Asset/bullet/player_bullet/player_bullet_8.png"), w, h);      
            break;
        case BulletType::PLAYER_SCATTER:
            loadimage(&this->bullet_img, _T("./Asset/bullet/player_bullet/player_bullet_4.png"), w, h);       
            break;
        case BulletType::ENEMY_ATTACK:
            loadimage(&this->bullet_img, _T("./Asset/bullet/enemy_bullet/enemy_bullet_2.png"), w, h);
            break;
        case BulletType::ENEMY_SCATTER:
            loadimage(&this->bullet_img, _T("./Asset/bullet/enemy_bullet/enemy_bullet_4.png"), w, h);
            break;
        }

        
        
        //loadimage(&this->bullet_img, _T("./Asset/bullet/player_bullet/player_bullet_5.png"), w, h);
    }
    //设置散射子弹的X轴偏移方向（左/右）
    void setScatterXSpeed(int x_speed = 0) {
        b_scatter_x_speed = x_speed;
    }
    ~Bullet() = default;

    // 子弹移动（纯Y方向）
    void move();

    // 检测子弹是否飞出屏幕
    bool isOutScreen(int screenW = 640, int screenH = 960);

    // 矩形碰撞检测
    bool isCollide(Plane* plane);

    //子弹绘制
    void draw();

};

#include "EnemyPlane.h"
#include <ctime> 
#include "view.h"
#include "Bullet.h"
#include"GameViewInfo.h"
#include "ParticleSystem.h"
extern ParticleSystem particleSystem;

void EnemyPlane::UPDATE(int playerX, int playerY)
{
    if (!isAlive)
    {
        p_x = -500, p_y = -500;
        clearInvalidBullets(); // 清理子弹
        return;
    }
    EnemyPlane::shoot();
    EnemyPlane::move(playerX, playerY);
    for (auto& bullet : bullets)
    {
        bullet->move();
        bullet->isOutScreen(); // 标记飞出的子弹
    }
    clearInvalidBullets(); // 统一清理无效子弹
}


void EnemyPlane::DRAW()
{
    //绘制敌机
    if (!isAlive) return;
    putimage_new(p_x, p_y, &enemy_plane);
    for (Bullet* bullet : bullets) {
        bullet->draw();
    }
    // 绘制子弹
    for (auto& bullet : bullets)
    {
        bullet->draw();
    }
}


void EnemyPlane::shoot()
{
    static int shoot_counter = 0; // 局部静态计数器
    shoot_counter++;

    // 每30帧发射一次
    if (shoot_counter % 30 == 0)
    {
        int b_w = 10;
        int b_h = 20;
        int b_x = p_x + (p_w - b_w) / 2;
        int b_y = p_y + p_h + b_h + 2;
        switch (enemy_type) {
        case Enemy_Type::Enemy1: {
            int b_damage = 4;
            int b_speed = 10;
            bullets.push_back(new Bullet(b_damage, b_w, b_h, b_speed, b_x, b_y, BulletType::ENEMY_NORMAL));
        }break;
        case Enemy_Type::Enemy2: {
            int b_damage = 7;
            int b_speed = 10;
            bullets.push_back(new Bullet(b_damage, b_w, b_h, b_speed, b_x, b_y, BulletType::ENEMY_ATTACK));
        }break;
        case Enemy_Type::Enemy3: {
            int b_damage = 5;
            int b_speed = 10;
            int vx = 3;
            Bullet* left = new Bullet(b_damage, b_w, b_h, b_speed, b_x, b_y, BulletType::ENEMY_SCATTER);
            left->setScatterXSpeed(-vx);
            bullets.push_back(left);
            Bullet* mid = new Bullet(b_damage, b_w, b_h, b_speed, b_x, b_y, BulletType::ENEMY_SCATTER);
            mid->setScatterXSpeed(0);
            bullets.push_back(mid);
            Bullet* right = new Bullet(b_damage, b_w, b_h, b_speed, b_x, b_y, BulletType::ENEMY_SCATTER);
            right->setScatterXSpeed(vx);
            bullets.push_back(right);

        }break;
        }

        shoot_counter = 0; // 重置计数器
    }

}
void EnemyPlane::move(int x, int y) {
    switch (enemy_type) {
    case Enemy_Type::Enemy1: {
        p_y += p_yspeed;
        if (p_yspeed < 0 && p_y < -(p_h + 15) || p_yspeed>0 && p_y>500) {
            p_yspeed = -p_yspeed;
        }
        p_x += p_xspeed;
        if (p_xspeed > 0 && p_x > x + 260 || p_xspeed < 0 && p_x < x - 210) {
            p_xspeed = -p_xspeed;
        }
    }break;
    case Enemy_Type::Enemy2: {
        p_y += p_yspeed;
        if (p_yspeed < 0 && p_y < -(p_h + 15) || p_yspeed>0 && p_y>y - 100) {
            p_yspeed = -p_yspeed;
        }
        p_x += p_xspeed;
        if (p_xspeed > 0 && p_x > x + 100 || p_xspeed < 0 && p_x < x - 50) {
            p_xspeed = -p_xspeed;
        }
    }break;
    case Enemy_Type::Enemy3: {
        p_y += p_yspeed;
        if (p_yspeed < 0 && p_y < 0 || p_yspeed>0 && p_y>100) {
            p_yspeed = -p_yspeed;
        }
        p_x += p_xspeed;
        if (p_xspeed > 0 && p_x > x + 260 || p_xspeed < 0 && p_x < x - 210) {
            p_xspeed = -p_xspeed;
        }
    }break;
    }
}

void EnemyPlane::initPosition()
{
    if (enemy_type == Enemy_Type::Enemy1 || enemy_type == Enemy_Type::Enemy2) {
        int cases = rand() % 3;
        if (cases == 0) {
            p_x = -(p_w + 15);
            p_y = rand() % 500;
        }
        else if (cases == 1) {
            p_x = 640 + p_w + 15;
            p_y = rand() % 500;
        }
        else if (cases == 2) {
            p_x = rand() % 640;
            p_y = -(p_h + 15);
        }
    }
    else if (enemy_type == Enemy_Type::Enemy3) {
        p_x = rand() % 640;
        p_y = -(p_h + 15);
    }
}

void EnemyPlane::take_damage(int damage)
{
    if (!isAlive) return;
    p_hp -= damage;
    //敌机死亡时，发射粒子
    if (p_hp <= 0)
    {
        isAlive = false;
        for (int i = 0; i < 50; i++)
        {
            particleSystem.Emit(ParticleFactory::Fireworks(getpositionX(), getpositionY()));

        }
        return;
    }
}
float EnemyPlane::getpositionX() const
{
    return static_cast<float>(Plane::p_x);
}

float EnemyPlane::getpositionY() const
{
    return static_cast<float>(Plane::p_y);
}
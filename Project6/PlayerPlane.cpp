#include "PlayerPlane.h"
#include <windows.h>
#include <easyx.h>
#include "view.h"
#include"GameViewInfo.h"


// 飞机类型初始化

void PlayerPlane::PlaneTypeInit(PlaneType type)
{
    p_Type = type;
    switch (type)
    {
    case PlaneType::PLAYER1:
    {
        p_xspeed = 6;
        p_yspeed = 6;
        p_hp = 100;
        p_max_hp = 100;
        p_vampireRate = 0.0f;
        p_vampireMaxHeal = 0;
        loadimage(&player1, _T("./Asset/plane/player_plane/player_plane_4.png"), 50, 35, 1);
        break;
    }
    case PlaneType::PLAYER2:
    {
        p_xspeed = 8;
        p_yspeed = 8;
        p_hp = 80;
        p_max_hp = 80;
        p_vampireRate = 0.2f;//回血率20%
        p_vampireMaxHeal = 5; //单次最大回血5 ,避免一下回复过多
        loadimage(&player1, _T("./Asset/plane/player_plane/player_plane_2.png"), 50, 35, 1);
        break;
    }
    case PlaneType::PLAYER3:
    {
        p_xspeed = 4;
        p_yspeed = 4;
        p_hp = 140;
        p_max_hp = 140;
        p_vampireRate = 0.0f;
        p_vampireMaxHeal = 0;
        loadimage(&player1, _T("./Asset/plane/player_plane/player_plane_6.png"), 60, 50, 1);
        break;
    }


    default:
        // 默认走基础机型配置，避免未定义行为
        p_xspeed = 10;
        p_yspeed = 10;
        p_hp = 100;
        p_max_hp = 100;
        p_vampireRate = 0.0f;
        p_vampireMaxHeal = 0;
        loadimage(&player1, _T("./Asset/plane/player_plane_1.png"), 50, 35, 1);
        break;
    }
}

// 玩家核心更新逻辑
void PlayerPlane::UPDATE(int playerX, int playerY)
{
    // 1. WASD移动 + 边界限制
    if (GetAsyncKeyState('W') & 0x8000)
    {
        p_y -= p_yspeed;
        if (p_y < 0) p_y = 0;
    }
    if (GetAsyncKeyState('S') & 0x8000)
    {
        p_y += p_yspeed;
        if (p_y > 960 - p_h) p_y = 960 - p_h;
    }
    if (GetAsyncKeyState('A') & 0x8000)
    {
        p_x -= p_xspeed;
        if (p_x < 0) p_x = 0;
    }
    if (GetAsyncKeyState('D') & 0x8000)
    {
        p_x += p_xspeed;
        if (p_x > 640 - p_w) p_x = 640 - p_w;
    }
    // 2. 空格键发射子弹
    if (GetAsyncKeyState(VK_SPACE) & 0x8000)
    {
        shoot();
    }

    // 3. 统一更新子弹（调用Bullet::move + isOutScreen）
    for (auto& bullet : bullets)
    {
        bullet->move();
        bullet->isOutScreen(); // 标记飞出的子弹
    }
    clearInvalidBullets(); // 统一清理无效子弹
}

// 绘制玩家飞机+子弹+血量
void PlayerPlane::DRAW()
{
    // 绘制玩家飞机
    putimage_new(p_x, p_y, &player1);
    // 绘制子弹（统一调用Bullet::draw）
    for (auto& bullet : bullets)
    {
        bullet->draw();
    }

}


// 玩家发射子弹
void PlayerPlane::shoot()
{

    static int P_shoot_counter = 0;
    P_shoot_counter++;
    if (P_shoot_counter % 8 == 0) {
        P_shoot_counter = (P_shoot_counter + 1) % 8;
        // 子弹参数（向上飞行，speed为负）
        int bullet_w = 10;
        int bullet_h = 10;
        int bullet_x = p_x + (p_w - bullet_w) / 2;
        int bullet_y = p_y - 10;
        int bullet_damage = 5;
        int bullet_speed = -20; // 负数值：向上移动
        switch (p_Type)
        {
        case PlaneType::PLAYER1:
        {
            int bullet_damage = 5;
            int bullet_speed = -20;
            bullets.push_back(new Bullet(bullet_damage, bullet_w, bullet_h, bullet_speed, bullet_x, bullet_y, BulletType::PLAYER_NORMAL));

            break;
        }
        case PlaneType::PLAYER2:
        {
            int bullet_damage = 5;
            int bullet_speed = -20;
            bullets.push_back(new Bullet(bullet_damage, bullet_w, bullet_h, bullet_speed, bullet_x, bullet_y, BulletType::PLAYER_HEAL));

            break;
        }
        case PlaneType::PLAYER3:
        {
            // 1. 定义散射弹特有的属性
           // --- 锐角参数设置 ---
            int scatter_damage = 4;   // 散弹单发伤害略低
            int vy = -20;             // 垂直速度（快）
            int vx = 4;               // 水平速度（慢）-> 4/20 的比例会形成很窄的锐角

            // 1. 左侧子弹 (向左微偏)
            Bullet* left = new Bullet(scatter_damage, 10, 15, vy, bullet_x, bullet_y, BulletType::PLAYER_SCATTER);
            left->setScatterXSpeed(-vx); // X轴速度 -4
            bullets.push_back(left);

            // 2. 中间子弹 (直线)
            Bullet* mid = new Bullet(scatter_damage, 10, 15, vy, bullet_x, bullet_y, BulletType::PLAYER_SCATTER);
            mid->setScatterXSpeed(0);    // X轴速度 0
            bullets.push_back(mid);

            // 3. 右侧子弹 (向右微偏)
            Bullet* right = new Bullet(scatter_damage, 10, 15, vy, bullet_x, bullet_y, BulletType::PLAYER_SCATTER);
            right->setScatterXSpeed(vx); // X轴速度 +4
            bullets.push_back(right);

            // 重置计数器并直接返回
            // 防止继续执行下方的通用发射逻辑，避免一次发4颗
            P_shoot_counter = 0;
            return;
        }

        default:
        {

            int bullet_damage = 5;
            int bullet_speed = -20;

            break;
        }
        }

        // 计数器归零
        P_shoot_counter = 0;
    }
}

// 玩家受击逻辑
void PlayerPlane::take_damage(int damage)
{
    if (p_hp <= 0) return;
    p_hp -= damage;
    if (p_hp < 0) p_hp = 0;
}

//吸血飞机逻辑
void PlayerPlane::vampireHeal(int damageDealt)
{
    if (p_Type != PlaneType::PLAYER2 || p_vampireRate <= 0) {
        return;

    }
    int healAmount = static_cast<int>(damageDealt * p_vampireRate);
    healAmount = min(healAmount, p_vampireMaxHeal);

    p_hp += healAmount;
    if (p_hp > p_max_hp)
    {
        p_hp = p_max_hp;
    }
}
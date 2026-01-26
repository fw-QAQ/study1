#include "Bullet.h"
#include "Plane.h" // 必须包含Plane完整定义，因为isCollide用到Plane的成员
#include "view.h"
/*
* 负责人：刘宇飞
* 功能：子弹的移动,玩家子弹speed为负（上移），敌机为正（下移）仅y方向上移动
* 参数：void
* 返回值:void
*/
void Bullet::move()
{
    //在此实现
    b_y += b_speed;
    // 散射子弹额外X轴移动
    if (b_type == BulletType::PLAYER_SCATTER) {
        b_x += b_scatter_x_speed;
    }
}


/*
* 负责人：
* 功能：检测子弹是否飞出屏幕，修改子弹的状态
*       飞出屏幕->isDelete修改为true
* 参数:屏幕宽度和高度
* 返回值:bool
*/
bool Bullet::isOutScreen(int screenW, int screenH)
{
    //在此实现
    bool outX = b_x + b_w < 0 || b_x > screenW;
    bool outY = b_y + b_h < 0 || b_y > screenH;
    if (outX || outY)
    {
        isDelete = true;
        return true;
    }
    return false;

}
/*
* 负责人：
* 功能：检测子弹是否击中飞机 玩家战机子弹是否敌方战机 敌机子弹是否击中玩家战机
*       注意修改子弹的状态
* 参数:飞机对象
* 返回值:bool true->击中 false->未击中
*/
bool Bullet::isCollide(Plane* plane)
{
    //在此实现
    if (plane == nullptr)//空指针
    {
        return false;
    }
    // 无碰撞的4个条件：两个矩形在X/Y轴上完全分离
    bool noCollision =
        (b_x + b_w < plane->p_x) ||
        (b_x > plane->p_x + plane->p_w) ||
        (b_y + b_h < plane->p_y) ||
        (b_y > plane->p_y + plane->p_h);

    //判定碰撞并处理
    if (!noCollision)
    {
        // 穿透子弹击中后不销毁，其他子弹销毁
        if (b_type != BulletType::PLAYER_PIERCE) {
            isDelete = true;
        }
        plane->take_damage(b_damage);
        return true; // 返回击中状态
    }

    return false; // 未击中
}

void Bullet::draw()
{
    // 已标记销毁的子弹不绘制
    if (isDelete)
    {
        return;
    }
    // 绘制子弹图片
    putimage_new(b_x, b_y, &this->bullet_img);
}



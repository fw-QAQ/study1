#pragma once
#include <graphics.h>
#include <iostream>
#include <string>
using namespace std;
class Plane;
class Bullet
{
public:
		int b_x, b_y;//子弹的坐标
		int b_damage=5;//子弹的伤害
		int b_w, b_h;//子弹的宽度和高度
		int b_speed=20;//子弹的移动速度(子弹移动速度（玩家子弹为负，敌机为正）)
		bool isDelete;//用于判断是否可以销毁
		// 构造函数：初始化子弹核心属性
		Bullet(int damage, int w, int h, int speed, int x, int y)
			: b_damage(damage), b_w(w), b_h(h), b_speed(speed), b_x(x), b_y(y), isDelete(false)
		{
		}

		~Bullet() = default;

		// 子弹移动（纯Y方向）
		void move();

		// 检测子弹是否飞出屏幕
		void isOutScreen(int screenW, int screenH);
		
		// 矩形碰撞检测
		bool isCollide(Plane* plane);
};
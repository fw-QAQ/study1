#pragma once
#include "Plane.h"
#include "Bullet.h"
#include <ctime>
using namespace std;
class EnemyPlane : public Plane
{
public:
	//初始化敌机属性
	EnemyPlane(int x = 0, int y = 0, int w = 50, int h = 40, int xspeed = 5, int yspeed = 5, int hp = 20) :
		Plane(x, y, w, h, xspeed, yspeed, hp) {
		isAlive = true;
		initPosition();
		loadimage(&enemy_plane1, _T("./Asset/plane/enemy_plane_1.png"),w,h,1);
	}

	~EnemyPlane() = default;




	IMAGE enemy_plane1;//飞机图像
	bool isAlive = true;//飞机存活状态
	int score = 400;//敌机对应的分数

	// 实现基类纯虚函数
	void UPDATE(int playerX = 0, int playerY = 0) override;
	void DRAW() override;
	void shoot() override;

	// 自定义函数
	void initPosition();  // 初始化位置
	void move(int playerX, int playerY); // 移动逻辑
	void take_damage(int damage) override; // 受击逻辑
	float getpositionX() const;
	float getpositionY() const;

};
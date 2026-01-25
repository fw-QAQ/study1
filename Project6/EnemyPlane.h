#pragma once
#include "Plane.h"
#include "Bullet.h"
#include <ctime>
using namespace std;
class EnemyPlane : public Plane
{
public:
	//初始化敌机属性
	EnemyPlane() : Plane(/*传入参数*/ ) {

	}

	~EnemyPlane() = default;

	bool isAlive;//飞机存活状态(飞出界面外或生命中小于等于0视为阵亡状态)
	//更新位置
	void UPDATE() {};
	//绘画其位置
	void DRAW() {};
	//初始化敌机的位置
	void initPosition() {};
	//敌机发射子弹逻辑
	void shoot() {};
	//敌机移动逻辑
	void move() {};				
	//清除敌机
	void clear(EnemyPlane&enemyPlane) {};

	//受到伤害
	void take_damage(int damage);


};
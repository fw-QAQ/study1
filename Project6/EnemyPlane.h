#pragma once
#include "Plane.h"
#include "Bullet.h"
#include <ctime>
using namespace std;
class EnemyPlane : public Plane
{
public:
	enum class Enemy_Type {
		Invalid = 0,
		Enemy1,
		Enemy2,
		Enemy3
	};
	//初始化敌机属性
	EnemyPlane(Enemy_Type _enemy_type) {
		enemy_type = _enemy_type;
		p_x = 0, p_y = 0;
		isAlive = true;
		switch (enemy_type) {
		case Enemy_Type::Enemy1: {
			p_w = 50, p_h = 40, p_xspeed = 5, p_yspeed = 5, p_hp = 25, score = 400;
			loadimage(&enemy_plane, _T("./Asset/plane/enemy_plane/enemy_plane_11.png"), p_w, p_h, 1);
		}break;
		case Enemy_Type::Enemy2: {
			p_w = 50, p_h = 40, p_xspeed = 6, p_yspeed = 10, p_hp = 15, score = 300;
			loadimage(&enemy_plane, _T("./Asset/plane/enemy_plane/enemy_plane_9.png"), p_w, p_h, 1);
		}break;
		case Enemy_Type::Enemy3: {
			p_w = 280, p_h = 170, p_xspeed = 1, p_yspeed = 1, p_hp = 500, score = 5000;
			loadimage(&enemy_plane, _T("./Asset/plane/enemy_plane/enemy_plane_19.png"), p_w, p_h, 1);
		}break;
		}
		initPosition();
	}

	~EnemyPlane() = default;

	Enemy_Type enemy_type;
	IMAGE enemy_plane;//飞机图像
	bool isAlive = true;//飞机存活状态
	int score;//敌机对应的分数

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
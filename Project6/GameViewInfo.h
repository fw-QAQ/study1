#pragma once
#include "view.h"
#include "ViewManager.h"
#include <vector>
#include "EnemyPlane.h"
#include "PlayerPlane.h"
#include <iostream>
#include <mmsystem.h>
#include <string>
#include <graphics.h>
using namespace std;
class PlayerPlane;//前向说明
class EnemyPlane;
extern PlayerPlane* player;
extern ViewManager* viewManager;

class GameViewInfo :public view
{
public:

	IMAGE gameview, HP1, HP2, introduce1, introduce2, introduce3;
	static vector<EnemyPlane*>enemyPlane_list;//敌机数组
	static int counter;//计时器负责刷新
	static int score;//游戏得分
	static int level;//游戏难度

	static bool  move_is_up;//上移
	static bool move_is_down;//下移
	static bool move_is_left;//左移
	static bool move_is_right;//右移
	static bool is_shoot;//射击
	//1.加载游戏界面的素材  
	//2.初始化游戏界面数据 分数
	GameViewInfo() {
		loadimage(&gameview, _T("./Asset/backgroud/gameview.png"), 640, 960);
		loadimage(&HP1, _T("./Asset/HP/hp1.png"), 20, 320);
		/*	loadimage(&introduce1, "../Asset/backgroud/introduce1.png", 300, 375);*/
			/*loadimage(&introduce2, "../Asset/backgroud/introduce2.png", 300, 375);
			loadimage(&introduce3, "../Asset/backgroud/introduce3.png", 300, 375);*/
		loadimage(&HP2, _T("./Asset/HP/hp2.png"), 20, 320);
	};
	//释放掉敌人 玩家
	~GameViewInfo() {
		// 清理敌机
		for (auto enemy : enemyPlane_list) {
			delete enemy;
		}
		enemyPlane_list.clear();
		//释放玩家类
		if (player) {
			delete player;
			player = nullptr;
		}
	};


	// 重写视图函数
	void enter() override;
	void update() override;
	void draw() override;
	void handleInput(ExMessage& msg) override;
	void quit() override;

	// 自定义逻辑
	void CheckCollisions();  // 碰撞检测
	void EnemyDie();         // 敌机死亡处理
	void EnemyUpdate(vector<EnemyPlane*>& enemy_list);
};
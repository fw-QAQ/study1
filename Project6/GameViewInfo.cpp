#include "GameViewInfo.h"
#include "EnemyPlane.h"
#include "PlayerPlane.h"
#include "ViewManager.h"
#include "RankView.h"
#include "setView.h"
#pragma comment(lib, "msimg32.lib")
extern view* setView;
extern PlayerPlane::PlaneType Player_Plane_Type;
//--------------------定义静态成员变量--------------------
vector<EnemyPlane*>GameViewInfo::enemyPlane_list;
int GameViewInfo::level = 0;
int GameViewInfo::score = 0;
int GameViewInfo::counter = -1;
bool GameViewInfo::move_is_up = false;
bool GameViewInfo::move_is_down = false;
bool GameViewInfo::move_is_left = false;
bool GameViewInfo::move_is_right = false;
bool GameViewInfo::is_shoot = false;
//--------------------定义静态成员变量--------------------
// 敌机更新（提取为内部函数）
void GameViewInfo::EnemyUpdate(vector<EnemyPlane*>& enemy_list)
{
	if (GameViewInfo::counter % 70 == 0)
	{
		enemy_list.push_back(new EnemyPlane(EnemyPlane::Enemy_Type::Enemy1));
	}
	if ((GameViewInfo::counter) % (400 - 70 * GameViewInfo::level) == 0)
	{
		enemy_list.push_back(new EnemyPlane(EnemyPlane::Enemy_Type::Enemy2));
	}
	if ((GameViewInfo::counter) % (2500 - 490 * GameViewInfo::level) == 0)
	{
		enemy_list.push_back(new EnemyPlane(EnemyPlane::Enemy_Type::Enemy3));
	}

	// 更新敌机（传入玩家坐标用于追踪）
	for (EnemyPlane* enemy : enemy_list)
	{
		enemy->UPDATE(player->p_x, player->p_y);
	}
}


void GameViewInfo::enter()
{
	//初始化玩家属性
	counter = -1;
	score = 0;
	level = 0;
	move_is_up = move_is_down = move_is_left = move_is_right = is_shoot = false;
	// 初始化玩家（确保全局player有效）
	if (!player)
	{
		player = new PlayerPlane();
		player->PlaneTypeInit(Player_Plane_Type);
	}
	else {
		// 情况B：游戏重开，对象已存在。
		// 我们不需要 delete 重造（那样慢且可能有风险），直接把旧飞机“修好”即可。

		// 血量回满
		// 注意：这里假设你之前已经正确设置了 p_max_hp。
		// 如果你的构造函数默认血量是20，这里就会回满到20。
		player->p_hp = player->p_max_hp;

		//  归位到出生点
		// 这里填你构造函数里写的默认坐标 (x=221, y=826)
		player->p_x = 221;
		player->p_y = 826;

		//  清空上一局残留的子弹
		// 如果不清空，重开瞬间屏幕上可能会有上一局遗留的子弹飞过
		for (auto& bullet : player->bullets)
		{
			if (bullet) delete bullet;
		}
		player->bullets.clear();
	}
}
// 碰撞检测
void GameViewInfo::CheckCollisions()
{
	// 玩家子弹击中敌机
	for (auto& bullet : player->bullets)
	{
		if (bullet->isDelete) continue;
		for (auto& enemy : enemyPlane_list)
		{
			if (enemy->isAlive)
			{
				if (bullet->isCollide(enemy)) player->vampireHeal(bullet->b_damage);
			}
		}
	}
	player->clearInvalidBullets();
	// 敌机子弹击中玩家
	for (auto& enemy : enemyPlane_list)
	{
		if (!enemy->isAlive) continue;
		for (auto& bullet : enemy->bullets)
		{
			if (bullet->isDelete) continue;
			if (bullet->isCollide(player))
			{
			}
		}
		enemy->clearInvalidBullets();
	}
}

// 敌机死亡处理
void GameViewInfo::EnemyDie()
{
	for (auto it = enemyPlane_list.begin(); it != enemyPlane_list.end();)
	{
		EnemyPlane* enemy = *it;
		if (!enemy->isAlive)
		{
			// 1. 先清理敌机的无效子弹
			enemy->clearInvalidBullets();

			// 2. 敌机死亡立即加分
			score += enemy->score;

			// 3. 释放敌机子弹内存
			for (auto& bullet : enemy->bullets)
			{
				delete bullet;
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/boom.mp3 type mpegvideo alias boom_sound", 0, 0, 0);
				mciSendString("play boom_sound", 0, 0, 0);
				mciSendString("close boom_sound", 0, 0, 0);
				bullet = nullptr;
			}
			enemy->bullets.clear();

			// 4. 释放敌机内存并从列表移除
			delete enemy;
			it = enemyPlane_list.erase(it);
		}
		else
		{
			++it;
		}
	}
}
// 游戏逻辑更新
void GameViewInfo::update()
{
	counter++;

	// 200帧后刷新敌机
	if (counter > 200)
	{
		EnemyUpdate(enemyPlane_list);
	}

	// 更新玩家+碰撞检测+敌机死亡
	player->UPDATE();
	//碰撞逻辑
	CheckCollisions();

	//敌机阵亡释放
	EnemyDie();

	// 游戏结束判断
	if (player->p_hp <= 0 && viewManager)
	{   //void RateView::updateBar(int player_type, int _score)
		RankView().updateBar(player->p_Type, score);  //参数：飞机类型（目前一种飞机），分数
		viewManager->switch_to(ViewManager::ViewType::End);//游戏结束展示结算画面
	}
}


void GameViewInfo::draw()
{
	putimage_new(0, 0, &gameview_1);
	//--------------------绘制爆炸效果--------------------
	// 
	// 
	//--------------------绘制爆炸效果--------------------
	//--------------------绘制玩家--------------------
	player->DRAW();

	//--------------------绘制敌人--------------------

	for (EnemyPlane* enemy : enemyPlane_list)
	{
		enemy->DRAW();
	}


	//--------------------绘制敌人--------------------

	//--------------------绘制得分--------------------
	setbkmode(TRANSPARENT);
	settextstyle(40, 0, _T("IPix"));
	setcolor(RGB(184, 184, 186));

	TCHAR F[256];
	sprintf(F, _T("%d"), GameViewInfo::score);
	outtextxy(33, 33, F);
	settextcolor(WHITE);
	outtextxy(30, 30, F);

	////--------------------绘制血条--------------------
	//putimage_new(10, 330, &HP1);
	//int IMG_Y = 1;
	//IMG_Y = (200 - (player->p_hp)) * 1.5;
	//loadimage(&HP2, _T("./Asset/HP/hp2.png"), 20, IMG_Y);
	//putimage_new(10, 330, &HP2);
	// --------------------绘制血条 (修正版) --------------------
	putimage_new(10, 330, &HP1); // 先画底图（满血图）

	if (player->p_max_hp > 0) // 防止除以0崩溃
	{
		// 1. 计算血量流失的比例 (0.0 到 1.0)
		// 例如：满血时 (100-100)/100 = 0 (不遮挡)
		//       半血时 (100-50)/100 = 0.5 (遮挡一半)
		double lost_ratio = (double)(player->p_max_hp - player->p_hp) / player->p_max_hp;

		// 2. 限制比例范围（防止血量溢出导致计算错误）
		if (lost_ratio < 0) lost_ratio = 0;
		if (lost_ratio > 1) lost_ratio = 1;

		// 3. 计算遮罩高度
		// 300 是你血条的大致总高度 (根据你之前的 *1.5 反推 200*1.5=300)
		// 如果你的图片实际高度是 320，这里改成 320 会更精确
		int bar_max_height = 300;
		int cover_height = (int)(lost_ratio * bar_max_height);

		// 4. 只有当有血量损失时才绘制遮罩
		if (cover_height > 0)
		{
			loadimage(&HP2, _T("./Asset/HP/hp2.png"), 20, cover_height);
			putimage_new(10, 330, &HP2);
		}
	}
}
void GameViewInfo::handleInput(ExMessage& msg)
{
	if (msg.message == WM_KEYDOWN)
	{
		switch (msg.vkcode)
		{
		case 'W':
			move_is_up = true;
			break;
		case 'S':
			move_is_down = true;
			break;
		case 'A':
			move_is_left = true;
			break;
		case 'D':
			move_is_right = true;
			break;
		case 'P':
			//move_is_up = move_is_down = move_is_left = move_is_right = false;//按理来说，加入这个为了防止，暂停时候按键会进行位置计算
			//但是实际上似乎，位置计算是仅在游戏界面的事件处理函数中被调用，所以加不加都一样
			viewManager->switch_to(ViewManager::ViewType::Pause);//游戏结束展示结算画面
		case VK_SPACE:
			is_shoot = true;
			break;
			
		}
	}
	else if (msg.message == WM_KEYUP)
	{
		switch (msg.vkcode)
		{
		case 'W':
			move_is_up = false;
			break;
		case 'S':
			move_is_down = false;
			break;
		case 'A':
			move_is_left = false;
			break;
		case 'D':
			move_is_right = false;
			break;
		case ' ':
			is_shoot = false;
			break;
			
		default:
			break;
		}
	}
	//更新玩家坐标
	if (move_is_up && player->p_y > 0) player->p_y -= player->p_yspeed;
	if (move_is_down && player->p_y < 960 - player->p_h) player->p_y += player->p_yspeed;
	if (move_is_left && player->p_x > 0) player->p_x -= player->p_xspeed;
	if (move_is_right && player->p_x < 640 - player->p_w) player->p_x += player->p_xspeed;

}
// 退出游戏，清理资源
void GameViewInfo::quit()
{
	// 清理敌机
	for (auto it = enemyPlane_list.begin(); it != enemyPlane_list.end();)
	{
		delete* it;
		it = enemyPlane_list.erase(it);
	}

	// 清理玩家子弹
	if (player)
	{
		player->bullets.clear();
	}
	player = NULL;
}

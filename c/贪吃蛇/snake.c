#define _CRT_SECURE_NO_WARNINGS
#include"snake.h"

void SetPos(short x, short y)
{
	HANDLE houtput = NULL;
	houtput = GetStdHandle(STD_OUTPUT_HANDLE);
	COORD pos = { x,y };
	SetConsoleCursorPosition(houtput, pos);
	return;
}
void WelcomeToGame()
{
	SetPos(60, 15);
	wprintf(L"欢 迎 来 到 贪 吃 蛇 小 游 戏");
	SetPos(65, 27);
	system("pause");
	system("cls");
	SetPos(60, 15);
	wprintf(L"用↑ . ↓ . ← . → 来控制蛇的移动，按f3加速，f4减速 \n");
	SetPos(60, 16);
	wprintf(L"加 速 能 得 到 更 高 的 分 数");
	SetPos(65, 27);
	system("pause");
	system("cls");
}
void CreateMap()
{
	for (int i = 0; i < 29; i++)
	{
		wprintf(L"%lc", L'墙');
	}
	SetPos(0, 26);
	for (int i = 0; i < 29; i++)
	{
		wprintf(L"%lc", L'墙');
	}
	for (int i = 1; i < 25; i++)
	{
		SetPos(0, i);
		wprintf(L"%lc", L'墙');
	}
	for (int i = 1; i < 25; i++)
	{
		SetPos(56, i);
		wprintf(L"%lc", L'墙');
	}
}
void InitSnake(pSnake ps)
{
	pSnakeNode cur = NULL;
	for (int i = 0; i < 5; i++)
	{
		 cur = (pSnakeNode)malloc(sizeof(SnakeNode));
		 if (cur == NULL)
		 {
			 perror("InitSnake:false");
			 return;
		 }
		 cur->next = NULL;
		 cur->x = POS_X + 2 * i;
		 cur->y = POS_Y ;
		 if (ps->_pSnake == NULL)
		 {
			 ps->_pSnake = cur;
		 }
		 else
		 {
			 cur->next = ps->_pSnake;
			 ps->_pSnake = cur;
		 }
	}
	cur = ps->_pSnake;
	while (cur)
	{
		SetPos(cur->x, cur->y);
		wprintf(L"%lc", L'蛇');
		cur = cur->next;
	}
	ps->_dir = RIGHT;
	ps->_score = 0;
	ps->_food_weight = 10;
	ps->_sleep_time = 200;
	ps->_status = OK;
	
}
void CreatFood(pSnake ps)
{
	int x, y;
again:
	do
	{
		x = rand() % 53 + 2;
		y = rand() % 25 + 1;
	} while (x % 2 == 1);
	pSnakeNode cur = ps->_pSnake;
	while (cur)
	{
		if (x == cur->x && y == cur->y)
		{
			goto again;
		}
		cur = cur->next;
	}
	pSnakeNode pfood = (pSnakeNode)malloc(sizeof(SnakeNode));
	if (pfood == NULL)
	{
		perror("CreatFood:false");
		return;
	}
	pfood->x = x;
	pfood->y = y;
	pfood->next = NULL;
	SetPos(x, y);
	wprintf(L"%lc", FOOD);
	ps->_pFood = pfood;
}
void GameStart(pSnake ps)
{
	//0.设置窗口大小，光标隐藏 
	system("mode con cols=150 lines=40");
	system("title 贪吃蛇");
	HANDLE houtput = GetStdHandle(STD_OUTPUT_HANDLE);
	CONSOLE_CURSOR_INFO CursorInfo;
	GetConsoleCursorInfo(houtput, &CursorInfo);
	CursorInfo.bVisible = false;
	SetConsoleCursorInfo(houtput, &CursorInfo);
	//1.打印界面
	WelcomeToGame();
	//2.地图绘制
	CreateMap();
	//3.创建蛇
	InitSnake(ps);
	//4.创建食物
	CreatFood(ps);
}
void PrintHelpInfo()
{
	SetPos(64, 12);
	wprintf(L"%ls", L"不能触墙，不能咬到自己");
	SetPos(64, 13);
	wprintf(L"用↑.↓.←.→来控制蛇的移动");
	SetPos(64, 14);
	wprintf(L"%ls", L"按f3加速，f4减速");
	SetPos(64, 15);
	wprintf(L"%ls", L"按ESC退出游戏，按空格暂停游戏");
}

#define KEY_PRESS(vk) ((GetAsyncKeyState(vk)&1)?1:0)
void pause()
{
	while (1)
	{
		Sleep(200);
		if (KEY_PRESS(VK_SPACE))
		{
			return;
		}
	}
}
int NextIsFood(pSnakeNode pn, pSnake ps)
{
	return (pn->x == ps->_pFood->x && pn->y == ps->_pFood->y);
}
void EatFood(pSnakeNode pn, pSnake ps)
{
	ps->_pFood->next = ps->_pSnake;
	ps->_pSnake = ps->_pFood;

	free(pn);
	pn = NULL;
	pSnakeNode cur = ps->_pSnake;
	while (cur)
	{
		SetPos(cur->x, cur->y);
		wprintf(L"%lc", L'蛇');
		cur = cur->next;
	}
	ps->_score += ps->_food_weight;
    
    CreatFood(ps);
}
void NoFood(pSnakeNode pn, pSnake ps)
{
	pn->next = ps->_pSnake;
	ps->_pSnake = pn;
	pSnakeNode cur = ps->_pSnake;
	while (cur->next && cur->next->next)
	{
		SetPos(cur->x, cur->y);
		wprintf(L"%lc", L'蛇');
		cur = cur->next;
	}
	SetPos(cur->next->x, cur->next->y);
	printf("  ");
	free(cur->next);
	cur->next = NULL;
}
void KillBySelf(pSnake ps)
{
	pSnakeNode cur = ps->_pSnake->next;
	while (cur)
	{
		if (cur->x == ps->_pSnake->x && cur->y == ps->_pSnake->y)
		{
			ps->_status = KILL_BY_SELF;
			break;
		}
		cur = cur->next;
	}
}
void KillByWall(pSnake ps)
{
	if (ps->_pSnake->x == 0 || ps->_pSnake->x == 56 ||
		ps->_pSnake->y == 0 || ps->_pSnake->y == 26)
	{
		ps->_status = KILL_BY_WALL;
	}
	return;
}
void SnakeMove(pSnake ps)
{
	//创建节点表示蛇的下一个节点
	pSnakeNode pNextNode = (pSnakeNode)malloc(sizeof(SnakeNode));
	if (pNextNode == NULL)
	{
		perror("SnakeMove:false");
		return;
	}
	int x = ps->_pSnake->x;
	int y = ps->_pSnake->y;
	switch (ps->_dir)
	{
	case UP:
		y--;
		pNextNode->y = y;
		pNextNode->x = x;
		break;
	case DOWN:
		y++;
		pNextNode->y = y;
		pNextNode->x = x;
		break;
	case LEFT:
		x -= 2;
		pNextNode->y = y;
		pNextNode->x = x;
		break;
	case RIGHT:
		x += 2;
		pNextNode->y = y;
		pNextNode->x = x;
		break;
	}
	if (NextIsFood(pNextNode,ps))
	{
		EatFood(pNextNode, ps);
	}
	else
	{
		NoFood(pNextNode, ps);
	}
	KillBySelf(ps);
	KillByWall(ps);
}
void GameRun(pSnake ps)
{
	//打印帮助信息
	PrintHelpInfo();
	do
	{
		SetPos(64, 10);
		wprintf(L"总分数：%d\n", ps->_score);
		SetPos(64, 11);
		wprintf(L"当前食物的分数：%2d\n", ps->_food_weight);
		if (KEY_PRESS(VK_UP) && ps->_dir != DOWN)
		{
			ps->_dir = UP;
		}
		else if (KEY_PRESS(VK_DOWN) && ps->_dir != UP)
		{
			ps->_dir = DOWN;
		}
		else if (KEY_PRESS(VK_LEFT) && ps->_dir != RIGHT)
		{
			ps->_dir = LEFT;
		}
		else if (KEY_PRESS(VK_RIGHT) && ps->_dir != LEFT)
		{
			ps->_dir = RIGHT;
		}
		else if (KEY_PRESS(VK_SPACE))
		{
			pause();
		}
			//正常退出游戏
		else if (KEY_PRESS(VK_ESCAPE))
		{
			ps->_status = END_NORMAL;
			break;
		}
		else if (KEY_PRESS(VK_F3))
		{
			if (ps->_sleep_time > 80)
			{
				ps->_sleep_time -= 30;
				ps->_food_weight += 2;
			}
		}
		else if (KEY_PRESS(VK_F4))
		{
			if (ps->_sleep_time < 320)
			{
				ps->_sleep_time += 30;
				ps->_food_weight -= 2;
			}
		}
		SnakeMove(ps);
		Sleep(ps->_sleep_time);

	} while (ps->_status == OK);
}

void GameEnd(pSnake ps)
{
	SetPos(24, 12);
	switch (ps->_status)
	{
	case END_NORMAL:
		wprintf(L"您主动结束游戏\n");
		break;
	case KILL_BY_WALL:
		wprintf(L"您撞到墙上，游戏结束\n");
		break;
	case KILL_BY_SELF:
		wprintf(L"您撞到自己，游戏结束\n");
		break;
	}

	pSnakeNode cur = ps->_pSnake;
	while (cur)
	{
		pSnakeNode del = cur;
		cur = cur->next;
		free(del);
	}
	if (ps->_pFood)
	{
		free(ps->_pFood);
		ps->_pFood = NULL;
	}
}
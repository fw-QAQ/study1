#pragma once
#include<Windows.h>
#include<stdbool.h>
#include<stdlib.h>
#include <stdio.h>
#include<time.h>
#define POS_X 24
#define POS_Y 5
#define FOOD L'●'
enum DIRECTION
{
	UP = 1,
	DOWN,
	LEFT,
	RIGHT
};
enum GAME_STATUS
{
	OK,
	KILL_BY_WALL,
	KILL_BY_SELF,
	END_NORMAL
};
typedef struct SnakeNode
{
	int x;
	int y;
	struct SnakeNode* next;
}SnakeNode,*pSnakeNode;


typedef struct Snake
{
	pSnakeNode _pSnake;//指向蛇头的指针
	pSnakeNode _pFood;//指向食物节点的指针
	enum DIRECTION _dir;//蛇的方向
	enum GAME_STATUS _status;//游戏的状态
	int _food_weight;//一个食物的分数
	int _score;//总成绩
	int _sleep_time; //蛇的速度
}Snake,*pSnake;

void GameStart(pSnake ps);

void WelcomeToGame();

void CreateMap();

void InitSnake(pSnake ps);

void CreatFood(pSnake ps);

void GameRun(pSnake ps);

void SnakeMove(pSnake ps);

int NextIsFood(pSnakeNode pfood, pSnake ps);

void EatFood(pSnakeNode pn, pSnake ps);

void NoFood(pSnakeNode pn, pSnake ps);

void KillBySelf(pSnake ps);

void KillByWall(pSnake ps);

void GameEnd(pSnake ps);

void SetPos(short x, short y);

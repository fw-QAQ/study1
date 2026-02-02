#pragma once
#define ROW 9
#define COL 9
#define ROWS  ROW + 2
#define COLS  COL + 2
#define mine_count 10
#include <cstdio>
#include<iostream>
#include <time.h>
void choose_Difficulty();
void intial_board(char board[ROWS][COLS], char show[ROWS][COLS]);
void DisplayBoard(char board[ROWS][COLS]);
void setmine(char board[ROWS][COLS]);
void findmine(char board[ROWS][COLS], char show[ROWS][COLS]);
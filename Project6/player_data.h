#pragma once
#include<iostream>
#include"PlayerPlane.h"
using namespace std;;
class player_data {
public:
	player_data(PlayerPlane::PlaneType _p_type , int _score ) {
		p_type = static_cast<int>(_p_type);
		score = _score;
		sprintf(outscore, _T("%d"), score);
		switch (p_type) {
		case 0:sprintf(name, _T("无")); break;
		case 1:sprintf(name, _T("初号机.零")); break;
		case 2:sprintf(name, _T("伯爵号.红")); break;
		case 3:sprintf(name, _T("装甲号.改")); break;
		}
	}
	player_data(int _p_type, int _score) {
		p_type = _p_type;
		score = _score;
		sprintf(outscore, _T("%d"), score);
		switch (p_type) {
		case 0:sprintf(name, _T("无")); break;
		case 1:sprintf(name, _T("初号机.零")); break;
		case 2:sprintf(name, _T("伯爵号.红")); break;
		case 3:sprintf(name, _T("装甲号.改")); break;
		}
	}
	~player_data() = default;
	int p_type;   //飞机类型
	char outscore[100];  //分数
	int score;
	char name[100] = "";  //飞机名称
};

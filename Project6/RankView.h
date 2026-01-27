#pragma once
#include<fstream>
#include<vector>
#include <filesystem>
#include "view.h"
#include "ViewManager.h"
#include"player_data.h"

class RankView :public view{
public:
	RankView() = default;
	~RankView() = default;
	IMAGE rankview, return_button;
	void enter();
	void update();
	void draw();
	void handleInput(ExMessage& msg);
	void quit();
	void updateBar(PlayerPlane::PlaneType player_type , int score );  //默认第一种飞机，后面有不同飞机可以把形参里面的默认值去掉
	void readPlayerDate();
	bool isFileEmpty(const string& filePath);
};

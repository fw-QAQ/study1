#pragma once
#include "view.h"
#include "ViewManager.h"
extern ViewManager * viewManager;
class SetView :public view
{
public:
	enum class BGM
	{
		bgm1,
		bgm2,
	};
	SetView() = default;
	~SetView() = default;
	
	BGM type;
	
	bool soundEffect_is_open = true;//游戏音效
	bool bgm_is_open = true;
	IMAGE bg,back_button,bgm1,bgm2,pause_music,soundeffect_1,soundeffect_2;
	void enter();
	void draw();
	void update();
	void handleInput(ExMessage& msg); 
	void quit();
	
	//背景音乐选择
};
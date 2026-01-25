#pragma once
#include "view.h"
#include "ViewManager.h"
#include "GameViewInfo.h"

extern ViewManager view_manager;
class EndView :public view
{
public:
	EndView() = default;
	~EndView() = default;
	/*IMAGE endview, restart, backmenu;*/
	void enter();
	void update();
	void draw();
	void handleInput(ExMessage& msg);
	void quit();
};

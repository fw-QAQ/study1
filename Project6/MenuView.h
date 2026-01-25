#pragma once
#include "view.h"
#include "ViewManager.h"
extern ViewManager view_manager;

class MenuView :public view
{
public:
	MenuView() = default;
	~MenuView() = default;

	void enter();
	void update();
	void draw();
	void handleInput(ExMessage& msg);
	void quit();
};

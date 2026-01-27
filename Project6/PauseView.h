#pragma once
#include "view.h"
#include "ViewManager.h"

extern ViewManager* viewManager;
class PauseView :public view
{
public:
	PauseView() = default;
	~PauseView() = default;

	void enter();
	void update();

	void draw();
	void handleInput(ExMessage& msg);
	void quit();

	IMAGE endview, backmenu,continue_game,restart;

};
#pragma once
//界面管理系统:界面状态管理,界面的跳转
#include "view.h"

//获取全局指针
extern view* menuView;
extern view* gameViewInfo;
extern view* endView;

class ViewManager
{
public:
	//当前界面状态
	view* currentView = nullptr;
	//枚举各个界面,用于标记当前所在界面
	enum class ViewType {
		Menu = 1,
		GameInfo,
		End
	};
	ViewManager() = default;
	~ViewManager() {
		if (menuView) { delete menuView; }
		if (gameViewInfo) { delete gameViewInfo; }
		if (endView) { delete endView; }
	}

	//设置当前状态
	void set_current_view(view* view) {
		currentView = view;
		currentView->enter();
	}

	void switch_to(ViewType type) {
		//当调用跳转方法时,先重置(更改)上一个场景的状态
		currentView->quit();
		switch (type)
		{
			case ViewType::Menu:
				currentView = menuView;
				break;
			case ViewType::GameInfo:
				currentView = gameViewInfo;
				break;
			case ViewType::End:
				currentView = endView;
				break;
		}

		//重置(更改)下一个界面的状态
		currentView->enter();
	}

	void UPDATE() {
		currentView->update();
		//更新界面
		//界面运行逻辑
	};
	void DRAW() {
		currentView->draw();
		//绘制界面
	};
	void INPUT(ExMessage& msg) {
		currentView->handleInput(msg);
		//接受操作信息
		//1.切换界面 则更改 currentView为对应界面的全局指针
		//2.进行操作 则调用对应的方法
	};
	
};
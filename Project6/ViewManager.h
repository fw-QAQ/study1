#pragma once
//界面管理系统:界面状态管理,界面的跳转
#include "view.h"

//获取全局指针
extern view* menuView;
extern view* gameViewInfo;
extern view* endView;
extern view* pauseView;
extern view* rankView;
extern view* teamInfo;
extern view* setView;
class ViewManager
{
public:
	//当前界面状态
	view* currentView = nullptr;
	//枚举各个界面,用于标记当前所在界面
	enum class ViewType {
		Invalid = 0,  // 无效类型（默认/错误）
		Menu,
		GameInfo,
		End,
		Pause,
		Rank,
		TeamInfo,
		Set
	};
	// 构造函数：初始化时确保currentView不为空（默认设为菜单界面）
	ViewManager() {
		// 若全局指针已初始化，默认进入菜单界面
		if (menuView) {
			set_current_view(menuView);
		}
	}
	~ViewManager() {
		// 先退出当前界面
		if (currentView) {
			currentView->quit();
		}
		// 释放全局指针（避免空指针delete）
		if (menuView) {
			delete menuView;
			menuView = nullptr; // 置空避免野指针
		}
		if (gameViewInfo) {
			delete gameViewInfo;
			gameViewInfo = nullptr;
		}
		if (endView) {
			delete endView;
			endView = nullptr;
		}
		if (rankView)
		{
			delete rankView;
			rankView = nullptr;
		}
		if (teamInfo)
		{
			delete teamInfo;
			teamInfo = nullptr;
		}
		if (setView)
		{
			delete setView;
			setView = nullptr;
		}
	}

	// 设置当前界面
	void set_current_view(view* targetView) {
		// 空指针保护
		if (targetView == nullptr) {
			return;
		}
		// 切换并初始化新界面
		currentView = targetView;
		currentView->enter();
	}

	// 界面跳转核心逻辑
	void switch_to(ViewType type) {
		// 临时变量存储目标界面，避免多次判断

		view* targetView = nullptr;
		switch (type) {
			case ViewType::Menu:
				targetView = menuView;
				break;
			case ViewType::GameInfo:
				targetView = gameViewInfo;
				break;
			case ViewType::End:
				targetView = endView;
				break;
			case ViewType::Pause:
				targetView = pauseView;
				break;
			case ViewType::Rank:
				targetView = rankView;
				break;
			case ViewType::TeamInfo:
				targetView = teamInfo;
				break;
			case ViewType::Set:
				targetView = setView;
				break;
			default: // 非法类型：默认切回菜单
				targetView = menuView;
				break;
		}

		// 目标界面为空时，直接返回（避免崩溃）
		if (targetView == nullptr) {
			return;
		}

		// 安全切换：先退出当前界面 → 切换指针 → 进入新界面,但是在暂停界面不应该进行游戏界面的quit
		if (currentView)
		{
			if (currentView == gameViewInfo && targetView == pauseView)//如果当前指针是游戏界面，然后目标切换是暂停界面，不应该调用quit
			{
				//do nothing
			}
			else if (currentView == pauseView && targetView == menuView) 
			{
				gameViewInfo->quit();
			}
			else
			{
				currentView->quit();
			}
		}
		view* tempView = currentView;//临时监测指针，主要用于暂停切换游戏，防止游戏界面再次运行enter
		currentView = targetView;
		//如果不是暂停切回游戏界面则会允许 运行enter()
		if (!(tempView == pauseView && targetView == gameViewInfo))
			currentView->enter();
	}
	//处理暂停界面重新开始
	void switch_to(ViewType type, int flag) {
		gameViewInfo->quit();
		currentView = gameViewInfo;
		currentView->enter();
	}

	// 统一转发更新指令
	void update() {
		if (currentView) {
			currentView->update();
		}
	}
	// 统一转发绘制指令
	void draw() {
		if (currentView) {
			currentView->draw();
		}
	}
	// 统一转发输入处理指令
	void handleInput(ExMessage& msg) {
		if (currentView) {
			currentView->handleInput(msg);
		}
	}

};
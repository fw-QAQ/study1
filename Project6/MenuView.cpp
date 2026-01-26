#include "MenuView.h"

void MenuView::enter()
{
}

void MenuView::update()
{

}
void MenuView::draw()
{
	IMAGE main_Img;
	loadimage(&main_Img, _T("./Asset/backgroud/menuview.png"), 640, 960);
	putimage_new(0, 0, &main_Img);

	//button间隔20像素
	IMAGE start_Img;
	loadimage(&start_Img, _T("./Asset/button/start.png"), 180, 60);
	putimage_new(230, 270, &start_Img);

	IMAGE rate_Img;
	loadimage(&rate_Img, _T("./Asset/button/rate.png"), 180, 60);
	putimage_new(230, 350, &rate_Img);

	IMAGE sellect_Img;
	loadimage(&sellect_Img, _T("./Asset/button/sellect1.png"), 180, 60);
	putimage_new(230, 430, &sellect_Img);

	IMAGE game_intro_Img;
	loadimage(&game_intro_Img, _T("./Asset/button/game_intro1.png"), 180, 60);
	putimage_new(230, 510, &game_intro_Img);

	IMAGE set_Img;
	loadimage(&set_Img, _T("./Asset/button/set.png"), 180, 60);
	putimage_new(230, 590, &set_Img);

	IMAGE group_intro_Img;
	loadimage(&group_intro_Img, _T("./Asset/button/introduce.png"), 180, 60);
	putimage_new(230, 670, &group_intro_Img);

	IMAGE quit_Img;
	loadimage(&quit_Img, _T("./Asset/button/quit.png"), 180, 60);
	putimage_new(230, 750, &quit_Img);
}

/*
负责人：
功能描述:通过监听鼠标消息，选择进入不同的消息(当前菜单只有开始游戏和退出游戏两个选项)
参数：鼠标消息
返回值：void
*/
void MenuView::handleInput(ExMessage& msg)
{

	if (msg.message == WM_LBUTTONDOWN) {
		//开始游戏 x:230-410  y:270-330
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 270 && msg.y <= 330) {
			viewManager->switch_to(ViewManager::ViewType::GameInfo);
		}
		//排行榜   y:350-410
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 350 && msg.y <= 410) {
			viewManager->switch_to(ViewManager::ViewType::Rate);
		}
		//仓库       430-490
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 430 && msg.y <= 490) {
			/*viewManager->switch_to(ViewManager::ViewType::GameInfo);*/
		}
		//游戏介绍   510-570
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 510 && msg.y <= 570) {
			/*viewManager->switch_to(ViewManager::ViewType::GameInfo);*/
		}
		//设置       590-650
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 590 && msg.y <= 650) {
			/*viewManager->switch_to(ViewManager::ViewType::GameInfo);*/
		}
		//团队介绍   670-730
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 670 && msg.y <= 730) {
			/*viewManager->switch_to(ViewManager::ViewType::GameInfo);*/
		}
		//退出       750-810
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 750 && msg.y <= 810) {
			exit(0);
		}
	}
}

void MenuView::quit() {

}
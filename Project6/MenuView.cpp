#include "MenuView.h"
#include "SetView.h"
extern view* setView;
void MenuView::enter()
{
}

void MenuView::update()
{

}
void MenuView::draw()
{

	//按钮框图
	IMAGE button_scale;
	loadimage(&button_scale, _T("./Asset/background/button_scale.png"),180, 60);
	//菜单背景图
	IMAGE menu_Img;
	loadimage(&menu_Img, _T("./Asset/background/MenuView.png"), 640, 960);
	putimage_new(0, 0, &button_scale);
	putimage_new(0, 0, &menu_Img);
	
	//游戏logo
	IMAGE logo;
	loadimage(&logo, _T("./Asset/background/logo.png"), 560, 200);
	putimage_new(40, 50, &button_scale);
	putimage_new(40, 50, &logo);
	//button间隔20像素
	IMAGE start_Img;
	loadimage(&start_Img, _T("./Asset/button/start.png"), 180, 60);
	putimage_new(230, 270, &button_scale);
	putimage_new(230, 270, &start_Img);

	IMAGE rank_Img;
	loadimage(&rank_Img, _T("./Asset/button/rank.png"), 180, 60);
	putimage_new(230, 350, &button_scale);
	putimage_new(230, 350, &rank_Img);

	IMAGE rep_Img;
	loadimage(&rep_Img, _T("./Asset/button/rep.png"), 180, 60);
	putimage_new(230, 430, &button_scale);
	putimage_new(230, 430, &rep_Img);

	IMAGE game_intro_Img;
	loadimage(&game_intro_Img, _T("./Asset/button/gameinfo.png"), 180, 60);
	putimage_new(230, 510, &button_scale);
	putimage_new(230, 510, &game_intro_Img);

	IMAGE set_Img;
	loadimage(&set_Img, _T("./Asset/button/set.png"), 180, 60);
	putimage_new(230, 590, &button_scale);
	putimage_new(230, 590, &set_Img);

	IMAGE team_intro_Img;
	loadimage(&team_intro_Img, _T("./Asset/button/teaminfo.png"), 180, 60);
	putimage_new(230, 670, &button_scale);
	putimage_new(230, 670, &team_intro_Img);

	IMAGE exit_Img;
	loadimage(&exit_Img, _T("./Asset/button/exit.png"), 180, 60);
	putimage_new(230, 750, &button_scale);
	putimage_new(230, 750, &exit_Img);

}

/*
负责人：
功能描述:通过监听鼠标消息，选择进入不同的消息
参数：鼠标消息
返回值：void
*/
void MenuView::handleInput(ExMessage& msg)
{

	if (msg.message == WM_LBUTTONDOWN) {
		//开始游戏 x:230-410  y:270-330
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 270 && msg.y <= 330) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			viewManager->switch_to(ViewManager::ViewType::GameInfo);
		}
		//排行榜   y:350-410
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 350 && msg.y <= 410) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			viewManager->switch_to(ViewManager::ViewType::Rank);
		}
		//仓库       430-490
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 430 && msg.y <= 490) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			/*viewManager->switch_to(ViewManager::ViewType::GameInfo);*/
		}
		//游戏介绍   510-570
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 510 && msg.y <= 570) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			/*viewManager->switch_to(ViewManager::ViewType::GameInfo);*/
		}
		//设置       590-650
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 590 && msg.y <= 650) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			viewManager->switch_to(ViewManager::ViewType::Set);
		}
		//团队介绍   670-730
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 670 && msg.y <= 730) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			viewManager->switch_to(ViewManager::ViewType::TeamInfo);
		}
		//退出       750-810
		if (msg.x >= 230 && msg.x <= 410 && msg.y >= 750 && msg.y <= 810) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			exit(0);
		}
	}
}
void MenuView::quit(){
}
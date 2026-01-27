#include"PauseView.h"
extern view* setView;
void PauseView::enter()
{
	//进入界面,初始化界面数据
	loadimage(&endview, "./Asset/background/endview.png", 640, 960);
	loadimage(&continue_game,"./Asset/button/continue.png",180,60);
	loadimage(&backmenu, "./Asset/button/back.png", 180, 60);
	loadimage(&restart, "./Asset/button/restart.png", 180, 60);
}

void PauseView::update()
{
	//更新界面
}
void PauseView::draw()
{
	//绘制界面
	putimage_new(0, 0, &endview);
	putimage_new(340, 690, &backmenu);
	putimage_new(120, 690, &continue_game);
	putimage_new(230, 780, &restart);
	
}
void PauseView::handleInput(ExMessage& msg)
{
	//接受操作信息
	if (msg.message == WM_LBUTTONDOWN)
	{
		if (msg.x > 340 && msg.y > 690 &&
			msg.x < 520 && msg.y < 750)
		{
			if (setView->soundEffect_is_open)
			{
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			// 返回菜单
			if (viewManager)
			{
				viewManager->switch_to(ViewManager::ViewType::Menu);
			}
		}
		
		if (msg.x > 120 && msg.y > 690 &&
			msg.x < 300 && msg.y < 750)
		{
			if (setView->soundEffect_is_open)
			{
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			// 切回到游戏界面
			if (viewManager)
			{
				viewManager->switch_to(ViewManager::ViewType::GameInfo);
			}
		}
		//重新开始
		if (msg.x > 230 && msg.y > 780 &&
			msg.x < 410 && msg.y < 840)
		{
			if (setView->soundEffect_is_open)
			{
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
				mciSendString("play ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
				mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
			}
			// c
			if (viewManager)
			{
				viewManager->switch_to(ViewManager::ViewType::GameInfo, 1);
			}
		}
	}

	


}
void PauseView::quit()
{
	//退出界面
}
#include"PauseView.h"

void PauseView::enter()
{
	//进入界面,初始化界面数据
	loadimage(&endview, "./Asset/backgroud/endview.png", 640, 960);
	loadimage(&backmenu, "./Asset/button/backmenu.png", 180, 60);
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
}
void PauseView::handleInput(ExMessage& msg)
{
	//接受操作信息
	if (msg.message == WM_LBUTTONDOWN)
	{
		if (msg.x > 340 && msg.y > 690 &&
			msg.x < 520 && msg.y < 690 + 60)
		{
			// 切换到主菜单界面
			if (viewManager)
			{
				viewManager->switch_to(ViewManager::ViewType::GameInfo);
			}
		}
	}


}
void PauseView::quit()
{
	//退出界面
}
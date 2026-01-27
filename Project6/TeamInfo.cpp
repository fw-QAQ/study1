#include "TeamInfo.h"
#include "SetView.h"
extern view* setView;
void TeamInfo::enter()
{
	/*loadimage(&bg, _T("./Asset/background/menuView.png"), 640, 960);*/
	loadimage(&fg, _T("./Asset/background/TeamIntro.png"), 640, 320);
	loadimage(&back_button, _T("./Asset/button/back.png"), 180, 60);
}

void TeamInfo::draw()
{
	setbkcolor(WHITE);

	/*putimage_new(0, 0, &bg);*/
	putimage_new(0, 100, &fg);
	putimage_new(230, 860, &back_button);

	settextcolor(BLACK);
	settextstyle(80, 0, _T("Harlow Solid 半展开 斜体"));
	outtextxy(320 - textwidth(group) / 2, 10, group);
	settextstyle(50, 0, _T("微软雅黑"));
	outtextxy(100, 465, str1);
	outtextxy(100, 525, str2);
	outtextxy(100, 585, str3);
	outtextxy(100, 645, str4);
	outtextxy(100, 705, str5);
	outtextxy(100, 765, str6);
}

void TeamInfo::update()
{

}

void TeamInfo::handleInput(ExMessage& msg) 
{
	if (msg.message == WM_LBUTTONDOWN) {
		if (msg.x >= 230 && msg.x <= 410 &&
			msg.y >= 860 && msg.y <= 920) {
			if (setView->soundEffect_is_open)
			{
				//添加音效
				mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
			}
			if (viewManager)
			{
				viewManager->switch_to(ViewManager::ViewType::Menu);
			}
		}
	}
}
void TeamInfo::quit()
{

}
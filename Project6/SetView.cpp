#include "SetView.h"
#include <iostream>
#include<string>
using namespace std;
extern view* setView;
string music = "bgm_1";//默认音乐
int volume = 50;//默认音量

void SetView::enter()
{
	//加载图片
	loadimage(&bg, _T("./Asset/background/SetView.png"),640,960);
	loadimage(&back_button, _T("./Asset/button/back.png"),180, 60);
	loadimage(&bgm1, _T("./Asset/button/music1.png"), 180, 60);
	loadimage(&bgm2, _T("./Asset/button/music2.png"), 180, 60);
	loadimage(&soundeffect_1, _T("./Asset/button/openeffect.png"), 180, 60);
	loadimage(&soundeffect_2, _T("./Asset/button/closeeffect.png"), 180, 60);
	loadimage(&pause_music, _T("./Asset/button/pausemusic.png"), 180.60);
}

void SetView::update()
{

}

void SetView::draw()
{
	putimage(0, 0, &bg);
	putimage_new(230, 290, &bgm1);
	putimage_new(230, 380, &bgm2);
	putimage_new(230, 470, &pause_music);
	if (soundEffect_is_open)
	{
		putimage_new(230, 560, &soundeffect_2);
	}
	else
	{
		putimage_new(230, 560, &soundeffect_1);
	}
	putimage_new(230, 710, &back_button);
}

void SetView::handleInput(ExMessage& msg)
{
    if (msg.message == WM_LBUTTONDOWN) { // 判断鼠标左键按下
        // 判断点击音乐按钮
        if (msg.x >= 230 && msg.x <= 410) {
            if (msg.y >= 290 && msg.y <= 350) { // 音乐1
                music = "bgm_1";
                mciSendString("close BGM", 0, 0, 0);
                mciSendString("open ./Asset/music/bgm/bgm_1.mp3 type mpegvideo alias BGM", 0, 0, 0);
                mciSendString("play BGM repeat", 0, 0, 0);
            }
            else if (msg.y >= 380 && msg.y <= 440) { // 音乐2
                music = "bgm_2";
                mciSendString("close BGM", 0, 0, 0);
                mciSendString("open ./Asset/music/bgm/bgm_2.mp3 type mpegvideo alias BGM ", 0, 0, 0);
                mciSendString("play BGM repeat", 0, 0, 0);
            }
            else if (msg.y >= 470 && msg.y <= 530) { // 暂停音乐
                music = "暂停";
                mciSendString("pause BGM", 0, 0, 0);
            }
            else if (msg.y >= 560 && msg.y <= 620) { // 游戏音效改变
                soundEffect_is_open = !soundEffect_is_open;
            }
        }
        // 点击返回按钮
        if (msg.x >= 230 && msg.x <= 410 && msg.y >= 710 && msg.y <= 770) {
            if (setView->soundEffect_is_open)
            {
                //添加音效
                mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo", 0, 0, 0);
                mciSendString("play ./Asset/music/soundEffect/click_music02.mp3",0,0,0);
                mciSendString("close ./Asset/music/soundEffect/click_music02.mp3", 0, 0, 0);
            }
            viewManager->switch_to(ViewManager::ViewType::Menu); // 切换到主菜单
            FlushMouseMsgBuffer();
            return;
        }
    }
}
void SetView::quit()
{
	 
}

#define _CRT_SECURE_NO_WARNINGS
#include "EndView.h"
#include "view.h"
#include "SetView.h"
extern view* setView;
/*
负责人：毕天一
功能描述:加载结算界面的图片
参数：void
返回值:void
*/
void EndView::enter()
{
    loadimage(&endview, "./Asset/background/endview.png", 640, 960);
    loadimage(&restart, "./Asset/button/restart.png", 180, 60);
    loadimage(&backmenu, "./Asset/button/back.png", 180, 60);
    //加载结算界面图片
}
/*
负责人：
功能描述:绘制结算画面，包含分数图片显示等信息
参数：void
返回值:void
*/
void EndView::draw()
{
    putimage(0, 0, &endview);
    putimage_new(120, 690, &restart);
    putimage_new(340, 690, &backmenu);
    //----绘制得分----
    setbkmode(TRANSPARENT);
    settextstyle(40, 0, _T("宋体"));

    char F[256];
    sprintf(F, "%d", GameViewInfo::score);
    setcolor(RGB(184, 184, 186));
    outtextxy(383, 368, F);
    outtextxy(200, 368, _T("SCORES:"));
    settextcolor(WHITE);
    outtextxy(380, 365, F);
    outtextxy(200, 365, _T("SCORES:"));
    //----绘制得分----
}


/*
负责人：
功能描述：按任意键返回菜单
参数：键盘消息
返回值：void
*/
void EndView::handleInput(ExMessage& msg)
{
    // 处理鼠标左键点击事件
    if (msg.message == WM_LBUTTONDOWN)
    {
        // 检查是否点击"重来"按钮区域
        if (msg.x > 120 && msg.y > 690 &&
            msg.x < 400 && msg.y < 750)
        {
            if (setView->soundEffect_is_open)
            {
                //添加音效
                mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 alias click_sound", 0, 0, 0);
                mciSendString("play click_sound", 0, 0, 0);
                // 播放完毕后关闭并释放资源
                mciSendString("close click_sound", 0, 0, 0);
            }
            // 切换到游戏界面
            if (viewManager)
            {
                viewManager->switch_to(ViewManager::ViewType::GameInfo);
            }
        }
        // 检查是否点击"返回菜单"按钮区域
        else if (msg.x > 340 && msg.y > 690 &&
            msg.x < 520 && msg.y < 690 + 60)
        {
            if (setView->soundEffect_is_open)
            {
                //添加音效
                mciSendString("open ./Asset/music/soundEffect/click_music02.mp3 type mpegvideo alias click_sound", 0, 0, 0);
                mciSendString("play click_sound", 0, 0, 0);
                // 播放完毕后关闭并释放资源
                mciSendString("close click_sound", 0, 0, 0);
            }
            // 切换到主菜单界面
            if (viewManager)
            {
                viewManager->switch_to(ViewManager::ViewType::Menu);
            }
        }
       
    }
}

void EndView::quit() {

}

void EndView::update()
{

}
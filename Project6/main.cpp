#include <iostream>
#include <graphics.h>
#include "ViewManager.h"
#include "Bullet.h"
#include "EnemyPlane.h"
#include "PlayerPlane.h"
#include "GameViewInfo.h"
#include "EndView.h"
#include "MenuView.h"
#include "ParticleSystem.h"
#include"PauseView.h"
#include"RankView.h"
#include "TeamInfo.h"
#include "SetView.h"
#pragma comment(lib, "msimg32.lib")
vector<player_data>p_dateBar;  //榜单上10个成绩
PlayerPlane* player = new PlayerPlane();
PlayerPlane::PlaneType Player_Plane_Type;
ViewManager* viewManager = new ViewManager();
view* menuView = new MenuView();
view* gameViewInfo = new GameViewInfo();
view* endView = new EndView();
view* pauseView=new PauseView();
view* rankView = new RankView();
view* teamInfo = new TeamInfo();
view* setView = new SetView();
//粒子系统实例
ParticleSystem particleSystem;
int main()
{
    Player_Plane_Type = PlayerPlane::PlaneType::PLAYER1;
    player->PlaneTypeInit(Player_Plane_Type);
    srand(time(0)); // 初始化随机数种子
    // 1. 初始化图形界面（640×960）
    initgraph(640, 960);
    SetWindowText(GetHWnd(), _T("飞机大战"));
    //读入玩家数据
    RankView().readPlayerDate();
    //粒子特性

    // 2. 初始化视图管理器
    viewManager->set_current_view(menuView);
    //播放背景音乐
    mciSendString("open ./Asset/music/bgm/bgm_2.mp3  type mpegvideo alias BGM", NULL, 0, NULL);
    mciSendString("play BGM repeat", NULL, 0, NULL);

    // 3. 游戏主循环
    ExMessage msg;
    // 游戏主循环（完全对齐你的参考代码）
    while (true)
    {
        BeginBatchDraw();
        DWORD start_time = GetTickCount();
        peekmessage(&msg);
        viewManager->handleInput(msg);
        // 2. 更新逻辑
        viewManager->update();

        //粒子特效更新，原则上应该是有粒子执行渲染，但是目前没有实现，采用的是每帧更新，可能浪费性能
        float dt = particleSystem.GetDeltaTime();//时间
        particleSystem.OnUpdate(dt);

        // 3. 绘制画面
        cleardevice();
        viewManager->draw();
        //粒子渲染，原则上应该有粒子才进行渲染，目前没有实现无粒子时，会消耗遍历粒子池的性能
        particleSystem.OnRender();

        FlushBatchDraw();

        // 4. 帧率控制（90帧）
        DWORD end_time = GetTickCount();
        DWORD delta_time = end_time - start_time;
        if (delta_time < 1000 / 90) {
            Sleep(1000 / 90 - delta_time);
        }

    }
    EndBatchDraw();
    return 0;
}

//粒子系统的实例
//ParticleSystem particleSystem;
//float dt = particleSystem.GetDeltaTime();//时间
// 在你想发射的地方使用该函数
//particleSystem.Emit(particleSystem.fireworks_props);
// 放入主循环中
//particleSystem.OnUpdate(dt);
//particleSystem.OnRender();
#pragma once
#include <graphics.h>
#include <iostream>
#include <Windows.h>
#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")
inline void putimage_new(int x, int y, IMAGE* img) {
	int w = img->getwidth();
	int h = img->getheight();
	AlphaBlend(GetImageHDC(NULL), x, y, w, h,
		GetImageHDC(img), 0, 0, w, h, { AC_SRC_OVER,0,255,AC_SRC_ALPHA });
}
class view
{
public:
	view() = default;
	~view() = default;

	virtual void enter() {
		//进入界面,初始化界面数据
	};
	virtual void update() {
		//更新界面
	};
	virtual void draw() {
		//绘制界面
	};
	virtual void handleInput(ExMessage& msg) {
		//接受操作信息
	};
	virtual void quit() {
		//退出界面
	};
	bool soundEffect_is_open;

};
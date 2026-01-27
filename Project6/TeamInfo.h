#pragma once
#include "view.h"
#include "ViewManager.h"
extern ViewManager* viewManager;
class TeamInfo :public view
{
public:

	
	TeamInfo() = default;
	~TeamInfo() = default;
	//前景图：专业团队 
	//背景图：默认白色
	//返回菜单按钮
	IMAGE fg, bg, back_button;

	void enter();
	void draw();
	void update();
	void handleInput(ExMessage& msg);
	void quit();

	char group[100] = "字节与心跳";
	char str1[100] = "组长 ：刘宇飞";
	char str2[100] = "副组长：刘长祺";
	char str3[100] = "技术官：谢大伟 荣耀 苏晓陌";
	char str4[100] = "产品经理：都树钱";
	char str5[100] = "信息官：谭廷云 毕天一";
	char str6[100] = "监督官：陈彦睿";
};

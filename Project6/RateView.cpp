#include"RateView.h"
#include "GameViewInfo.h"

extern vector<player_data>p_dateBar;

void RateView::enter() {
	loadimage(&rateview, _T("./Asset/backgroud/rateview.png"), 640, 960);
	loadimage(&return_button, _T("./Asset/button/backgame.png"), 180, 60);
}
//程序开始时调用，读入数据
void RateView::readPlayerDate() {
	if (isFileEmpty("./Asset/Player_date.txt")) {
		//程序第一次打开，初始化10个成绩 "无" "0"
		for (int i = 0; i < 10; i++) p_dateBar.emplace_back(PlayerPlane::PlaneType::Invalid, 0);
		ofstream outFile("./Asset/Player_data.txt", ios::out);
		for (int i = 0; i < 10; i++) {
			outFile << p_dateBar[i].p_type << " " << p_dateBar[i].score << endl;
		}
		outFile.close();
	}
	else {
		//读入数据
		ifstream inFile("./Asset/Player_data.txt", ios::in);
		for (int i = 0; i < 10; i++) {
			int _p_type, _score;
			inFile >> _p_type >> _score;
			p_dateBar.emplace_back(_p_type, _score);
		}
		inFile.close();
	}
}

bool RateView::isFileEmpty(const string& filePath) {
	ifstream file(filePath, ios::in | ios::ate);
	streampos fileSize = file.tellg();
	file.close();
	return fileSize == 0;
}

void RateView::update() {

}
/*

*/
void RateView::draw() {
	putimage_new(0, 0, &rateview);
	settextstyle(40, 0, _T("黑体"));
	setbkmode(TRANSPARENT);
	//将每一个数据填到对应矩形中，第一名 背景为黑色 ，文字用白色
	for (int i = 0; i < 10; i++) {
		player_data p_d = p_dateBar[i];
		int x1 = 200 - textwidth(p_d.name) / 2;
		int x2 = 420 - textwidth(p_d.outscore) / 2;
		if (i == 0)settextcolor(WHITE);
		else settextcolor(BLACK);
		int y = 255 + i * 60;
		outtextxy(x1, y, p_d.name);
		outtextxy(x2, y, p_d.outscore);
	}
	putimage_new(230, 860, &return_button);
}
void RateView::handleInput(ExMessage& msg) {
	if (msg.message == WM_LBUTTONDOWN) {
		if (msg.x >= 230 && msg.x <= 410 &&
			msg.y >= 860 && msg.y <= 920) {
			if (viewManager)
			{
				viewManager->switch_to(ViewManager::ViewType::Menu);
			}
		}
	}
}
void RateView::quit() {

}
//游戏结束时调用，更新数据
void RateView::updateBar(PlayerPlane::PlaneType player_type, int _score) {
	for (int i = 0; i < 10; i++) {
		if (_score > p_dateBar[i].score) {
			p_dateBar.insert(p_dateBar.begin() + i, player_data(player_type, _score));
			break;
		}
	}
	if (p_dateBar.size() > 10) p_dateBar.pop_back();
	ofstream outFile("./Asset/Player_data.txt", ios::out);
	for (int i = 0; i < 10; i++) {
		outFile << p_dateBar[i].p_type << " " << p_dateBar[i].score << endl;
	}
	outFile.close();
}
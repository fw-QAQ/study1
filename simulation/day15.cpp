#define _CRT_SECURE_NO_WARNINGS 


#include <iostream>
using namespace std;

struct Node
{
	int data;
	Node* next;
};

Node* CreateNode(int d)
{
	Node* pn = new Node;
	pn->data = d;
	pn->next = NULL;
	return pn;
}

void PrintList(Node* p)
{
	Node* cur = p;

	while (cur != NULL)
	{
		cout << cur->data << "--->";
		cur = cur->next;
	}
	cout << "NULL" << endl;
}

void PushBack(Node*& ph, int d)
{
	Node* pn = CreateNode(d);
	if (ph == NULL)//空链表
	{
		ph = pn;
	}
	else //非空链表
	{
		//1. 找最后一个节点
		Node* tail = ph;
		while (tail->next != NULL)
		{
			tail = tail->next;
		}
		//2. 
		tail->next = pn;
	}
}

void PopFront(Node* & ph)
{
	if (ph == NULL)
	{
		cout << "链表为空，无法删除元素" << endl;
	}
	else
	{
		Node* del = ph;
		ph = del->next;
		delete del;
		del = NULL;
	}
}

int main()
{
	//构建一个链表
	//尾部插入元素的方式
	//1 2 3 4
	Node* phead = NULL;//空链表 - 一个元素都没有
	PushBack(phead, 1);
	PushBack(phead, 2);
	PushBack(phead, 3);
	PushBack(phead, 4);
	PrintList(phead);//1 2 3 4

	//头部删除元素
	PopFront(phead);
	PrintList(phead);//2 3 4

	PopFront(phead);
	PrintList(phead);//3 4

	PopFront(phead);
	PrintList(phead);//4

	PopFront(phead);
	PrintList(phead);//空了

	PopFront(phead);
	PrintList(phead);//空了

	return 0;
}



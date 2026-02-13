#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
using namespace std;
const int N = 2e5+10;
int s[N], ne[N], pre[N],e[N];
bool st[N];//用于标记是否出队
int n;
struct Node//创建结构体并重载小于号
{
	int d;
	int x;
	int y;
	bool operator < (const Node& a)const
	{   
		if (d != a.d)
		{
			return d > a.d;
		}
		else if (x != a.x)
		{
			return x > a.x;
		}
		else
		{
			return y > a.y;
		}

	}
};
priority_queue <Node>heap[N];
int main()
{
	cin >> n;
	for (int i = 1; i <= n; i++)
	{
		char ch;
		cin >> ch;
		if (ch == 'B')
		{
			s[i] = 1;//s数组记录男女
		}
	}
	for (int i = 1; i <= n; i++)
	{
		cin >> e[i];//用双向链表记录技术值
		ne[i] = i + 1;
		pre[i] = i - 1;
	}
	pre[1] = ne[n] = 0;//0表示后面没有元素
	for (int i = 2; i <= n; i++)
	{
		if (s[i] != s[i - 1])
		{
			heap->push({ abs(e[i] - e[i - 1]),i - 1,i });//如果相邻为异性记录差值并放入小根堆中提取结果
		}
	}
	vector <Node>ret;//暂存结果
	while (heap->size())
	{
		Node t = heap->top();
		int d = t.d, x = t.x, y = t.y;
		if (st[x] || st[y])//确保x，y没有出队
		{
			continue;
		}
		ret.push_back(t);
		st[x] = st[y] = true;//标记x，y已经出队
		int l = pre[x], r = pre[y];
		ne[pre[x]] = ne[y];
		pre[ne[y]] = pre[x];
		if (l && r &&s[l] != s[r])//判断新的左右是否会成为一队
		{
			heap->push({ abs(e[l] - e[r]),l,r});
		}

	}
	cout << ret.size() << endl;
	for (auto& xm : ret)
	{
		cout << xm.x << " " << xm.y<<endl;
	}
	return 0;
}









//struct Node
//{
//	int f;
//	int x;
//	int y;
//	bool operator < (const Node& x)const
//	{
//		return f > x.f;
//	}
//};
//priority_queue <Node>heap[N];
//int main()
//{
//	int n;
//	cin >> n;
//	for (int i = 0; i <n; i++)
//	{
//		cin >> a[i];
//	}
//	for (int i = 0; i <n; i++)
//	{
//		cin >> b[i];
//	}
//	for (int i = 0; i <n; i++)
//	{
//		heap->push({ a[i] + b[0], i ,0});
//	}
//	for(int k = 0;k < n ; k++)
//	{
//		auto ret = heap->top();
//		heap->pop();
//		int t = ret.f;
//		cout << t << " ";
//		int x = ret.x;
//		int y = ret.y;
//		if(y + 1 <n)//这里使用了n进行判断所以不能写while（n--）
//		heap->push({ a[x] + b[y + 1],x,y + 1 });
//	}
//	return 0;
//}

//int A[N], B[N], C[N];
//using namespace std;
//typedef long long LL;
//struct Node //这里我们定义一个结构体依次存放函数值，函数编号，以及代入的x的值
//{
//	LL f;
//	LL num;
//	LL x;
//	bool operator < (const Node& x)const
//	{
//		return f > x.f;//小根堆，大元素向下坠这里是表达式为真则交换
//	}
//
//};
//LL calc(LL i, LL x)
//{
//
//	return A[i] * x * x + B[i] * x + C[i];
//}
//int n, m;
//priority_queue <Node>heap[N];
//int main()
//{
//	cin >> n >> m;
//	for(LL i = 1;i <= n;i++)
//	{
//		cin >> A[i] >> B[i] >> C[i];
//	}
//	for (LL i = 1; i <= n; i++)
//	{
//		heap->push({ calc(i,1) ,i,1 });
//	}
//	while (m--)
//	{
//		auto t = heap->top();//我们这里先把堆顶的结构体取出来
//		heap->pop();
//		LL f = t.f, num = t.num, x = t.x;//然后取值计算
//		cout << f << " ";
//		heap->push({ calc(num,x+1) ,num,x + 1  });/*计算出来下一项之后再扔回去，然后再取出来堆顶元素进行计算。
//		这样不论我们进行多少次操作都可以保证取出来的是最小的元素*/
//	}
//}
//int a[N];
//int n, k;
//long long sum = 0;
//int main()
//{
//	cin >> n >>k;
//	for (int i = 0; i < n; i++)
//	{
//		cin >> a[i];
//		sum += a[i];
//		if (a[i] % 2 == 0)
//		{
//			heap->push(a[i]);
//		}
//	}
//	while (k-- && heap->size())
//	{
//		int ret = heap->top();
//		ret = ret / 2;
//		sum -= ret;
//		heap->pop();
//		if (ret % 2 == 0)
//		{
//			heap->push(ret);
//		}
//	}
//	
//	cout << sum;
//	return 0;
//}

//int main()
//{
//	int n;
//	cin >> n;
//	while (n--)
//	{
//		int op;
//		cin >> op;
//		if (op == 1)
//		{
//			int x;
//			cin >> x;
//			heap->push(x);
//		}
//		else if (op == 2)
//		{
//			cout << heap->top()<<endl;
//		}
//		else
//		{
//			heap->pop();
//		}
//
//	}
//	return 0;
//}
//int n;
//int heap[N];
//void up(int child)
//{
//	int parent = child/2;
//	while (parent >= 1 && heap[child] <= heap[parent])
//	{
//		swap(heap[child], heap[parent]);
//		child = parent;
//		parent = child / 2;
//	}
//
//}
//void down(int parent)
//{
//	int child = parent * 2;
//	while (child <= n)
//	{
//		if (child + 1 <= n && heap[child + 1] < heap[child])
//		{
//			child++;
//		}
//		if (heap[child] <= heap[parent])
//		{
//			swap(heap[child], heap[parent]);
//			parent = child;
//			child = parent * 2;
//		}
//
//	}
//
//}
//void push(int x)
//{
//	n++;
//	heap[n] = x;
//	up(x);
//}
//void pop(void)
//{
//	swap(heap[1], heap[n]);
//	n--;
//	down(1);
//}

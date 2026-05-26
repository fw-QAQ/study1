#include<stdio.h>
#include<stdlib.h>
#include<assert.h>
#include <stdbool.h>
#include<time.h>
typedef int HPDataType;
typedef struct Heap
{
	HPDataType* _a;
	int _size;
	int _capacity;
}Heap;
typedef Heap* HP;
void Swap(HPDataType* px, HPDataType* py)
{
	HPDataType tmp = *px;
	*px = *py;
	*py = tmp;
}

HP CreatHeap()
{
	HP NewNode = (HP)malloc(sizeof(Heap));
	if (NewNode == NULL)
	{
		perror("Creat fale");
		exit(-1);
	}
	return NewNode;
}
void HeapInit(HP php)
{
	assert(php);
	php->_a = NULL;
	php->_capacity = 0;
	php->_size = 0;
}

void HeapDestory(Heap* hp)
{
	assert(hp);
	free(hp->_a);
	hp->_a = NULL;
	hp->_capacity = 0;
	hp->_size = 0;
}
// 堆的插入
void AdjustUp(HPDataType* a,int child)
{
	int parent = (child - 1) / 2;
	while (child > 0)
	{
		if (a[parent] > a[child])
		{
			Swap(&a[parent], &a[child]);
		}
		child = parent;
		parent = (child - 1) / 2;
	}
}
void AdjustDown(HPDataType* a, int n, int parent)
{
	int child = parent * 2 + 1;

	while (child < n)
	{
		if (child + 1 < n && a[child + 1] < a[child])
		{
			child++;
		}
		if (a[child] < a[parent])
		{
			Swap(&a[child], &a[parent]);
		}
		parent = child;
		child = parent * 2 + 1;
	}
}
void HeapPush(Heap* hp, HPDataType x)
{
	assert(hp);
	if (hp->_capacity == hp->_size)
	{
		int NewCapacity = hp->_capacity == 0 ? 4 : hp->_capacity * 2;
		HPDataType* tmp = (HPDataType*)realloc(hp->_a, sizeof(HPDataType) * NewCapacity);
		if (tmp == NULL)
		{
			perror("realloc fail");
			exit(-1);
		}
		hp->_capacity = NewCapacity;
		hp->_a = tmp;
	}
	hp->_a[hp->_size++] = x;
	AdjustUp(hp->_a, hp->_size - 1);
}

void HeapPop(Heap* hp)
{
	assert(hp);
	assert(hp->_size > 0);
	Swap(&hp->_a[0], &hp->_a[hp->_size - 1]);
	hp->_size--;
	AdjustDown(hp->_a, hp->_size, 0);
}
HPDataType HeapTop(Heap* hp)
{
	assert(hp && hp->_size > 0);
	return hp->_a[0];
}

int HeapSize(Heap* hp)
{
	assert(hp);
	return hp->_size - 1;
}

int HeapEmpty(Heap* hp)
{
	assert(hp);
	return hp->_size == 0 ? 1 : 0;
}
void HeapPrint(Heap* hp)
{
	assert(hp);

	for (int i = 0; i < hp->_size; i++)
	{
		printf("%d ", hp->_a[i]);
	}
	printf("\n");

	
}

//int main()
//{
//	Heap hp;
//	HeapInit(&hp);
//
//	int arr[] = { 10, 5, 8, 3, 7, 2, 6, 1, 9, 4 };
//	int n = sizeof(arr) / sizeof(arr[0]);
//
//	for (int i = 0; i < n; i++)
//	{
//		HeapPush(&hp, arr[i]);
//	}
//
//	printf("heap:");
//	HeapPrint(&hp);
//
//	printf("heap out:");
//	while (!HeapEmpty(&hp))
//	{
//		printf("%d ", HeapTop(&hp));
//		HeapPop(&hp);
//	}
//	printf("\n");
//
//	HeapDestory(&hp);
//	return 0;
//}
void HeapSort(int* a, int n)
{
	
	for (int i = 1; i < n; i++)
	{
		AdjustUp(a , i);
	}
	int end = n - 1;
	while (end > 0)
	{
		Swap(&a[0], &a[end]);  
		AdjustDown(a, end, 0);  
		end--;
	}
}
void CreateNDate()
{
	// 造数据
	int n = 10000;
	srand(time(0));
	const char* file = "data.txt";
	FILE* fin = fopen(file, "w");
	if (fin == NULL)
	{
		perror("fopen error");
		return;
	}

	for (size_t i = 0; i < n; ++i)
	{
		int x = rand() % 1000000;
		fprintf(fin, "%d\n", x);
	}

	fclose(fin);
}

void PrintTopK(int k,int* a,int sz)
{
	assert(a);
	int i = 0;
	int* p = (int*)malloc(sizeof(int) * k);
	assert(p);
	for (int i = 0; i < sz; i++)
	{
		if (a[i] > p[0])
		{
			p[0] = a[i];
			AdjustDown(p, k, 0);
		}
	}
}
int main()
{
	int a[] = { 10, 5, 8, 3, 7, 2, 6, 1, 9, 4 };
	int n = sizeof(a) / sizeof(a[0]);

	HeapSort(a, n);

	for (int i = 0; i < n; i++)
	{
		printf("%d ", a[i]);
	}
	printf("\n");

	return 0;
}


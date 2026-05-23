#define _CRT_SECURE_NO_WARNINGS 1
#include<iostream>
#include<vector>
using namespace std;
class MyCircularQueue {
public:
    vector<int> q;
    int front;
    int rear;
    int cnt;
    int k;

    MyCircularQueue(int k) {
        this->k = k;
        q.resize(k);
        front = 0;
        rear = 0;
        cnt = 0;
    }

    bool enQueue(int value) {
        if (isFull()) {
            return false;
        }
        q[rear] = value;
        rear = (rear + 1) % k;
        cnt++;
        return true;
    }

    bool deQueue() {
        if (isEmpty()) {
            return false;
        }
        front = (front + 1) % k;
        cnt--;
        return true;
    }

    int Front() {
        if (isEmpty()) {
            return -1;
        }
        return q[front];
    }

    int Rear() {
        if (isEmpty()) {
            return -1;
        }
        return q[(rear - 1 + k) % k];
    }

    bool isEmpty() {
        return cnt == 0;
    }

    bool isFull() {
        return cnt == k;
    }
};
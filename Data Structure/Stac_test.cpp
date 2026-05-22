#define _CRT_SECURE_NO_WARNINGS 1
#include<iostream>
#include<stack>
using namespace std;
class MyQueue {
public:
    stack<int>Int, Out;
    MyQueue() {

    }

    void push(int x) {
        Int.push(x);
    }

    int pop() {
        if (Out.empty())
        {
            while (!Int.empty())
            {
                int i = Int.top();
                Int.pop();
                Out.push(i);
            }
        }
        int i = Out.top();
        Out.pop();
        return i;
    }

    int peek() {
        if (Out.empty()) {
            while (!Int.empty()) {
                Out.push(Int.top());
                Int.pop();
            }
        }
        return Out.top();
    }

    bool empty() {
        if (Int.empty() && Out.empty())
        {
            return true;
        }
        return false;
    }
};

/**
 * Your MyQueue object will be instantiated and called as such:
 * MyQueue* obj = new MyQueue();
 * obj->push(x);
 * int param_2 = obj->pop();
 * int param_3 = obj->peek();
 * bool param_4 = obj->empty();
 */
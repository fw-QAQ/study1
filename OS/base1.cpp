//#include<iostream>
//#include<cstring>
//#include<cassert>
//#include <cstdio>
//#include<cstdlib>
//#include <ctype.h>
//
//using namespace std;
//int my_atoi(const char* str)
//{
//	assert(str != NULL);
//	int flag = 0;
//	int sign = 1;
//	while (isspace(str[flag]))
//	{
//		flag++;
//	}
//	if (str[flag] == '+' || str[flag] == '-')
//	{
//		if (str[flag] == '-')
//		{
//			sign = -1;
//		}
//		flag++;
//	}
//	if (str[flag] < '0' || str[flag] > '9')
//	{
//		return 0;
//	}
//	int ret = 0;
//	while (isdigit(str[flag]))
//	{
//		ret = ret * 10 + (str[flag] - '0');
//		flag++;
//	}
//	return ret * sign;
//}
//int main()
//{
//	int* p = (int*)malloc(20);
//	if (p == NULL)
//	{
//		perror("malloc");
//		return 1;
//	}
//	int i = 0;
//	for (int i = 0; i < 5; i++)
//	{
//		*(p + i) = i + 1;
//	}
//
//	return 0;
//}
//
//#include <iostream>
//#include <thread>
//#include <mutex>
//using namespace std;
//
//int counter = 0;
//mutex mtx;
//
//void add() {
//    for (int i = 0; i < 100000; i++) {
//        mtx.lock();
//        counter++;
//        mtx.unlock();
//    }
//}
//
//int main() {
//    thread t1(add);
//    thread t2(add);
//
//    t1.join();
//    t2.join();
//
//    cout << counter << endl;
//    return 0;
//}
#include <iostream>
#include <thread>
#include <queue>
#include <vector>
#include <functional>
#include <mutex>
#include <condition_variable>

class ThreadPool {
private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;

    std::mutex mtx;
    std::condition_variable cv;
    bool stop = false;

public:
    ThreadPool(int n) {
        for (int i = 0; i < n; i++) {
            workers.emplace_back([this]() {
                while (true) {
                    std::function<void()> task;

                    {
                        std::unique_lock<std::mutex> lock(mtx);

                        cv.wait(lock, [this]() {
                            return stop || !tasks.empty();
                            });

                        if (stop && tasks.empty()) {
                            return;
                        }

                        task = tasks.front();
                        tasks.pop();
                    }

                    task();
                }
                });
        }
    }

    void submit(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(mtx);
            tasks.push(task);
        }
        cv.notify_one();
    }

    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            stop = true;
        }

        cv.notify_all();

        for (auto& t : workers) {
            t.join();
        }
    }
};
int main() {
    ThreadPool pool(4);

    for (int i = 0; i < 10; i++) {
        pool.submit([i]() {
            std::cout << "task " << i << " running\n";
            });
    }

    return 0;
}
#include<iostream>
#include<unistd.h>
#include<pthread.h>
pthread_mutex_t mutex;
pthread_cond_t cond;
int turn = 0;


// 线程A的执行函数
void* ThreadA(void* arg)
{


    for (int i = 0; i < 10; i++)
    {
        pthread_mutex_lock(&mutex);
        while (turn != 0)
        {
            pthread_cond_wait(&cond, &mutex);
        }
        std::cout << "我是进程A" << std::endl;
        turn = 1;
        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }
    return nullptr;

}


// 线程B的执行函数
void* ThreadB(void* arg)
{
    for (int i = 0; i < 10; i++)
    {
        pthread_mutex_lock(&mutex);
        while (turn != 1)
        {
            pthread_cond_wait(&cond, &mutex);
        }
        std::cout << "我是进程B" << std::endl;
        turn = 0;
        pthread_cond_signal(&cond);
        pthread_mutex_unlock(&mutex);
    }
    return nullptr;

}


// 主函数
int main()
{

    pthread_t a, b;

    pthread_cond_init(&cond, nullptr);
    pthread_mutex_init(&mutex, nullptr);

    pthread_create(&a, nullptr, ThreadA, nullptr);
    pthread_create(&b, nullptr, ThreadB, nullptr);

    pthread_join(a, nullptr);
    pthread_join(b, nullptr);
    pthread_cond_destroy(&cond);

    pthread_mutex_destroy(&mutex);

    return 0;

}

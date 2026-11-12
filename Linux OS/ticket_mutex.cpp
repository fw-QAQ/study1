#include <pthread.h>
#include <iostream>
#include <unistd.h>
#include <vector>
int tickets = 20;
// TODO 2：定义全局tickets，初始值20

// TODO 3：定义全局pthread_mutex_t互斥锁
pthread_mutex_t mutex;
void* SellTicket(void* arg)
{
    // TODO 4：通过arg获取窗口编号
    int window_id = *static_cast<int*>(arg);
    // TODO 5：循环执行售票逻辑
    while (true)
    {
        pthread_mutex_lock(&mutex);
        if (tickets <= 0)
        {
            pthread_mutex_unlock(&mutex);
            std::cout << "票已售罄" << std::endl;
            break;
        }
        tickets--;
        std::cout << "窗口id:" << window_id
            << "获得了一张票。 当前余量:"
            << tickets << std::endl;

        pthread_mutex_unlock(&mutex);
        sleep(1);
    }

    return nullptr;
}

int main()
{
    std::vector<pthread_t> threads(4);

    int window_ids[4] = { 1, 2, 3, 4 };

    int ret = pthread_mutex_init(&mutex, nullptr);

    if (ret != 0)
    {
        std::cerr << "互斥锁初始化失败，错误码：" << ret << std::endl;
        return 1;
    }

    int created = 0;

    for (int i = 0; i < 4; i++)
    {
        ret = pthread_create(
            &threads[i],
            nullptr,
            SellTicket,
            &window_ids[i]
        );

        if (ret != 0)
        {
            std::cerr << "线程创建失败，错误码：" << ret << std::endl;
            break;
        }

        created++;
    }

    for (int i = 0; i < created; i++)
    {
        ret = pthread_join(threads[i], nullptr);

        if (ret != 0)
        {
            std::cerr << "pthread_join失败，错误码：" << ret << std::endl;
        }
    }

    ret = pthread_mutex_destroy(&mutex);

    if (ret != 0)
    {
        std::cerr << "互斥锁销毁失败，错误码：" << ret << std::endl;
    }

    std::cout << "最终剩余票数：" << tickets << std::endl;

    return created == 4 ? 0 : 1;
}
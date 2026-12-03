
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include <odb/mysql/database.hxx>
#include <odb/transaction.hxx>

std::string get_env(const char* key) {
    const char* value = std::getenv(key);
    if (!value || !*value) {
        throw std::runtime_error(
            std::string("Missing environment variable: ") + key
        );
    }
    return value;
}

int main() {
    try {
        // 1. 创建最多两个连接的连接池
        std::unique_ptr<odb::mysql::connection_factory> pool(
            new odb::mysql::connection_pool_factory(2, 0, true)
        );

        odb::mysql::database db(
            get_env("ODB_DB_USER"),
            get_env("ODB_DB_PASS"),
            get_env("ODB_DB_NAME"),
            get_env("ODB_DB_HOST"),
            3306, nullptr, "utf8mb4", 0,
            std::move(pool)
        );

        std::mutex mtx;
        std::mutex cout_mtx;
        std::condition_variable cv;

        int acquired = 0;
        bool release = false;
        bool waiter_started = false;
        bool failed = false;

        auto log = [&](const std::string& msg) {
            std::lock_guard<std::mutex> lock(cout_mtx);
            std::cout << msg << std::endl;
        };

        // 2. 前两个线程占用连接
        auto holder = [&](int id) {
            try {
                odb::transaction tx(db.begin());

                log("Thread " + std::to_string(id)
                    + " acquired connection");

                {
                    std::lock_guard<std::mutex> lock(mtx);
                    ++acquired;
                }
                cv.notify_all();

                // 等待主线程允许释放
                {
                    std::unique_lock<std::mutex> lock(mtx);
                    cv.wait(lock, [&] { return release; });
                }

                tx.commit();

                log("Thread " + std::to_string(id)
                    + " released connection");

            } catch (const std::exception& e) {
                log("Holder error: " + std::string(e.what()));
                {
                    std::lock_guard<std::mutex> lock(mtx);
                    failed = true;
                }
                cv.notify_all();
            }
        };

        std::thread t1(holder, 1);
        std::thread t2(holder, 2);

        // 确保两个连接均被占用
        {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [&] {
                return acquired == 2 || failed;
            });
        }

        if (failed) {
            {
                std::lock_guard<std::mutex> lock(mtx);
                release = true;
            }
            cv.notify_all();
            t1.join();
            t2.join();
            return 1;
        }

        // 3. 启动第三个线程申请连接
        std::thread t3([&] {
            try {
                {
                    std::lock_guard<std::mutex> lock(mtx);
                    waiter_started = true;
                }
                cv.notify_all();

                log("Thread 3 requesting connection...");

                auto start = std::chrono::steady_clock::now();

                // 这里预计发生等待
                odb::transaction tx(db.begin());

                auto end = std::chrono::steady_clock::now();

                auto ms = std::chrono::duration_cast<
                    std::chrono::milliseconds
                >(end - start).count();

                log("Thread 3 acquired connection, waited "
                    + std::to_string(ms) + " ms");

                tx.commit();

            } catch (const std::exception& e) {
                log("Thread 3 error: " + std::string(e.what()));
                {
                    std::lock_guard<std::mutex> lock(mtx);
                    failed = true;
                }
                cv.notify_all();
            }
        });

        {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [&] {
                return waiter_started;
            });
        }

        // 4. 保持两个连接被占用约 1.2 秒
        std::this_thread::sleep_for(
            std::chrono::milliseconds(1200)
        );

        {
            std::lock_guard<std::mutex> lock(mtx);
            release = true;
        }
        cv.notify_all();

        // 5. 等待所有线程结束
        t1.join();
        t2.join();
        t3.join();

        log("All threads finished");
        return failed ? 1 : 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}

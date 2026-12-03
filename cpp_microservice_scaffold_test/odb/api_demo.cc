#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

#include <odb/mysql/database.hxx>
#include <odb/transaction.hxx>
#include <odb/query.hxx>
#include <odb/result.hxx>
#include <odb/tracer.hxx>
#include "student.hxx"
#include "student-odb.hxx"

// 从环境变量获取数据库连接参数
std::string get_env(const char* key)
{
    const char* value = std::getenv(key);

    if (!value || !*value) {
        throw std::runtime_error(
            std::string("Missing environment variable: ") + key
        );
    }

    return value;
}

int main()
{
    try {
        odb::mysql::database db(
            get_env("ODB_DB_USER"),
            get_env("ODB_DB_PASS"),
            get_env("ODB_DB_NAME"),
            get_env("ODB_DB_HOST"),
            3306,
            nullptr,
            "utf8mb4"
        );

        using Query = odb::query<Student>;
        using Result = odb::result<Student>;

        Student stu1("ODB_Test_A", 20);
        Student stu2("ODB_Test_B", 16);

        unsigned long test_id = 0;

        // =========================
        // 实验一：开启事务
        // =========================
        {
            odb::transaction tx(db.begin());

            // 使用 ODB 已经提供的 SQL 追踪器
            tx.tracer(odb::stderr_tracer);

            db.persist(stu1);
            db.persist(stu2);

            test_id = stu1.id();

            std::cout << "Inserted IDs: "
                      << stu1.id() << ", "
                      << stu2.id() << std::endl;

            // =========================
            // 实验二：条件查询
            // =========================
            Result result = db.query<Student>(
                Query::age >= 18
            );

            std::cout << "Adult students:" << std::endl;

            for (const Student& stu : result) {
                std::cout << stu.id() << " "
                          << stu.name() << " "
                          << stu.age() << std::endl;
            }

            // =========================
            // 实验三：query_one()
            // =========================
            auto one = db.query_one<Student>(
                Query::id == test_id
            );

            if (one) {
                std::cout << "Found: "
                          << one->name()
                          << std::endl;
            }

            // =========================
            // 实验四：回滚事务
            // =========================
            tx.rollback();

            std::cout << "Transaction rolled back"
                      << std::endl;
        }

        // =========================
        // 实验五：验证数据不存在
        // =========================
        {
            odb::transaction tx(db.begin());

            auto stu = db.find<Student>(test_id);

            if (!stu) {
                std::cout << "Rollback verified: "
                          << test_id
                          << " does not exist"
                          << std::endl;
            } else {
                std::cout << "Rollback check failed"
                          << std::endl;
            }

            tx.commit();
        }

    } catch (const std::exception& e) {
        std::cerr << "Error: "
                  << e.what() << std::endl;
        return 1;
    }

    return 0;
}
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

#include <odb/mysql/database.hxx>
#include <odb/transaction.hxx>
#include <odb/exceptions.hxx>

#include "student.hxx"
#include "student-odb.hxx"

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
        odb::mysql::database db(
            get_env("ODB_DB_USER"),
            get_env("ODB_DB_PASS"),
            get_env("ODB_DB_NAME"),
            get_env("ODB_DB_HOST"),
            3306,
            nullptr,
            "utf8mb4"
        );

        // 使用正常自增主键不会生成的 0 进行测试
        const unsigned long missing_id = 0;

        // 实验一：find() 查询不存在的对象
        {
            odb::transaction tx(db.begin());

            auto stu = db.find<Student>(missing_id);

            if (!stu) {
                std::cout << "find: not found\n";
            }

            tx.commit();
        }

        // 实验二：load() 查询不存在的对象
        try {
            odb::transaction tx(db.begin());

            auto stu = db.load<Student>(missing_id);

            std::cout << stu->name() << '\n';

            tx.commit();
        }
        catch (const odb::object_not_persistent& e) {
            std::cout
                << "load: object_not_persistent caught\n"
                << "detail: " << e.what() << '\n';
        }

        std::cout << "Exception demo finished\n";
    }
    catch (const odb::recoverable& e) {
        std::cerr << "Recoverable database error: "
                  << e.what() << '\n';
        return 1;
    }
    catch (const odb::exception& e) {
        std::cerr << "ODB error: "
                  << e.what() << '\n';
        return 1;
    }
    catch (const std::exception& e) {
        std::cerr << "Standard C++ error: "
                  << e.what() << '\n';
        return 1;
    }

    return 0;
}
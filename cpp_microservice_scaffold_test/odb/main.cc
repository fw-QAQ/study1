#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include <odb/mysql/database.hxx>
#include <odb/transaction.hxx>
#include <odb/query.hxx>
#include <odb/result.hxx>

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

        Student stu("张三", 20);

        // 1. INSERT
        {
            odb::transaction tx(db.begin());

            db.persist(stu);

            tx.commit();
        }

        std::cout << "Inserted id: "
                  << stu.id() << std::endl;

        // 2. SELECT
        {
            odb::transaction tx(db.begin());

            using Query = odb::query<Student>;

        auto result = db.query<Student>(
        Query::age >= 18
         );

            for (const Student& s : result) {
                std::cout << s.id() << " "
                          << s.name() << " "
                          << s.age() << std::endl;
            }

            tx.commit();
        }

        // 3. UPDATE
        {
            odb::transaction tx(db.begin());

            stu.set_age(21);

            db.update(stu);

            tx.commit();
        }

        // 4. DELETE
        {
            odb::transaction tx(db.begin());

            db.erase<Student>(stu.id());

            tx.commit();
        }

        std::cout << "CRUD finished" << std::endl;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
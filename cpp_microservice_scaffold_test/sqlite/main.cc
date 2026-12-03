#include <iostream>
#include <string>
#include <memory>
#include <stdexcept>
#include <sqlite3.h>

// ========== 1. 学生信息结构体 ==========

struct StudentInfo {

    StudentInfo(
        const std::string& name,
        const std::string& gender,
        int age,
        double gap
    )
        : name(name)
        , gender(gender)
        , age(age)
        , gap(gap)
    {}

    std::string name;
    std::string gender;
    int age;

    // 保留原文中的字段名称
    double gap;
};


// ========== 2. 学生数据库管理类 ==========

class StudentDB {
public:

    // 构造函数：打开数据库并初始化表
    explicit StudentDB(const std::string& dbName)
    {
        int rc = sqlite3_open(
            dbName.c_str(),
            &_db
        );

        if (rc != SQLITE_OK) {

            std::string error = sqlite3_errmsg(_db);

            sqlite3_close(_db);
            _db = nullptr;

            throw std::runtime_error(error);
        }

        // 初始化数据库表
        if (!initDataBase()) {

            sqlite3_close(_db);
            _db = nullptr;

            throw std::runtime_error(
                "Failed to initialize database"
            );
        }
    }


    // 析构函数：关闭数据库
    ~StudentDB()
    {
        if (_db) {
            sqlite3_close(_db);
        }
    }


    // 禁止拷贝，避免多个对象重复关闭同一个数据库
    StudentDB(const StudentDB&) = delete;

    StudentDB& operator=(const StudentDB&) = delete;


    // ========== 3. 插入学生信息 ==========

    bool insertStudentInfo(const StudentInfo& info)
    {
        const std::string sql =
            "INSERT INTO student(name, gender, age, gap) "
            "VALUES (?, ?, ?, ?);";

        // 预编译 SQL
        auto stmt = prepare(sql);

        if (!stmt) {
            return false;
        }

        // 绑定 SQL 参数
        if (!bindStudentInfo(stmt.get(), info)) {
            return false;
        }

        // 执行 INSERT
        return executeStatement(stmt.get());
    }


    // ========== 4. 查询全部学生 ==========

    bool queryAllStudentInfo()
    {
        const std::string sql =
            "SELECT name, gender, age, gap "
            "FROM student ORDER BY id;";

        auto stmt = prepare(sql);

        if (!stmt) {
            return false;
        }

        std::cout
            << "\n========== Student Table ==========\n";

        int rc;

        // 每次 step 获取一行查询结果
        while (
            (rc = sqlite3_step(stmt.get()))
            == SQLITE_ROW
        ) {
            std::string name =
                readText(stmt.get(), 0);

            std::string gender =
                readText(stmt.get(), 1);

            int age = sqlite3_column_int(
                stmt.get(), 2
            );

            double gap = sqlite3_column_double(
                stmt.get(), 3
            );

            std::cout
                << "name: " << name
                << ", gender: " << gender
                << ", age: " << age
                << ", gap: " << gap
                << '\n';
        }

        // 判断查询是否正常结束
        if (rc != SQLITE_DONE) {
            printError("Query failed");
            return false;
        }

        return true;
    }


    // ========== 5. 更新学生信息 ==========

    bool updateStudentInfo(
        const std::string& name,
        const StudentInfo& info
    ) {
        const std::string sql =
            "UPDATE student "
            "SET name = ?, gender = ?, age = ?, gap = ? "
            "WHERE name = ?;";

        auto stmt = prepare(sql);

        if (!stmt) {
            return false;
        }

        // 绑定前四个参数
        if (!bindStudentInfo(stmt.get(), info)) {
            return false;
        }

        // 第五个参数是 WHERE 条件中的学生名称
        int rc = sqlite3_bind_text(
            stmt.get(),
            5,
            name.c_str(),
            -1,
            SQLITE_TRANSIENT
        );

        if (rc != SQLITE_OK) {
            printError("Bind name failed");
            return false;
        }

        return executeStatement(stmt.get());
    }


    // ========== 6. 删除学生信息 ==========

    bool deleteStudentInfo(
        const std::string& name
    ) {
        const std::string sql =
            "DELETE FROM student WHERE name = ?;";

        auto stmt = prepare(sql);

        if (!stmt) {
            return false;
        }

        // 绑定待删除的学生名称
        int rc = sqlite3_bind_text(
            stmt.get(),
            1,
            name.c_str(),
            -1,
            SQLITE_TRANSIENT
        );

        if (rc != SQLITE_OK) {
            printError("Bind name failed");
            return false;
        }

        return executeStatement(stmt.get());
    }


private:

    // ========== 7. 初始化数据库表 ==========

    bool initDataBase()
    {
        const std::string sql =
            "CREATE TABLE IF NOT EXISTS student ("
            "id INTEGER PRIMARY KEY, "
            "name TEXT NOT NULL, "
            "gender TEXT NOT NULL, "
            "age INTEGER NOT NULL, "
            "gap REAL NOT NULL"
            ");";

        char* errMsg = nullptr;

        int rc = sqlite3_exec(
            _db,
            sql.c_str(),
            nullptr,
            nullptr,
            &errMsg
        );

        if (rc != SQLITE_OK) {

            std::cerr
                << "Create table failed: "
                << (errMsg ? errMsg : sqlite3_errmsg(_db))
                << std::endl;

            sqlite3_free(errMsg);

            return false;
        }

        return true;
    }


    // ========== 8. RAII 管理预编译语句 ==========

    // 使用 sqlite3_finalize 作为自定义删除器
    using StatementPtr = std::unique_ptr<
        sqlite3_stmt,
        decltype(&sqlite3_finalize)
    >;


    // 统一预编译 SQL 语句
    StatementPtr prepare(const std::string& sql)
    {
        sqlite3_stmt* stmt = nullptr;

        int rc = sqlite3_prepare_v2(
            _db,
            sql.c_str(),
            -1,
            &stmt,
            nullptr
        );

        // 由智能指针接管语句对象
        StatementPtr result(
            stmt,
            &sqlite3_finalize
        );

        if (rc != SQLITE_OK) {

            printError("Prepare SQL failed");

            return StatementPtr(
                nullptr,
                &sqlite3_finalize
            );
        }

        return result;
    }


    // ========== 9. 统一绑定学生数据 ==========

    bool bindStudentInfo(
        sqlite3_stmt* stmt,
        const StudentInfo& info
    ) {
        if (
            sqlite3_bind_text(
                stmt, 1, info.name.c_str(),
                -1, SQLITE_TRANSIENT
            ) != SQLITE_OK ||

            sqlite3_bind_text(
                stmt, 2, info.gender.c_str(),
                -1, SQLITE_TRANSIENT
            ) != SQLITE_OK ||

            sqlite3_bind_int(
                stmt, 3, info.age
            ) != SQLITE_OK ||

            sqlite3_bind_double(
                stmt, 4, info.gap
            ) != SQLITE_OK
        ) {
            printError("Bind student info failed");

            return false;
        }

        return true;
    }


    // ========== 10. 执行非查询 SQL ==========

    bool executeStatement(sqlite3_stmt* stmt)
    {
        if (sqlite3_step(stmt) != SQLITE_DONE) {

            printError("Execute SQL failed");

            return false;
        }

        return true;
    }


    // ========== 11. 安全读取文本列 ==========

    static std::string readText(
        sqlite3_stmt* stmt,
        int column
    ) {
        const unsigned char* text =
            sqlite3_column_text(stmt, column);

        if (!text) {
            return "";
        }

        return reinterpret_cast<const char*>(text);
    }


    // ========== 12. 统一输出错误信息 ==========

    void printError(const std::string& message)
    {
        std::cerr
            << message
            << ": "
            << sqlite3_errmsg(_db)
            << std::endl;
    }


private:

    sqlite3* _db = nullptr;
};


// ========== 13. 测试程序 ==========

int main()
{
    try {

        StudentDB db("student_demo.db");

        StudentInfo info1("张三", "男", 18, 3.5);
        StudentInfo info2("李四", "男", 19, 3.8);
        StudentInfo info3("王五", "男", 20, 2.9);
        StudentInfo info4("赵六", "女", 21, 3.0);


        // 插入四名学生
        if (!db.insertStudentInfo(info1) ||
            !db.insertStudentInfo(info2) ||
            !db.insertStudentInfo(info3) ||
            !db.insertStudentInfo(info4)) {

            return 1;
        }

        std::cout << "Insert students success\n";

        if (!db.queryAllStudentInfo()) {
            return 1;
        }


        // 将张三的年龄修改为20岁
        info1.age = 20;

        if (!db.updateStudentInfo("张三", info1)) {
            return 1;
        }

        std::cout << "\nUpdate student success\n";

        if (!db.queryAllStudentInfo()) {
            return 1;
        }


        // 删除张三
        if (!db.deleteStudentInfo("张三")) {
            return 1;
        }

        std::cout << "\nDelete student success\n";

        if (!db.queryAllStudentInfo()) {
            return 1;
        }


        std::cout << "\nAll SQLite operations passed!\n";

    } catch (const std::exception& e) {

        std::cerr << e.what() << std::endl;

        return 1;
    }

    return 0;
}
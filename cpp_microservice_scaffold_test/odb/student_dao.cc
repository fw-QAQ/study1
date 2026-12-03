#include "student_dao.hxx"

#include <odb/transaction.hxx>
#include <odb/query.hxx>
#include <odb/result.hxx>

#include "student-odb.hxx"

unsigned long StudentDao::insert(Student& stu) {
    // TODO:
    // 1. 开启事务
    // 2. 调用 persist()
    // 3. 提交事务
    // 4. 返回学生 ID
    return 0;
}

std::vector<Student> StudentDao::select(unsigned int min_age) {
    std::vector<Student> students;

    // TODO:
    // 1. 开启事务
    // 2. 使用 odb::query<Student> 构造条件
    // 3. 获取结果集
    // 4. 遍历结果并保存到 students
    // 5. 提交事务

    return students;
}

void StudentDao::update(const Student& stu) {
    // TODO:
    // 1. 开启事务
    // 2. 调用 update()
    // 3. 提交事务
}

void StudentDao::remove(unsigned long id) {
    // TODO:
    // 1. 开启事务
    // 2. 根据主键删除学生
    // 3. 提交事务
}
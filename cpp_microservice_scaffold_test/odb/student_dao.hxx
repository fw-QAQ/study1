#pragma once

#include <vector>
#include <odb/database.hxx>

#include "student.hxx"

class StudentDao {
public:
    explicit StudentDao(odb::database& db)
        : db_(db) {}

    // 插入学生并返回自动生成的主键
    unsigned long insert(Student& stu);

    // 查询年龄不小于 min_age 的学生
    std::vector<Student> select(unsigned int min_age);

    // 更新学生
    void update(const Student& stu);

    // 按照主键删除学生
    void remove(unsigned long id);

private:
    odb::database& db_;
};

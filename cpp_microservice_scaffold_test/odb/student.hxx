#pragma once

#include <string>
#include <odb/core.hxx>

// 声明这是一个持久化类
#pragma db object table("student")
class Student
{
public:
    Student(const std::string& name, unsigned short age)
        : id_(0), name_(name), age_(age)
    {
    }

    unsigned long long id() const
    {
        return id_;
    }

    const std::string& name() const
    {
        return name_;
    }

    unsigned short age() const
    {
        return age_;
    }
    void set_age(unsigned int age) {
        age_ = age;
    }   
private:
    // 允许 ODB 访问私有成员
    friend class odb::access;

    // 供 ODB 加载数据库对象时使用
    Student() : id_(0), age_(0)
    {
    }

    // 主键，由数据库自动生成
    #pragma db id auto
    unsigned long long id_;

    std::string name_;

    unsigned short age_;
};
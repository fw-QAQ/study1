#pragma once

#include <string>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <odb/core.hxx>

using ptime = boost::posix_time::ptime;

#pragma db object
class Person
{
public:
    Person(const std::string& name,
           unsigned short age,
           const ptime& update)
        : _id(0),
          _age(age),
          _name(name),
          _update(update)
    {
    }

    unsigned long id() const
    {
        return _id;
    }

    void age(unsigned short val)
    {
        _age = val;
    }

    unsigned short age() const
    {
        return _age;
    }

    void name(const std::string& val)
    {
        _name = val;
    }

    const std::string& name() const
    {
        return _name;
    }

    void update(const ptime& val)
    {
        _update = val;
    }

    std::string update() const
    {
        return boost::posix_time::to_simple_string(_update);
    }

private:
    friend class odb::access;

    Person() : _id(0), _age(0)
    {
    }

    #pragma db id auto
    unsigned long _id;

    unsigned short _age;
    std::string _name;

    #pragma db type("TIMESTAMP") not_null
    ptime _update;
};
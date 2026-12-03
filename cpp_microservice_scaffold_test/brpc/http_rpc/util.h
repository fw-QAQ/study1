#pragma once

#include <jsoncpp/json/json.h>

#include <iostream>
#include <memory>
#include <sstream>
#include <string>

class JU {
public:
    static std::string serialize(const Json::Value& val)
    {
        Json::StreamWriterBuilder swb;

        swb.settings_["commentStyle"] = "None";
        swb.settings_["indentation"] = "";

        std::unique_ptr<Json::StreamWriter> psw(
            swb.newStreamWriter()
        );

        std::stringstream ss;

        if (psw->write(val, &ss) != 0)
        {
            std::cerr << "JSON serialize failed!"
                      << std::endl;
            return "";
        }

        return ss.str();
    }
};
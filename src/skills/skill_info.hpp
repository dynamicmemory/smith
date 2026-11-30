#pragma once 

#include <string>
#include <filesystem> 

struct SkillInfo {
    std::string name;
    std::string description;
    std::filesystem::path path;
};

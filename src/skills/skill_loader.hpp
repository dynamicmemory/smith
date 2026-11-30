#pragma once 

#include "skill_info.hpp"

#include <optional>
#include <vector>
#include <string>
#include <filesystem>

std::optional<SkillInfo> load_skill(const std::filesystem::path &skill_dir);
std::vector<SkillInfo> discover_skills(const std::filesystem::path &skills_path);

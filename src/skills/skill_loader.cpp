#include "skill_loader.hpp"

#include <map>
#include <fstream>
#include <regex>
#include <algorithm>

namespace {

std::map<std::string, std::string> parse_frontmatter(const std::string &content) {
 std::regex pattern(R"(^---[ \t]*\r?\n([\s\S]*?)\r?\n---)",
                   std::regex::ECMAScript);   std::map<std::string, std::string> result;
    std::smatch match;

    if (!std::regex_search(content, match, pattern))
        return result;

    std::istringstream stream(match[1].str());
    std::string line;

    while (std::getline(stream, line)) {
        auto separate = line.find(':');

        if (separate == std::string::npos)
            continue;

        std::string key = line.substr(0, separate);
        std::string value = line.substr(separate + 1);

        auto trim = [](std::string &text) {
            const auto first = text.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) {
                text.clear();
                return;
            }

            const auto last = text.find_last_not_of("\t\r\n");
            text = text.substr(first, last - first + 1 );
        };

        trim(key);
        trim(value);

        if (value.size() >= 2 && ((value.front() == '"' && value.back() == '"') ||
                    (value.front() == '\'' && value.back() == '\''))) {
            value = value.substr(1, value.size() - 2);
        }

        result[key] = value;
    }

    return result;
}

}

std::optional<SkillInfo> load_skill(const std::filesystem::path &skill_dir) {
    const auto skill_file = skill_dir / "SKILL.md";

    if (!std::filesystem::exists(skill_file))
        return std::nullopt;

    std::ifstream file(skill_file);
    if (!file) 
        return std::nullopt;

    std::string content{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};

    auto metadata = parse_frontmatter(content);

    if (!metadata.contains("name") || !metadata.contains("description") || metadata["name"].empty() || 
            metadata["description"].empty()) 
        return std::nullopt;

    return SkillInfo{ metadata["name"], metadata["description"], skill_dir}; 
}

std::vector<SkillInfo> discover_skills(const std::filesystem::path &skills_path) {
    std::vector<SkillInfo> skills;

    if (!std::filesystem::exists(skills_path) ||
            !std::filesystem::is_directory(skills_path)) 
        return skills;

    for (const auto &entry :std::filesystem::directory_iterator(skills_path)) {
        if (!entry.is_directory()) continue;

        auto skill = load_skill(entry.path());
        if (skill)
            skills.push_back(std::move(*skill));

    }
    std::sort(skills.begin(), skills.end(), [](const SkillInfo &a, const SkillInfo &b) {
            return a.name < b.name;
        }
    );

    return skills;
}

#include "core/Skill.h"

#include <cctype>
#include <unordered_map>

namespace cm {

std::string toString(Importance importance)
{
    switch (importance) {
    case Importance::Optional:  return "Nice to have";
    case Importance::Important: return "Important";
    case Importance::Critical:  return "Critical";
    }
    return "Important";
}

Importance importanceFromInt(int value)
{
    if (value <= 1) return Importance::Optional;
    if (value >= 3) return Importance::Critical;
    return Importance::Important;
}

std::string Skill::tidy(const std::string& raw)
{
    std::string out;
    out.reserve(raw.size());
    bool pendingSpace = false;
    for (unsigned char ch : raw) {
        if (std::isspace(ch)) {
            pendingSpace = !out.empty();
            continue;
        }
        if (pendingSpace) {
            out.push_back(' ');
            pendingSpace = false;
        }
        out.push_back(static_cast<char>(ch));
    }
    return out;
}

std::string Skill::normalize(const std::string& raw)
{
    std::string key = tidy(raw);
    for (char& ch : key)
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));

    // Common spellings that refer to the same skill.
    static const std::unordered_map<std::string, std::string> aliases = {
        {"cpp", "c++"},            {"c plus plus", "c++"},
        {"js", "javascript"},      {"ts", "typescript"},
        {"py", "python"},          {"golang", "go"},
        {"reactjs", "react"},      {"react.js", "react"},
        {"node", "node.js"},       {"nodejs", "node.js"},
        {"postgres", "postgresql"},{"k8s", "kubernetes"},
        {"powerbi", "power bi"},   {"ms excel", "excel"},
        {"microsoft excel", "excel"}, {"ml", "machine learning"},
        {"rest", "rest apis"},     {"rest api", "rest apis"},
        {"restful apis", "rest apis"}, {"oop", "object-oriented programming"},
        {"object oriented programming", "object-oriented programming"},
        {"amazon web services", "aws"}, {"qt6", "qt"}, {"qt 6", "qt"},
    };
    const auto it = aliases.find(key);
    return it != aliases.end() ? it->second : key;
}

Skill::Skill(const std::string& name)
    : m_name(tidy(name))
    , m_key(normalize(name))
{
}

RequiredSkill::RequiredSkill(const std::string& name, Importance importance)
    : Skill(name)
    , m_importance(importance)
{
}

std::ostream& operator<<(std::ostream& os, const Skill& skill)
{
    return os << skill.name();
}

std::ostream& operator<<(std::ostream& os, const RequiredSkill& skill)
{
    return os << skill.name() << " (" << toString(skill.importance()) << ')';
}

} // namespace cm

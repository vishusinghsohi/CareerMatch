#pragma once

#include <ostream>
#include <string>

namespace cm {

// How much a job cares about a skill. The numeric value is the weight
// used by the weighted matching strategy.
enum class Importance {
    Optional  = 1,
    Important = 2,
    Critical  = 3
};

std::string toString(Importance importance);
Importance importanceFromInt(int value);

// A named skill. Two skills are equal when their normalised keys match,
// so "C++", " c++ " and "cpp" are treated as the same skill.
class Skill {
public:
    Skill() = default;
    explicit Skill(const std::string& name);
    virtual ~Skill() = default;

    const std::string& name() const noexcept { return m_name; }  // as typed (tidied)
    const std::string& key() const noexcept { return m_key; }    // normalised for matching
    bool empty() const noexcept { return m_key.empty(); }

    // Trim, collapse inner whitespace, lowercase and resolve common aliases.
    static std::string normalize(const std::string& raw);
    // Trim and collapse whitespace, keeping the original casing.
    static std::string tidy(const std::string& raw);

    bool operator==(const Skill& other) const noexcept { return m_key == other.m_key; }
    bool operator!=(const Skill& other) const noexcept { return !(*this == other); }
    bool operator<(const Skill& other) const noexcept { return m_key < other.m_key; }

private:
    std::string m_name;
    std::string m_key;
};

// A skill required by a job, together with how important it is.
class RequiredSkill : public Skill {
public:
    RequiredSkill() = default;
    RequiredSkill(const std::string& name, Importance importance);

    Importance importance() const noexcept { return m_importance; }
    void setImportance(Importance importance) noexcept { m_importance = importance; }
    int weight() const noexcept { return static_cast<int>(m_importance); }
    bool isCritical() const noexcept { return m_importance == Importance::Critical; }

private:
    Importance m_importance = Importance::Important;
};

std::ostream& operator<<(std::ostream& os, const Skill& skill);
std::ostream& operator<<(std::ostream& os, const RequiredSkill& skill);

} // namespace cm

#pragma once

#include "core/Education.h"
#include "core/Entity.h"
#include "core/Skill.h"

#include <set>
#include <string>

namespace cm {

class Candidate : public Entity {
public:
    Candidate() = default;
    Candidate(std::string name, double yearsExperience, Education education);

    const std::string& name() const noexcept { return m_name; }
    void setName(const std::string& name) { m_name = Skill::tidy(name); }

    const std::string& email() const noexcept { return m_email; }
    void setEmail(const std::string& email) { m_email = Skill::tidy(email); }

    const std::string& headline() const noexcept { return m_headline; }
    void setHeadline(const std::string& headline) { m_headline = Skill::tidy(headline); }

    double yearsExperience() const noexcept { return m_years; }
    void setYearsExperience(double years) noexcept { m_years = years < 0.0 ? 0.0 : years; }

    Education education() const noexcept { return m_education; }
    void setEducation(Education education) noexcept { m_education = education; }

    // Returns false if the skill is empty or already present.
    bool addSkill(const Skill& skill);
    bool removeSkill(const std::string& name);
    bool hasSkill(const Skill& skill) const;
    void clearSkills() noexcept { m_skills.clear(); }
    const std::set<Skill>& skills() const noexcept { return m_skills; }

    std::string displayName() const override;
    std::string summary() const override;
    bool isValid(std::string* error = nullptr) const override;

private:
    std::string m_name;
    std::string m_email;
    std::string m_headline;
    double m_years = 0.0;
    Education m_education = Education::None;
    std::set<Skill> m_skills;   // ordered + unique by normalised key
};

} // namespace cm

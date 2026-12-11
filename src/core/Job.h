#pragma once

#include "core/Education.h"
#include "core/Entity.h"
#include "core/Skill.h"

#include <string>
#include <vector>

namespace cm {

class Job : public Entity {
public:
    Job() = default;
    Job(std::string title, std::string company);

    const std::string& title() const noexcept { return m_title; }
    void setTitle(const std::string& v) { m_title = Skill::tidy(v); }

    const std::string& company() const noexcept { return m_company; }
    void setCompany(const std::string& v) { m_company = Skill::tidy(v); }

    const std::string& location() const noexcept { return m_location; }
    void setLocation(const std::string& v) { m_location = Skill::tidy(v); }

    const std::string& description() const noexcept { return m_description; }
    void setDescription(const std::string& v) { m_description = v; }

    double minYears() const noexcept { return m_minYears; }
    void setMinYears(double years) noexcept { m_minYears = years < 0.0 ? 0.0 : years; }

    Education minEducation() const noexcept { return m_minEducation; }
    void setMinEducation(Education e) noexcept { m_minEducation = e; }

    // Adds a requirement, or updates its importance if the skill is already
    // listed. Returns true if a new requirement was added.
    bool addRequirement(const RequiredSkill& skill);
    bool removeRequirement(const std::string& name);
    void clearRequirements() noexcept { m_requirements.clear(); }
    const std::vector<RequiredSkill>& requirements() const noexcept { return m_requirements; }
    int totalWeight() const noexcept;

    std::string displayName() const override;
    std::string summary() const override;
    bool isValid(std::string* error = nullptr) const override;

private:
    std::string m_title;
    std::string m_company;
    std::string m_location;
    std::string m_description;
    double m_minYears = 0.0;
    Education m_minEducation = Education::None;
    std::vector<RequiredSkill> m_requirements;  // keeps the order entered
};

} // namespace cm

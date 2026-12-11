#include "core/Candidate.h"

#include <sstream>

namespace cm {

Candidate::Candidate(std::string name, double yearsExperience, Education education)
{
    setName(name);
    setYearsExperience(yearsExperience);
    setEducation(education);
}

bool Candidate::addSkill(const Skill& skill)
{
    if (skill.empty())
        return false;
    return m_skills.insert(skill).second;
}

bool Candidate::removeSkill(const std::string& name)
{
    return m_skills.erase(Skill(name)) > 0;
}

bool Candidate::hasSkill(const Skill& skill) const
{
    return m_skills.find(Skill(skill.name())) != m_skills.end();
}

std::string Candidate::displayName() const
{
    return m_name;
}

std::string Candidate::summary() const
{
    std::ostringstream os;
    os << m_name;
    if (!m_headline.empty())
        os << " - " << m_headline;
    os << " | " << m_years << " yrs | " << toString(m_education)
       << " | " << m_skills.size() << " skills";
    return os.str();
}

bool Candidate::isValid(std::string* error) const
{
    auto fail = [error](const char* msg) {
        if (error) *error = msg;
        return false;
    };
    if (m_name.empty())
        return fail("Please enter the candidate's name.");
    if (!m_email.empty()) {
        const auto at = m_email.find('@');
        if (at == std::string::npos || at == 0
            || m_email.find('.', at) == std::string::npos
            || m_email.back() == '.')
            return fail("Please enter a valid email address (or leave it blank).");
    }
    if (m_years > 60.0)
        return fail("Years of experience looks too high.");
    return true;
}

} // namespace cm

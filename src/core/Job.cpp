#include "core/Job.h"

#include <algorithm>
#include <numeric>
#include <sstream>

namespace cm {

Job::Job(std::string title, std::string company)
{
    setTitle(title);
    setCompany(company);
}

bool Job::addRequirement(const RequiredSkill& skill)
{
    if (skill.empty())
        return false;
    auto it = std::find(m_requirements.begin(), m_requirements.end(), skill);
    if (it != m_requirements.end()) {
        it->setImportance(skill.importance());
        return false;
    }
    m_requirements.push_back(skill);
    return true;
}

bool Job::removeRequirement(const std::string& name)
{
    const Skill target(name);
    const auto before = m_requirements.size();
    m_requirements.erase(
        std::remove_if(m_requirements.begin(), m_requirements.end(),
                       [&](const RequiredSkill& s) { return s == target; }),
        m_requirements.end());
    return m_requirements.size() != before;
}

int Job::totalWeight() const noexcept
{
    return std::accumulate(m_requirements.begin(), m_requirements.end(), 0,
                           [](int sum, const RequiredSkill& s) { return sum + s.weight(); });
}

std::string Job::displayName() const
{
    return m_company.empty() ? m_title : m_title + " - " + m_company;
}

std::string Job::summary() const
{
    std::ostringstream os;
    os << displayName();
    if (!m_location.empty())
        os << " (" << m_location << ')';
    os << " | " << m_minYears << "+ yrs | " << toString(m_minEducation)
       << " | " << m_requirements.size() << " required skills";
    return os.str();
}

bool Job::isValid(std::string* error) const
{
    auto fail = [error](const char* msg) {
        if (error) *error = msg;
        return false;
    };
    if (m_title.empty())
        return fail("Please enter a job title.");
    if (m_company.empty())
        return fail("Please enter the company name.");
    if (m_requirements.empty())
        return fail("Add at least one required skill so the job can be matched.");
    if (m_minYears > 60.0)
        return fail("Minimum experience looks too high.");
    return true;
}

} // namespace cm

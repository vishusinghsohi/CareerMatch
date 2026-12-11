#include "core/MatchResult.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace cm {

std::string formatYears(double years)
{
    std::ostringstream os;
    const double rounded = std::round(years * 10.0) / 10.0;
    if (std::fabs(rounded - std::round(rounded)) < 1e-9)
        os << static_cast<long long>(std::llround(rounded));
    else
        os << std::fixed << std::setprecision(1) << rounded;
    os << (std::fabs(rounded - 1.0) < 1e-9 ? " year" : " years");
    return os.str();
}

std::size_t MatchResult::missingCriticalCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(
        missing.begin(), missing.end(), [](const RequiredSkill& s) { return s.isCritical(); }));
}

std::vector<RequiredSkill> MatchResult::missingCritical() const
{
    std::vector<RequiredSkill> out;
    std::copy_if(missing.begin(), missing.end(), std::back_inserter(out),
                 [](const RequiredSkill& s) { return s.isCritical(); });
    return out;
}

std::string MatchResult::verdict() const
{
    if (overall >= 80.0) return "Strong match";
    if (overall >= 60.0) return "Good match";
    if (overall >= 40.0) return "Partial match";
    return "Low match";
}

std::vector<std::string> MatchResult::recommendations() const
{
    std::vector<std::string> out;

    for (const auto& s : missing) {
        switch (s.importance()) {
        case Importance::Critical:
            out.push_back("Prioritise learning " + s.name() + " - it is a critical requirement for this role.");
            break;
        case Importance::Important:
            out.push_back("Build experience with " + s.name() + " - it carries significant weight.");
            break;
        case Importance::Optional:
            out.push_back("Optional: " + s.name() + " would strengthen your application.");
            break;
        }
    }

    if (!experienceMet) {
        out.push_back("Gain about " + formatYears(requiredYears - candidateYears)
                      + " more relevant experience (internships, projects or contract work count).");
    }
    if (!educationMet) {
        out.push_back("The role asks for a " + toString(requiredEducation)
                      + "; highlight equivalent certifications or experience if you have them.");
    }
    if (out.empty())
        out.push_back("You meet every listed requirement - this role is a great fit to apply for.");
    return out;
}

bool MatchResult::operator<(const MatchResult& other) const noexcept
{
    if (std::fabs(overall - other.overall) > 1e-9)
        return overall < other.overall;
    return missingCriticalCount() > other.missingCriticalCount();
}

std::ostream& operator<<(std::ostream& os, const MatchResult& r)
{
    os << r.candidateName << " vs " << r.jobTitle;
    if (!r.company.empty())
        os << " @ " << r.company;
    os << ": " << std::fixed << std::setprecision(1) << r.overall << "% (" << r.verdict() << ")\n";
    os << "  Skills " << r.matched.size() << '/' << r.totalRequired() << " matched";
    if (!r.missing.empty()) {
        os << ", missing:";
        for (const auto& s : r.missing)
            os << ' ' << s;
    }
    os << "\n  Experience " << formatYears(r.candidateYears) << " of "
       << formatYears(r.requiredYears) << (r.experienceMet ? " (met)" : " (not met)");
    os << "\n  Education " << toString(r.candidateEducation)
       << (r.educationMet ? " (met)" : " (below requirement)") << '\n';
    return os;
}

} // namespace cm

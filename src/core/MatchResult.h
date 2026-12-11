#pragma once

#include "core/Education.h"
#include "core/Skill.h"

#include <ostream>
#include <string>
#include <vector>

namespace cm {

// Value object holding the complete, explainable outcome of one
// candidate-vs-job comparison.
struct MatchResult {
    int candidateId = 0;
    int jobId = 0;
    std::string candidateName;
    std::string jobTitle;
    std::string company;
    std::string strategyName;

    // Component scores in the range [0, 1].
    double skillScore = 0.0;
    double experienceScore = 0.0;
    double educationScore = 0.0;

    // Weights used to combine the components (sum to 1).
    double skillWeight = 0.0;
    double experienceWeight = 0.0;
    double educationWeight = 0.0;

    // Final compatibility in percent [0, 100], one decimal place.
    double overall = 0.0;

    std::vector<RequiredSkill> matched;   // sorted: most important first
    std::vector<RequiredSkill> missing;   // sorted: most important first
    std::vector<Skill> additional;        // candidate skills the job did not ask for

    double candidateYears = 0.0;
    double requiredYears = 0.0;
    bool experienceMet = true;

    Education candidateEducation = Education::None;
    Education requiredEducation = Education::None;
    bool educationMet = true;

    std::size_t totalRequired() const noexcept { return matched.size() + missing.size(); }
    std::size_t missingCriticalCount() const noexcept;
    std::vector<RequiredSkill> missingCritical() const;

    std::string verdict() const;
    std::vector<std::string> recommendations() const;

    // Ranking order: higher overall score first; ties are broken by
    // fewer missing critical skills.
    bool operator<(const MatchResult& other) const noexcept;
    bool operator>(const MatchResult& other) const noexcept { return other < *this; }
};

std::string formatYears(double years);
std::ostream& operator<<(std::ostream& os, const MatchResult& result);

} // namespace cm

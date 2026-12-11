#include "core/MatchStrategy.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace cm {

namespace {

double clamp01(double v)
{
    return std::max(0.0, std::min(1.0, v));
}

void sortByImportance(std::vector<RequiredSkill>& skills)
{
    std::stable_sort(skills.begin(), skills.end(),
                     [](const RequiredSkill& a, const RequiredSkill& b) { return a.weight() > b.weight(); });
}

} // namespace

IMatchStrategy::IMatchStrategy(ScoreWeights weights)
    : m_weights(weights)
{
    const double sum = m_weights.skills + m_weights.experience + m_weights.education;
    if (sum <= 0.0) {
        m_weights = ScoreWeights{};
    } else {
        m_weights.skills /= sum;
        m_weights.experience /= sum;
        m_weights.education /= sum;
    }
}

MatchResult IMatchStrategy::evaluate(const Candidate& candidate, const Job& job) const
{
    MatchResult r;
    r.candidateId = candidate.id();
    r.jobId = job.id();
    r.candidateName = candidate.name();
    r.jobTitle = job.title();
    r.company = job.company();
    r.strategyName = name();
    r.skillWeight = m_weights.skills;
    r.experienceWeight = m_weights.experience;
    r.educationWeight = m_weights.education;

    // --- Skills -----------------------------------------------------------
    const auto& required = job.requirements();
    for (const auto& req : required)
        (candidate.hasSkill(req) ? r.matched : r.missing).push_back(req);
    sortByImportance(r.matched);
    sortByImportance(r.missing);

    for (const auto& s : candidate.skills()) {
        const bool asked = std::any_of(required.begin(), required.end(),
                                       [&](const RequiredSkill& q) { return q == s; });
        if (!asked)
            r.additional.push_back(s);
    }

    r.skillScore = required.empty() ? 1.0 : clamp01(scoreSkills(r.matched, required));

    // --- Experience -------------------------------------------------------
    r.candidateYears = candidate.yearsExperience();
    r.requiredYears = job.minYears();
    r.experienceMet = r.candidateYears + 1e-9 >= r.requiredYears;
    r.experienceScore = r.requiredYears <= 0.0 ? 1.0 : clamp01(r.candidateYears / r.requiredYears);

    // --- Education --------------------------------------------------------
    r.candidateEducation = candidate.education();
    r.requiredEducation = job.minEducation();
    const int have = static_cast<int>(r.candidateEducation);
    const int need = static_cast<int>(r.requiredEducation);
    r.educationMet = have >= need;
    r.educationScore = need == 0 ? 1.0 : clamp01(static_cast<double>(have) / need);

    // --- Overall ----------------------------------------------------------
    const double combined = m_weights.skills * r.skillScore
                          + m_weights.experience * r.experienceScore
                          + m_weights.education * r.educationScore;
    r.overall = std::round(combined * 1000.0) / 10.0;
    return r;
}

// --- Weighted ---------------------------------------------------------------

std::string WeightedMatchStrategy::description() const
{
    return "Critical skills count 3x, important 2x, nice-to-have 1x.";
}

double WeightedMatchStrategy::scoreSkills(const std::vector<RequiredSkill>& matched,
                                          const std::vector<RequiredSkill>& required) const
{
    auto weightOf = [](int sum, const RequiredSkill& s) { return sum + s.weight(); };
    const int total = std::accumulate(required.begin(), required.end(), 0, weightOf);
    if (total == 0)
        return 1.0;
    const int got = std::accumulate(matched.begin(), matched.end(), 0, weightOf);
    return static_cast<double>(got) / total;
}

// --- Standard ---------------------------------------------------------------

std::string StandardMatchStrategy::description() const
{
    return "Every required skill counts equally.";
}

double StandardMatchStrategy::scoreSkills(const std::vector<RequiredSkill>& matched,
                                          const std::vector<RequiredSkill>& required) const
{
    if (required.empty())
        return 1.0;
    return static_cast<double>(matched.size()) / static_cast<double>(required.size());
}

// --- Factory ----------------------------------------------------------------

std::unique_ptr<IMatchStrategy> MatchStrategyFactory::create(StrategyType type)
{
    switch (type) {
    case StrategyType::Weighted: return std::make_unique<WeightedMatchStrategy>();
    case StrategyType::Standard: return std::make_unique<StandardMatchStrategy>();
    }
    return std::make_unique<WeightedMatchStrategy>();
}

std::vector<StrategyType> MatchStrategyFactory::available()
{
    return {StrategyType::Weighted, StrategyType::Standard};
}

std::string MatchStrategyFactory::label(StrategyType type)
{
    switch (type) {
    case StrategyType::Weighted: return "Weighted (critical skills count more)";
    case StrategyType::Standard: return "Standard (all skills equal)";
    }
    return "Weighted";
}

} // namespace cm

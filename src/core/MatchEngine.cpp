#include "core/MatchEngine.h"

#include <algorithm>

namespace cm {

MatchEngine::MatchEngine(std::unique_ptr<IMatchStrategy> strategy)
    : m_strategy(strategy ? std::move(strategy)
                          : MatchStrategyFactory::create(StrategyType::Weighted))
{
}

void MatchEngine::setStrategy(std::unique_ptr<IMatchStrategy> strategy)
{
    if (strategy)
        m_strategy = std::move(strategy);
}

MatchResult MatchEngine::match(const Candidate& candidate, const Job& job) const
{
    return m_strategy->evaluate(candidate, job);
}

std::vector<MatchResult> MatchEngine::rank(const Candidate& candidate,
                                           const std::vector<std::shared_ptr<Job>>& jobs) const
{
    std::vector<MatchResult> results;
    results.reserve(jobs.size());
    for (const auto& job : jobs) {
        if (job)
            results.push_back(match(candidate, *job));
    }
    std::stable_sort(results.begin(), results.end(),
                     [](const MatchResult& a, const MatchResult& b) {
                         if (a > b) return true;
                         if (b > a) return false;
                         return a.jobTitle < b.jobTitle;
                     });
    return results;
}

std::vector<MatchResult> MatchEngine::rankCandidates(const Job& job,
                                                     const std::vector<std::shared_ptr<Candidate>>& candidates) const
{
    std::vector<MatchResult> results;
    results.reserve(candidates.size());
    for (const auto& candidate : candidates) {
        if (candidate)
            results.push_back(match(*candidate, job));
    }
    std::stable_sort(results.begin(), results.end(),
                     [](const MatchResult& a, const MatchResult& b) {
                         if (a > b) return true;
                         if (b > a) return false;
                         return a.candidateName < b.candidateName;
                     });
    return results;
}

} // namespace cm

#pragma once

#include "core/MatchStrategy.h"

#include <memory>
#include <vector>

namespace cm {

// Context object of the Strategy pattern. Owns the active strategy and
// offers single matches and ranked results.
class MatchEngine {
public:
    explicit MatchEngine(std::unique_ptr<IMatchStrategy> strategy = nullptr);

    void setStrategy(std::unique_ptr<IMatchStrategy> strategy);
    const IMatchStrategy& strategy() const noexcept { return *m_strategy; }

    MatchResult match(const Candidate& candidate, const Job& job) const;

    // Evaluates the candidate against every job, best match first.
    std::vector<MatchResult> rank(const Candidate& candidate,
                                  const std::vector<std::shared_ptr<Job>>& jobs) const;

    // Recruiter view: evaluates every candidate against one job, best fit first.
    std::vector<MatchResult> rankCandidates(const Job& job,
                                            const std::vector<std::shared_ptr<Candidate>>& candidates) const;

private:
    std::unique_ptr<IMatchStrategy> m_strategy;
};

} // namespace cm

#pragma once

#include "core/Candidate.h"
#include "core/Job.h"
#include "core/MatchResult.h"

#include <memory>
#include <string>
#include <vector>

namespace cm {

// How the three score components are combined into one percentage.
struct ScoreWeights {
    double skills = 0.70;
    double experience = 0.20;
    double education = 0.10;
};

// Strategy pattern: the abstract base implements the full evaluation as a
// template method; concrete strategies only decide how skills are scored.
class IMatchStrategy {
public:
    explicit IMatchStrategy(ScoreWeights weights = {});
    virtual ~IMatchStrategy() = default;

    IMatchStrategy(const IMatchStrategy&) = delete;
    IMatchStrategy& operator=(const IMatchStrategy&) = delete;

    virtual std::string name() const = 0;
    virtual std::string description() const = 0;

    MatchResult evaluate(const Candidate& candidate, const Job& job) const;
    const ScoreWeights& weights() const noexcept { return m_weights; }

protected:
    // Fraction [0, 1] of the job's skill requirements satisfied.
    virtual double scoreSkills(const std::vector<RequiredSkill>& matched,
                               const std::vector<RequiredSkill>& required) const = 0;

private:
    ScoreWeights m_weights;
};

// Each skill counts according to its importance (critical = 3x optional).
class WeightedMatchStrategy final : public IMatchStrategy {
public:
    using IMatchStrategy::IMatchStrategy;
    std::string name() const override { return "Weighted"; }
    std::string description() const override;

protected:
    double scoreSkills(const std::vector<RequiredSkill>& matched,
                       const std::vector<RequiredSkill>& required) const override;
};

// Every required skill counts equally.
class StandardMatchStrategy final : public IMatchStrategy {
public:
    using IMatchStrategy::IMatchStrategy;
    std::string name() const override { return "Standard"; }
    std::string description() const override;

protected:
    double scoreSkills(const std::vector<RequiredSkill>& matched,
                       const std::vector<RequiredSkill>& required) const override;
};

enum class StrategyType { Weighted, Standard };

// Factory pattern: central place that knows how to build each strategy.
class MatchStrategyFactory {
public:
    static std::unique_ptr<IMatchStrategy> create(StrategyType type);
    static std::vector<StrategyType> available();
    static std::string label(StrategyType type);
};

} // namespace cm

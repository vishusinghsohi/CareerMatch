// Minimal, dependency-free unit tests for the CareerMatch core library.
#include "core/MatchEngine.h"

#include <cmath>
#include <iostream>
#include <memory>
#include <sstream>

namespace {

int g_failures = 0;
int g_checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::cerr << "FAIL " << __FILE__ << ':' << __LINE__ << "  " #cond "\n"; \
        }                                                                        \
    } while (0)

#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.05)

using namespace cm;

Job makeCppJob()
{
    Job job("C++ Developer", "Acme");
    job.setId(1);
    job.setMinYears(2);
    job.setMinEducation(Education::Bachelor);
    job.addRequirement(RequiredSkill("C++", Importance::Critical));
    job.addRequirement(RequiredSkill("SQL", Importance::Important));
    job.addRequirement(RequiredSkill("Docker", Importance::Optional));
    return job;
}

void testNormalisation()
{
    CHECK(Skill(" C++ ") == Skill("c++"));
    CHECK(Skill("cpp") == Skill("C++"));
    CHECK(Skill("React.js") == Skill("react"));
    CHECK(Skill("Machine   Learning") == Skill("machine learning"));
    CHECK(Skill("  Power   BI ").name() == "Power BI");
    CHECK(Skill("Java") != Skill("JavaScript"));
}

void testCandidate()
{
    Candidate c("  Ada   Lovelace ", 3, Education::Bachelor);
    CHECK(c.name() == "Ada Lovelace");
    CHECK(c.addSkill(Skill("Python")));
    CHECK(!c.addSkill(Skill("python")));      // duplicate
    CHECK(!c.addSkill(Skill("   ")));         // empty
    CHECK(c.hasSkill(Skill("PY")));           // alias
    CHECK(c.removeSkill("Python"));
    CHECK(c.skills().empty());

    std::string err;
    c.setEmail("not-an-email");
    CHECK(!c.isValid(&err));
    c.setEmail("ada@example.com");
    CHECK(c.isValid(&err));
    c.setYearsExperience(-4);
    CHECK(c.yearsExperience() == 0.0);
}

void testJob()
{
    Job job = makeCppJob();
    CHECK(job.totalWeight() == 6);
    CHECK(!job.addRequirement(RequiredSkill("docker", Importance::Critical))); // update
    CHECK(job.totalWeight() == 8);
    CHECK(job.removeRequirement("Docker"));
    CHECK(job.requirements().size() == 2);
    Job empty("Title", "Co");
    CHECK(!empty.isValid());
}

void testWeightedVsStandard()
{
    Job job = makeCppJob();
    Candidate c("Sam", 3, Education::Bachelor);
    c.addSkill(Skill("C++"));
    c.addSkill(Skill("SQL"));
    c.addSkill(Skill("Rust"));

    MatchEngine engine;
    MatchResult w = engine.match(c, job);
    CHECK_NEAR(w.skillScore, 5.0 / 6.0);
    CHECK_NEAR(w.overall, 88.3);
    CHECK(w.matched.size() == 2);
    CHECK(w.missing.size() == 1);
    CHECK(w.missing.front().name() == "Docker");
    CHECK(w.additional.size() == 1 && w.additional.front().name() == "Rust");
    CHECK(w.experienceMet && w.educationMet);
    CHECK(w.verdict() == "Strong match");

    engine.setStrategy(MatchStrategyFactory::create(StrategyType::Standard));
    MatchResult s = engine.match(c, job);
    CHECK_NEAR(s.skillScore, 2.0 / 3.0);
    CHECK_NEAR(s.overall, 76.7);
    CHECK(s.strategyName == "Standard");
}

void testGaps()
{
    Job job = makeCppJob();
    job.setMinYears(4);
    job.setMinEducation(Education::Master);
    Candidate c("Kim", 1, Education::Diploma);
    c.addSkill(Skill("Docker"));

    MatchResult r = MatchEngine().match(c, job);
    CHECK(r.missingCriticalCount() == 1);
    CHECK(r.missing.front().isCritical());        // most important first
    CHECK(!r.experienceMet);
    CHECK_NEAR(r.experienceScore, 0.25);
    CHECK(!r.educationMet);
    CHECK_NEAR(r.educationScore, 0.5);
    // 0.7*(1/6) + 0.2*0.25 + 0.1*0.5 = 0.2167
    CHECK_NEAR(r.overall, 21.7);
    CHECK(r.verdict() == "Low match");
    CHECK(r.recommendations().size() == 4);       // C++, SQL, experience, education
}

void testNoRequirements()
{
    Job job("Anything", "Co");
    Candidate c("Lee", 0, Education::None);
    MatchResult r = MatchEngine().match(c, job);
    CHECK_NEAR(r.overall, 100.0);
    CHECK(r.recommendations().size() == 1);
}

void testRanking()
{
    auto a = std::make_shared<Job>(makeCppJob());
    auto b = std::make_shared<Job>("Data Analyst", "Beta");
    b->setId(2);
    b->addRequirement(RequiredSkill("SQL", Importance::Critical));
    b->addRequirement(RequiredSkill("Power BI", Importance::Critical));
    auto c = std::make_shared<Job>("SQL Tester", "Gamma");
    c->setId(3);
    c->addRequirement(RequiredSkill("SQL", Importance::Critical));

    Candidate cand("Ray", 2, Education::Bachelor);
    cand.addSkill(Skill("SQL"));

    auto ranked = MatchEngine().rank(cand, {a, b, c});
    CHECK(ranked.size() == 3);
    CHECK(ranked[0].jobId == 3);
    CHECK(ranked[0] > ranked[1]);
    CHECK(ranked[1] > ranked[2] || !(ranked[2] > ranked[1]));
    CHECK(ranked.back().jobId == 1);
}

void testRankCandidates()
{
    const Job job = makeCppJob();

    auto strong = std::make_shared<Candidate>("Strong", 5, Education::Master);
    strong->setId(1);
    for (const char* s : {"C++", "Qt", "Docker"})
        strong->addSkill(Skill(s));
    auto partial = std::make_shared<Candidate>("Partial", 1, Education::Bachelor);
    partial->setId(2);
    partial->addSkill(Skill("C++"));
    auto none = std::make_shared<Candidate>("None", 0, Education::None);
    none->setId(3);

    auto ranked = MatchEngine().rankCandidates(job, {none, partial, strong, nullptr});
    CHECK(ranked.size() == 3);                 // null entries are skipped
    CHECK(ranked[0].candidateId == 1);
    CHECK(ranked[1].candidateId == 2);
    CHECK(ranked[2].candidateId == 3);
    CHECK(ranked[0] > ranked[2]);
    CHECK(ranked[0].jobTitle == job.title());
}

void testFormatting()
{
    CHECK(formatYears(1) == "1 year");
    CHECK(formatYears(2) == "2 years");
    CHECK(formatYears(1.5) == "1.5 years");
    std::ostringstream os;
    os << RequiredSkill("Git", Importance::Optional);
    CHECK(os.str() == "Git (Nice to have)");
}

} // namespace

int main()
{
    testNormalisation();
    testCandidate();
    testJob();
    testWeightedVsStandard();
    testGaps();
    testNoRequirements();
    testRanking();
    testRankCandidates();
    testFormatting();

    std::cout << (g_checks - g_failures) << '/' << g_checks << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}

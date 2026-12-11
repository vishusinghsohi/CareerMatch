#pragma once

#include "core/Candidate.h"
#include "data/Repository.h"

class CandidateRepository : public IRepository<cm::Candidate>, public SqlRepositoryBase {
public:
    std::vector<std::shared_ptr<cm::Candidate>> findAll() override;
    std::shared_ptr<cm::Candidate> findById(int id) override;
    bool save(cm::Candidate& candidate) override;
    bool remove(int id) override;
};

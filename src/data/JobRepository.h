#pragma once

#include "core/Job.h"
#include "data/Repository.h"

#include <QStringList>

class JobRepository : public IRepository<cm::Job>, public SqlRepositoryBase {
public:
    std::vector<std::shared_ptr<cm::Job>> findAll() override;
    std::shared_ptr<cm::Job> findById(int id) override;
    bool save(cm::Job& job) override;
    bool remove(int id) override;

    // Every distinct skill name used anywhere, for auto-completion.
    QStringList knownSkills();
};

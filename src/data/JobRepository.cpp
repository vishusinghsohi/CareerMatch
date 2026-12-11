#include "data/JobRepository.h"

#include <QSqlQuery>
#include <QVariant>

#include <map>
#include <set>

namespace {

std::shared_ptr<cm::Job> fromRow(const QSqlQuery& q)
{
    auto j = std::make_shared<cm::Job>();
    j->setId(q.value(0).toInt());
    j->setTitle(q.value(1).toString().toStdString());
    j->setCompany(q.value(2).toString().toStdString());
    j->setLocation(q.value(3).toString().toStdString());
    j->setDescription(q.value(4).toString().toStdString());
    j->setMinYears(q.value(5).toDouble());
    j->setMinEducation(cm::educationFromInt(q.value(6).toInt()));
    return j;
}

const char* kSelect =
    "SELECT id, title, company, location, description, min_years, min_education FROM jobs";

cm::RequiredSkill skillFromRow(const QSqlQuery& q, int nameCol, int importanceCol)
{
    return cm::RequiredSkill(q.value(nameCol).toString().toStdString(),
                             cm::importanceFromInt(q.value(importanceCol).toInt()));
}

} // namespace

std::vector<std::shared_ptr<cm::Job>> JobRepository::findAll()
{
    clearError();
    std::vector<std::shared_ptr<cm::Job>> out;
    std::map<int, std::shared_ptr<cm::Job>> byId;

    QSqlQuery q(db());
    if (!q.exec(QString::fromLatin1(kSelect) + QStringLiteral(" ORDER BY title COLLATE NOCASE, company COLLATE NOCASE"))) {
        fail(q);
        return out;
    }
    while (q.next()) {
        auto j = fromRow(q);
        byId[j->id()] = j;
        out.push_back(std::move(j));
    }

    QSqlQuery s(db());
    if (!s.exec(QStringLiteral("SELECT job_id, skill, importance FROM job_skills ORDER BY job_id, position"))) {
        fail(s);
        return out;
    }
    while (s.next()) {
        const auto it = byId.find(s.value(0).toInt());
        if (it != byId.end())
            it->second->addRequirement(skillFromRow(s, 1, 2));
    }
    return out;
}

std::shared_ptr<cm::Job> JobRepository::findById(int id)
{
    clearError();
    QSqlQuery q(db());
    q.prepare(QString::fromLatin1(kSelect) + QStringLiteral(" WHERE id = ?"));
    q.addBindValue(id);
    if (!q.exec()) {
        fail(q);
        return nullptr;
    }
    if (!q.next())
        return nullptr;
    auto j = fromRow(q);

    QSqlQuery s(db());
    s.prepare(QStringLiteral("SELECT skill, importance FROM job_skills WHERE job_id = ? ORDER BY position"));
    s.addBindValue(id);
    if (s.exec()) {
        while (s.next())
            j->addRequirement(skillFromRow(s, 0, 1));
    }
    return j;
}

bool JobRepository::save(cm::Job& job)
{
    clearError();
    if (!validate(job))
        return false;

    QSqlDatabase database = db();
    if (!database.transaction())
        return fail(QStringLiteral("Could not start a database transaction."));

    QSqlQuery q(database);
    if (job.isNew()) {
        q.prepare(QStringLiteral(
            "INSERT INTO jobs (title, company, location, description, min_years, min_education) "
            "VALUES (?, ?, ?, ?, ?, ?)"));
    } else {
        q.prepare(QStringLiteral(
            "UPDATE jobs SET title = ?, company = ?, location = ?, description = ?, "
            "min_years = ?, min_education = ? WHERE id = ?"));
    }
    q.addBindValue(sqlText(job.title()));
    q.addBindValue(sqlText(job.company()));
    q.addBindValue(sqlText(job.location()));
    q.addBindValue(sqlText(job.description()));
    q.addBindValue(job.minYears());
    q.addBindValue(static_cast<int>(job.minEducation()));
    if (!job.isNew())
        q.addBindValue(job.id());

    if (!q.exec()) {
        database.rollback();
        return fail(q);
    }
    const int id = job.isNew() ? q.lastInsertId().toInt() : job.id();

    QSqlQuery del(database);
    del.prepare(QStringLiteral("DELETE FROM job_skills WHERE job_id = ?"));
    del.addBindValue(id);
    if (!del.exec()) {
        database.rollback();
        return fail(del);
    }

    QSqlQuery ins(database);
    ins.prepare(QStringLiteral(
        "INSERT INTO job_skills (job_id, position, skill, importance) VALUES (?, ?, ?, ?)"));
    int position = 0;
    for (const auto& skill : job.requirements()) {
        ins.addBindValue(id);
        ins.addBindValue(position++);
        ins.addBindValue(sqlText(skill.name()));
        ins.addBindValue(skill.weight());
        if (!ins.exec()) {
            database.rollback();
            return fail(ins);
        }
    }

    if (!database.commit()) {
        database.rollback();
        return fail(QStringLiteral("Could not save the job."));
    }
    job.setId(id);
    return true;
}

bool JobRepository::remove(int id)
{
    clearError();
    QSqlQuery q(db());
    q.prepare(QStringLiteral("DELETE FROM jobs WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() ? true : fail(q);
}

QStringList JobRepository::knownSkills()
{
    clearError();
    QStringList out;
    QSqlQuery q(db());
    if (!q.exec(QStringLiteral(
            "SELECT skill FROM job_skills UNION SELECT skill FROM candidate_skills"))) {
        fail(q);
        return out;
    }
    // De-duplicate by normalised key so "C++" and "cpp" appear once.
    std::set<std::string> seen;
    while (q.next()) {
        const QString name = q.value(0).toString();
        if (seen.insert(cm::Skill::normalize(name.toStdString())).second)
            out << name;
    }
    out.sort(Qt::CaseInsensitive);
    return out;
}

#include "data/CandidateRepository.h"

#include <QSqlQuery>
#include <QVariant>

#include <map>

namespace {

std::shared_ptr<cm::Candidate> fromRow(const QSqlQuery& q)
{
    auto c = std::make_shared<cm::Candidate>();
    c->setId(q.value(0).toInt());
    c->setName(q.value(1).toString().toStdString());
    c->setEmail(q.value(2).toString().toStdString());
    c->setHeadline(q.value(3).toString().toStdString());
    c->setYearsExperience(q.value(4).toDouble());
    c->setEducation(cm::educationFromInt(q.value(5).toInt()));
    return c;
}

const char* kSelect =
    "SELECT id, name, email, headline, years_experience, education FROM candidates";

} // namespace

std::vector<std::shared_ptr<cm::Candidate>> CandidateRepository::findAll()
{
    clearError();
    std::vector<std::shared_ptr<cm::Candidate>> out;
    std::map<int, std::shared_ptr<cm::Candidate>> byId;

    QSqlQuery q(db());
    if (!q.exec(QString::fromLatin1(kSelect) + QStringLiteral(" ORDER BY name COLLATE NOCASE"))) {
        fail(q);
        return out;
    }
    while (q.next()) {
        auto c = fromRow(q);
        byId[c->id()] = c;
        out.push_back(std::move(c));
    }

    QSqlQuery s(db());
    if (!s.exec(QStringLiteral("SELECT candidate_id, skill FROM candidate_skills ORDER BY skill COLLATE NOCASE"))) {
        fail(s);
        return out;
    }
    while (s.next()) {
        const auto it = byId.find(s.value(0).toInt());
        if (it != byId.end())
            it->second->addSkill(cm::Skill(s.value(1).toString().toStdString()));
    }
    return out;
}

std::shared_ptr<cm::Candidate> CandidateRepository::findById(int id)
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
    auto c = fromRow(q);

    QSqlQuery s(db());
    s.prepare(QStringLiteral("SELECT skill FROM candidate_skills WHERE candidate_id = ?"));
    s.addBindValue(id);
    if (s.exec()) {
        while (s.next())
            c->addSkill(cm::Skill(s.value(0).toString().toStdString()));
    }
    return c;
}

bool CandidateRepository::save(cm::Candidate& c)
{
    clearError();
    if (!validate(c))
        return false;

    QSqlDatabase database = db();
    if (!database.transaction())
        return fail(QStringLiteral("Could not start a database transaction."));

    QSqlQuery q(database);
    if (c.isNew()) {
        q.prepare(QStringLiteral(
            "INSERT INTO candidates (name, email, headline, years_experience, education) "
            "VALUES (?, ?, ?, ?, ?)"));
    } else {
        q.prepare(QStringLiteral(
            "UPDATE candidates SET name = ?, email = ?, headline = ?, years_experience = ?, education = ? "
            "WHERE id = ?"));
    }
    q.addBindValue(sqlText(c.name()));
    q.addBindValue(sqlText(c.email()));
    q.addBindValue(sqlText(c.headline()));
    q.addBindValue(c.yearsExperience());
    q.addBindValue(static_cast<int>(c.education()));
    if (!c.isNew())
        q.addBindValue(c.id());

    if (!q.exec()) {
        database.rollback();
        return fail(q);
    }
    const int id = c.isNew() ? q.lastInsertId().toInt() : c.id();

    QSqlQuery del(database);
    del.prepare(QStringLiteral("DELETE FROM candidate_skills WHERE candidate_id = ?"));
    del.addBindValue(id);
    if (!del.exec()) {
        database.rollback();
        return fail(del);
    }

    QSqlQuery ins(database);
    ins.prepare(QStringLiteral("INSERT INTO candidate_skills (candidate_id, skill) VALUES (?, ?)"));
    for (const auto& skill : c.skills()) {
        ins.addBindValue(id);
        ins.addBindValue(sqlText(skill.name()));
        if (!ins.exec()) {
            database.rollback();
            return fail(ins);
        }
    }

    if (!database.commit()) {
        database.rollback();
        return fail(QStringLiteral("Could not save the candidate."));
    }
    c.setId(id);
    return true;
}

bool CandidateRepository::remove(int id)
{
    clearError();
    QSqlQuery q(db());
    q.prepare(QStringLiteral("DELETE FROM candidates WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() ? true : fail(q);
}

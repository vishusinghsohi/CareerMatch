#include "data/HistoryRepository.h"

#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

namespace {

QString joinSkills(const std::vector<cm::RequiredSkill>& skills)
{
    QStringList names;
    for (const auto& s : skills)
        names << QString::fromStdString(s.name());
    return names.join(QStringLiteral(", "));
}

} // namespace

bool HistoryRepository::add(const cm::MatchResult& r)
{
    clearError();
    QSqlQuery q(db());
    q.prepare(QStringLiteral(
        "INSERT INTO match_history (created_at, candidate_id, job_id, candidate_name, job_title, company,"
        " strategy, overall, skill_score, experience_score, education_score, skills_matched,"
        " skills_required, experience_met, education_met, matched_skills, missing_skills, verdict)"
        " VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"));
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODateWithMs));
    q.addBindValue(r.candidateId);
    q.addBindValue(r.jobId);
    q.addBindValue(sqlText(r.candidateName));
    q.addBindValue(sqlText(r.jobTitle));
    q.addBindValue(sqlText(r.company));
    q.addBindValue(sqlText(r.strategyName));
    q.addBindValue(r.overall);
    q.addBindValue(r.skillScore);
    q.addBindValue(r.experienceScore);
    q.addBindValue(r.educationScore);
    q.addBindValue(static_cast<int>(r.matched.size()));
    q.addBindValue(static_cast<int>(r.totalRequired()));
    q.addBindValue(r.experienceMet ? 1 : 0);
    q.addBindValue(r.educationMet ? 1 : 0);
    q.addBindValue(sqlText(joinSkills(r.matched)));
    q.addBindValue(sqlText(joinSkills(r.missing)));
    q.addBindValue(sqlText(r.verdict()));
    return q.exec() ? true : fail(q);
}

QVector<HistoryEntry> HistoryRepository::findAll()
{
    clearError();
    QVector<HistoryEntry> out;
    QSqlQuery q(db());
    if (!q.exec(QStringLiteral(
            "SELECT id, created_at, candidate_name, job_title, company, strategy, overall,"
            " skill_score, experience_score, education_score, skills_matched, skills_required,"
            " experience_met, education_met, matched_skills, missing_skills, verdict"
            " FROM match_history ORDER BY created_at DESC, id DESC"))) {
        fail(q);
        return out;
    }
    while (q.next()) {
        HistoryEntry e;
        e.id = q.value(0).toInt();
        e.createdAt = QDateTime::fromString(q.value(1).toString(), Qt::ISODateWithMs);
        e.candidateName = q.value(2).toString();
        e.jobTitle = q.value(3).toString();
        e.company = q.value(4).toString();
        e.strategy = q.value(5).toString();
        e.overall = q.value(6).toDouble();
        e.skillScore = q.value(7).toDouble();
        e.experienceScore = q.value(8).toDouble();
        e.educationScore = q.value(9).toDouble();
        e.skillsMatched = q.value(10).toInt();
        e.skillsRequired = q.value(11).toInt();
        e.experienceMet = q.value(12).toBool();
        e.educationMet = q.value(13).toBool();
        e.matchedSkills = q.value(14).toString();
        e.missingSkills = q.value(15).toString();
        e.verdict = q.value(16).toString();
        out.push_back(e);
    }
    return out;
}

bool HistoryRepository::remove(int id)
{
    clearError();
    QSqlQuery q(db());
    q.prepare(QStringLiteral("DELETE FROM match_history WHERE id = ?"));
    q.addBindValue(id);
    return q.exec() ? true : fail(q);
}

bool HistoryRepository::clear()
{
    clearError();
    QSqlQuery q(db());
    return q.exec(QStringLiteral("DELETE FROM match_history")) ? true : fail(q);
}

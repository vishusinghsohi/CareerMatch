#include "data/DatabaseManager.h"

#include "data/CandidateRepository.h"
#include "data/JobRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QVariant>

DatabaseManager& DatabaseManager::instance()
{
    static DatabaseManager manager;
    return manager;
}

bool DatabaseManager::open(const QString& filePath, QString* error)
{
    close();

    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    db.setDatabaseName(filePath);
    if (!db.open()) {
        if (error)
            *error = db.lastError().text();
        return false;
    }
    m_filePath = filePath;

    QSqlQuery pragma(db);
    pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"));
    return createSchema(error);
}

void DatabaseManager::close()
{
    if (!QSqlDatabase::contains(m_connectionName))
        return;
    {
        QSqlDatabase db = QSqlDatabase::database(m_connectionName, false);
        if (db.isOpen())
            db.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName)
        && QSqlDatabase::database(m_connectionName, false).isOpen();
}

QSqlDatabase DatabaseManager::database() const
{
    return QSqlDatabase::database(m_connectionName, false);
}

bool DatabaseManager::createSchema(QString* error)
{
    const QStringList statements = {
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS candidates ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " name TEXT NOT NULL,"
            " email TEXT NOT NULL DEFAULT '',"
            " headline TEXT NOT NULL DEFAULT '',"
            " years_experience REAL NOT NULL DEFAULT 0,"
            " education INTEGER NOT NULL DEFAULT 0)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS candidate_skills ("
            " candidate_id INTEGER NOT NULL REFERENCES candidates(id) ON DELETE CASCADE,"
            " skill TEXT NOT NULL,"
            " PRIMARY KEY (candidate_id, skill))"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS jobs ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " title TEXT NOT NULL,"
            " company TEXT NOT NULL DEFAULT '',"
            " location TEXT NOT NULL DEFAULT '',"
            " description TEXT NOT NULL DEFAULT '',"
            " min_years REAL NOT NULL DEFAULT 0,"
            " min_education INTEGER NOT NULL DEFAULT 0)"),
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS job_skills ("
            " job_id INTEGER NOT NULL REFERENCES jobs(id) ON DELETE CASCADE,"
            " position INTEGER NOT NULL DEFAULT 0,"
            " skill TEXT NOT NULL,"
            " importance INTEGER NOT NULL DEFAULT 2,"
            " PRIMARY KEY (job_id, skill))"),
        // History stores denormalised names so records survive deletions.
        QStringLiteral(
            "CREATE TABLE IF NOT EXISTS match_history ("
            " id INTEGER PRIMARY KEY AUTOINCREMENT,"
            " created_at TEXT NOT NULL,"
            " candidate_id INTEGER, job_id INTEGER,"
            " candidate_name TEXT NOT NULL,"
            " job_title TEXT NOT NULL,"
            " company TEXT NOT NULL DEFAULT '',"
            " strategy TEXT NOT NULL,"
            " overall REAL NOT NULL,"
            " skill_score REAL NOT NULL,"
            " experience_score REAL NOT NULL,"
            " education_score REAL NOT NULL,"
            " skills_matched INTEGER NOT NULL,"
            " skills_required INTEGER NOT NULL,"
            " experience_met INTEGER NOT NULL,"
            " education_met INTEGER NOT NULL,"
            " matched_skills TEXT NOT NULL DEFAULT '',"
            " missing_skills TEXT NOT NULL DEFAULT '',"
            " verdict TEXT NOT NULL)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_history_created ON match_history(created_at)"),
        QStringLiteral("PRAGMA user_version = %1").arg(SchemaVersion),
    };

    QSqlDatabase db = database();
    QSqlQuery q(db);
    for (const QString& sql : statements) {
        if (!q.exec(sql)) {
            if (error)
                *error = q.lastError().text();
            return false;
        }
    }
    return true;
}

bool DatabaseManager::seedSampleDataIfEmpty()
{
    QSqlQuery q(database());
    if (!q.exec(QStringLiteral("SELECT (SELECT COUNT(*) FROM candidates) + (SELECT COUNT(*) FROM jobs)"))
        || !q.next())
        return false;
    if (q.value(0).toInt() > 0)
        return true;

    using cm::Education;
    using cm::Importance;

    struct CandidateSeed {
        const char* name; const char* email; const char* headline;
        double years; Education edu; std::vector<const char*> skills;
    };
    const std::vector<CandidateSeed> candidates = {
        {"Alex Chen", "alex.chen@example.com", "Junior C++ Developer", 2, Education::Bachelor,
         {"C++", "Qt", "Git", "SQL", "Linux", "CMake", "Data Structures"}},
        {"Priya Sharma", "priya.sharma@example.com", "Data Analyst", 4, Education::Master,
         {"Python", "SQL", "Power BI", "Excel", "Statistics", "Tableau", "Communication"}},
        {"Jordan Lee", "jordan.lee@example.com", "Full-Stack Developer", 5, Education::Bachelor,
         {"JavaScript", "TypeScript", "React", "Node.js", "SQL", "Docker", "Git", "REST APIs"}},
    };

    struct JobSeed {
        const char* title; const char* company; const char* location; const char* description;
        double years; Education edu; std::vector<std::pair<const char*, Importance>> skills;
    };
    const std::vector<JobSeed> jobs = {
        {"C++ Software Developer", "Northwind Systems", "Toronto, ON",
         "Build and maintain cross-platform desktop tools in modern C++ and Qt.",
         2, Education::Bachelor,
         {{"C++", Importance::Critical}, {"Qt", Importance::Important}, {"SQL", Importance::Important},
          {"Git", Importance::Important}, {"Multithreading", Importance::Optional}, {"CMake", Importance::Optional}}},
        {"Data Analyst", "Bluewave Analytics", "Remote",
         "Turn business data into dashboards and actionable insights.",
         3, Education::Bachelor,
         {{"SQL", Importance::Critical}, {"Power BI", Importance::Critical}, {"Python", Importance::Important},
          {"Excel", Importance::Important}, {"Statistics", Importance::Important}, {"DAX", Importance::Optional}}},
        {"Front-End Developer", "Pixel Forge", "Vancouver, BC",
         "Create responsive, accessible web interfaces.",
         2, Education::Diploma,
         {{"JavaScript", Importance::Critical}, {"React", Importance::Critical}, {"TypeScript", Importance::Important},
          {"CSS", Importance::Important}, {"HTML", Importance::Important}, {"Figma", Importance::Optional}}},
        {"Embedded Systems Engineer", "Arcadia Devices", "Ottawa, ON",
         "Develop firmware and drivers for connected hardware.",
         4, Education::Bachelor,
         {{"C++", Importance::Critical}, {"C", Importance::Critical}, {"Embedded Linux", Importance::Important},
          {"RTOS", Importance::Important}, {"Python", Importance::Optional}}},
        {"Backend Developer", "CloudNest", "Montreal, QC",
         "Design and operate scalable Node.js services.",
         3, Education::Bachelor,
         {{"Node.js", Importance::Critical}, {"SQL", Importance::Critical}, {"Docker", Importance::Important},
          {"REST APIs", Importance::Important}, {"AWS", Importance::Important}, {"Kubernetes", Importance::Optional}}},
        {"Junior Software Tester", "QualityFirst", "Calgary, AB",
         "Plan and execute manual and automated tests.",
         0, Education::Diploma,
         {{"Software Testing", Importance::Critical}, {"SQL", Importance::Important}, {"Git", Importance::Important},
          {"Communication", Importance::Important}, {"Python", Importance::Optional}}},
    };

    CandidateRepository candidateRepo;
    for (const auto& s : candidates) {
        cm::Candidate c(s.name, s.years, s.edu);
        c.setEmail(s.email);
        c.setHeadline(s.headline);
        for (const char* skill : s.skills)
            c.addSkill(cm::Skill(skill));
        if (!candidateRepo.save(c))
            return false;
    }

    JobRepository jobRepo;
    for (const auto& s : jobs) {
        cm::Job j(s.title, s.company);
        j.setLocation(s.location);
        j.setDescription(s.description);
        j.setMinYears(s.years);
        j.setMinEducation(s.edu);
        for (const auto& [skill, importance] : s.skills)
            j.addRequirement(cm::RequiredSkill(skill, importance));
        if (!jobRepo.save(j))
            return false;
    }
    return true;
}

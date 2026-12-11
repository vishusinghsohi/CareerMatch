#pragma once

#include "core/MatchResult.h"
#include "data/Repository.h"

#include <QDateTime>
#include <QString>
#include <QVector>

struct HistoryEntry {
    int id = 0;
    QDateTime createdAt;
    QString candidateName;
    QString jobTitle;
    QString company;
    QString strategy;
    double overall = 0.0;
    double skillScore = 0.0;
    double experienceScore = 0.0;
    double educationScore = 0.0;
    int skillsMatched = 0;
    int skillsRequired = 0;
    bool experienceMet = false;
    bool educationMet = false;
    QString matchedSkills;
    QString missingSkills;
    QString verdict;
};

class HistoryRepository : public SqlRepositoryBase {
public:
    bool add(const cm::MatchResult& result);
    QVector<HistoryEntry> findAll();
    bool remove(int id);
    bool clear();
};

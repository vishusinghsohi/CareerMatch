#pragma once

#include "core/MatchEngine.h"
#include "data/CandidateRepository.h"
#include "data/HistoryRepository.h"
#include "data/JobRepository.h"

#include <QWidget>

#include <vector>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class RankingPage : public QWidget {
    Q_OBJECT
public:
    explicit RankingPage(QWidget* parent = nullptr);
    void reloadData();

public slots:
    void onSaveAll();   // also used by the Ctrl+S shortcut

signals:
    void openMatchRequested(int candidateId, int jobId, cm::StrategyType strategy);
    void historyChanged();
    void statusMessage(const QString& message);

private slots:
    void rank();
    void onRowActivated(int row);
    void onViewChanged();

private:
    void buildUi();
    bool candidatesView() const;   // true = recruiter view (rank candidates for one job)

    CandidateRepository m_candidates;
    JobRepository m_jobs;
    HistoryRepository m_history;
    cm::MatchEngine m_engine;
    std::vector<cm::MatchResult> m_results;

    QComboBox* m_viewBox = nullptr;
    QComboBox* m_subjectBox = nullptr;   // a candidate or a job, depending on the view
    QLabel* m_subjectLabel = nullptr;
    int m_lastCandidateId = 0;
    int m_lastJobId = 0;
    QComboBox* m_methodBox = nullptr;
    QLabel* m_summary = nullptr;
    QTableWidget* m_table = nullptr;
    QPushButton* m_openBtn = nullptr;
    QPushButton* m_saveAllBtn = nullptr;
};

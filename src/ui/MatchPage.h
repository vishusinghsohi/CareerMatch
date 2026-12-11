#pragma once

#include "core/MatchEngine.h"
#include "data/CandidateRepository.h"
#include "data/HistoryRepository.h"
#include "data/JobRepository.h"

#include <QWidget>

#include <optional>

class QComboBox;
class QLabel;
class QListWidget;
class QProgressBar;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class ScoreRing;

class MatchPage : public QWidget {
    Q_OBJECT
public:
    explicit MatchPage(QWidget* parent = nullptr);

    void reloadData();
    void analyze(int candidateId, int jobId, cm::StrategyType strategy);

public slots:
    void onSaveToHistory();   // Ctrl+S on this page
    void onExportPdf();       // Ctrl+E on this page

signals:
    void historyChanged();
    void statusMessage(const QString& message);

private slots:
    void onAnalyze();
    void onInputsChanged();

private:
    struct BreakdownRow {
        QLabel* title = nullptr;
        QProgressBar* bar = nullptr;
        QLabel* value = nullptr;         // component score, e.g. 27%
        QLabel* contribution = nullptr;  // e.g. x70% = 19.1 pts
        QLabel* detail = nullptr;
    };

    void buildUi();
    QWidget* buildResultsView();
    BreakdownRow addBreakdownRow(class QGridLayout* grid, int row, const QString& title);
    void setRow(BreakdownRow& row, double fraction, double weight, const QString& detail);
    void showResult(const cm::MatchResult& r);

    CandidateRepository m_candidates;
    JobRepository m_jobs;
    HistoryRepository m_history;
    cm::MatchEngine m_engine;
    std::optional<cm::MatchResult> m_last;
    bool m_lastSaved = false;

    QComboBox* m_candidateBox = nullptr;
    QComboBox* m_jobBox = nullptr;
    QComboBox* m_methodBox = nullptr;
    QPushButton* m_analyzeBtn = nullptr;
    QStackedWidget* m_stack = nullptr;
    QLabel* m_placeholder = nullptr;

    ScoreRing* m_ring = nullptr;
    QLabel* m_verdict = nullptr;
    QLabel* m_pairLabel = nullptr;
    QLabel* m_formula = nullptr;
    QPushButton* m_saveBtn = nullptr;
    QPushButton* m_exportBtn = nullptr;
    BreakdownRow m_skillRow;
    BreakdownRow m_expRow;
    BreakdownRow m_eduRow;
    QLabel* m_reqSummary = nullptr;
    QTableWidget* m_reqTable = nullptr;
    QListWidget* m_recommendations = nullptr;
    QLabel* m_additional = nullptr;
};

#pragma once

#include <QMainWindow>

class QListWidget;
class QStackedWidget;
class CandidatePage;
class JobPage;
class MatchPage;
class RankingPage;
class HistoryPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    enum Page { Candidates = 0, Jobs, Match, Ranking, History };

    explicit MainWindow(QWidget* parent = nullptr);
    void showPage(Page page);

private:
    QWidget* buildSidebar();
    void wirePages();
    void refreshSkillSuggestions();

    QListWidget* m_nav = nullptr;
    QStackedWidget* m_stack = nullptr;
    CandidatePage* m_candidates = nullptr;
    JobPage* m_jobs = nullptr;
    MatchPage* m_match = nullptr;
    RankingPage* m_ranking = nullptr;
    HistoryPage* m_history = nullptr;
};

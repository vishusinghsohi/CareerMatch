#include "ui/MainWindow.h"

#include "data/JobRepository.h"
#include "ui/CandidatePage.h"
#include "ui/HistoryPage.h"
#include "ui/JobPage.h"
#include "ui/MatchPage.h"
#include "ui/RankingPage.h"

#include <QApplication>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QKeySequence>
#include <QListWidget>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("CareerMatch"));
    resize(1240, 800);
    setMinimumSize(1040, 680);

    auto* central = new QWidget(this);
    auto* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_stack = new QStackedWidget(central);
    m_stack->setObjectName(QStringLiteral("contentArea"));
    m_candidates = new CandidatePage(m_stack);
    m_jobs = new JobPage(m_stack);
    m_match = new MatchPage(m_stack);
    m_ranking = new RankingPage(m_stack);
    m_history = new HistoryPage(m_stack);
    m_stack->addWidget(m_candidates);
    m_stack->addWidget(m_jobs);
    m_stack->addWidget(m_match);
    m_stack->addWidget(m_ranking);
    m_stack->addWidget(m_history);

    layout->addWidget(buildSidebar());
    layout->addWidget(m_stack, 1);
    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);

    wirePages();

    // Keyboard shortcuts act on whichever page is showing.
    auto* newShortcut = new QShortcut(QKeySequence::New, this);
    connect(newShortcut, &QShortcut::activated, this, [this] {
        switch (m_stack->currentIndex()) {
        case Candidates: m_candidates->onNew(); break;
        case Jobs:       m_jobs->onNew(); break;
        default: break;
        }
    });
    auto* saveShortcut = new QShortcut(QKeySequence::Save, this);
    connect(saveShortcut, &QShortcut::activated, this, [this] {
        switch (m_stack->currentIndex()) {
        case Candidates: m_candidates->onSave(); break;
        case Jobs:       m_jobs->onSave(); break;
        case Match:      m_match->onSaveToHistory(); break;
        case Ranking:    m_ranking->onSaveAll(); break;
        default: break;
        }
    });
    auto* exportShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_E), this);
    connect(exportShortcut, &QShortcut::activated, this, [this] {
        if (m_stack->currentIndex() == Match)
            m_match->onExportPdf();
    });

    // Initial data load
    refreshSkillSuggestions();
    m_candidates->reload();
    m_jobs->reload();
    m_match->reloadData();
    m_ranking->reloadData();
    m_history->reload();

    showPage(Match);
}

QWidget* MainWindow::buildSidebar()
{
    auto* sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(220);
    auto* layout = new QVBoxLayout(sidebar);
    layout->setContentsMargins(0, 26, 0, 16);
    layout->setSpacing(4);

    auto* title = new QLabel(QStringLiteral("CareerMatch"), sidebar);
    title->setObjectName(QStringLiteral("appTitle"));
    auto* tagline = new QLabel(tr("Explainable job matching"), sidebar);
    tagline->setObjectName(QStringLiteral("appTagline"));
    title->setContentsMargins(22, 0, 22, 0);
    tagline->setContentsMargins(22, 0, 22, 18);
    layout->addWidget(title);
    layout->addWidget(tagline);

    m_nav = new QListWidget(sidebar);
    m_nav->setObjectName(QStringLiteral("nav"));
    m_nav->setFocusPolicy(Qt::NoFocus);
    m_nav->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    for (const QString& label : {tr("Candidates"), tr("Jobs"), tr("Match analysis"),
                                 tr("Ranking"), tr("History")})
        m_nav->addItem(label);
    layout->addWidget(m_nav, 1);

    auto* footer = new QLabel(tr("Team Sprinters · v%1").arg(QApplication::applicationVersion()), sidebar);
    footer->setObjectName(QStringLiteral("sidebarFooter"));
    footer->setContentsMargins(22, 0, 22, 0);
    layout->addWidget(footer);

    // Before leaving the Candidates or Jobs page, make sure unsaved edits are
    // saved or discarded, so Match / Ranking always use what is on screen.
    connect(m_nav, &QListWidget::currentRowChanged, this, [this](int row) {
        const int current = m_stack->currentIndex();
        if (row < 0 || row == current)
            return;
        const bool canLeave = (current == Candidates) ? m_candidates->confirmLeave()
                            : (current == Jobs)       ? m_jobs->confirmLeave()
                                                      : true;
        if (!canLeave) {
            QSignalBlocker block(m_nav);
            m_nav->setCurrentRow(current);
            return;
        }
        m_stack->setCurrentIndex(row);
    });
    return sidebar;
}

void MainWindow::wirePages()
{
    auto showStatus = [this](const QString& msg) { statusBar()->showMessage(msg, 5000); };
    connect(m_candidates, &CandidatePage::statusMessage, this, showStatus);
    connect(m_jobs, &JobPage::statusMessage, this, showStatus);
    connect(m_match, &MatchPage::statusMessage, this, showStatus);
    connect(m_ranking, &RankingPage::statusMessage, this, showStatus);
    connect(m_history, &HistoryPage::statusMessage, this, showStatus);

    // Observer-style updates: when data changes, dependent pages refresh.
    auto onEntitiesChanged = [this] {
        refreshSkillSuggestions();
        m_match->reloadData();
        m_ranking->reloadData();
    };
    connect(m_candidates, &CandidatePage::dataChanged, this, onEntitiesChanged);
    connect(m_jobs, &JobPage::dataChanged, this, onEntitiesChanged);
    connect(m_match, &MatchPage::historyChanged, m_history, &HistoryPage::reload);
    connect(m_ranking, &RankingPage::historyChanged, m_history, &HistoryPage::reload);

    connect(m_ranking, &RankingPage::openMatchRequested, this,
            [this](int candidateId, int jobId, cm::StrategyType strategy) {
                m_match->analyze(candidateId, jobId, strategy);
                showPage(Match);
            });
}

void MainWindow::refreshSkillSuggestions()
{
    const QStringList skills = JobRepository().knownSkills();
    m_candidates->setSkillSuggestions(skills);
    m_jobs->setSkillSuggestions(skills);
}

void MainWindow::showPage(Page page)
{
    m_nav->setCurrentRow(static_cast<int>(page));
}

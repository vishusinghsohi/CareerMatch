#include "ui/RankingPage.h"

#include "ui/UiHelpers.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cmath>

using namespace ui;

namespace {
enum Col { ColRank, ColJob, ColScore, ColSkills, ColCritical, ColExperience, ColEducation, ColVerdict, ColCount };

QTableWidgetItem* cell(const QString& text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter)
{
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(align);
    return item;
}
} // namespace

RankingPage::RankingPage(QWidget* parent)
    : QWidget(parent)
{
    buildUi();
}

void RankingPage::buildUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(16);
    root->addWidget(makePageHeader(tr("Ranking"),
        tr("Rank every job for one candidate, or every candidate for one job (recruiter view). "
           "Double-click a row for the full explanation."), this));

    QVBoxLayout* barLayout = nullptr;
    QFrame* bar = makeCard(&barLayout, this);
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(4);
    m_viewBox = new QComboBox(bar);
    m_viewBox->addItem(tr("Jobs for a candidate"));
    m_viewBox->addItem(tr("Candidates for a job"));
    m_subjectBox = new QComboBox(bar);
    m_subjectLabel = makeMutedLabel(tr("Candidate"), bar);
    m_methodBox = new QComboBox(bar);
    for (auto type : cm::MatchStrategyFactory::available())
        m_methodBox->addItem(toQ(cm::MatchStrategyFactory::label(type)), static_cast<int>(type));
    m_summary = makeMutedLabel(QString(), bar);
    grid->addWidget(makeMutedLabel(tr("View"), bar), 0, 0);
    grid->addWidget(m_subjectLabel, 0, 1);
    grid->addWidget(makeMutedLabel(tr("Scoring method"), bar), 0, 2);
    grid->addWidget(m_viewBox, 1, 0);
    grid->addWidget(m_subjectBox, 1, 1);
    grid->addWidget(m_methodBox, 1, 2);
    grid->addWidget(m_summary, 1, 3);
    grid->setColumnStretch(0, 2);
    grid->setColumnStretch(1, 3);
    grid->setColumnStretch(2, 3);
    grid->setColumnStretch(3, 4);
    barLayout->addLayout(grid);
    root->addWidget(bar);

    QVBoxLayout* tableLayout = nullptr;
    QFrame* tableCard = makeCard(&tableLayout, this);
    m_table = new QTableWidget(0, ColCount, tableCard);
    m_table->setHorizontalHeaderLabels({tr("#"), tr("Job"), tr("Compatibility"), tr("Skills"),
                                        tr("Missing critical"), tr("Experience"), tr("Education"), tr("Verdict")});
    auto* header = m_table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColJob, QHeaderView::Stretch);
    header->setSectionResizeMode(ColScore, QHeaderView::Fixed);
    m_table->setColumnWidth(ColScore, 190);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(50);
    m_table->setWordWrap(false);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    tableLayout->addWidget(m_table, 1);

    auto* actions = new QHBoxLayout;
    m_saveAllBtn = new QPushButton(tr("Save ranking to history"), tableCard);
    m_saveAllBtn->setToolTip(tr("Save every ranked result to history (Ctrl+S)"));
    m_openBtn = new QPushButton(tr("View full explanation"), tableCard);
    m_openBtn->setObjectName(QStringLiteral("primary"));
    m_openBtn->setEnabled(false);
    actions->addWidget(m_saveAllBtn);
    actions->addStretch();
    actions->addWidget(m_openBtn);
    tableLayout->addLayout(actions);
    root->addWidget(tableCard, 1);

    connect(m_viewBox, &QComboBox::currentIndexChanged, this, &RankingPage::onViewChanged);
    connect(m_subjectBox, &QComboBox::currentIndexChanged, this, [this] {
        (candidatesView() ? m_lastJobId : m_lastCandidateId) = m_subjectBox->currentData().toInt();
        rank();
    });
    connect(m_methodBox, &QComboBox::currentIndexChanged, this, &RankingPage::rank);
    connect(m_table, &QTableWidget::cellDoubleClicked, this, [this](int row, int) { onRowActivated(row); });
    connect(m_table, &QTableWidget::itemSelectionChanged, this,
            [this] { m_openBtn->setEnabled(m_table->currentRow() >= 0 && !m_table->selectedItems().isEmpty()); });
    connect(m_openBtn, &QPushButton::clicked, this, [this] { onRowActivated(m_table->currentRow()); });
    connect(m_saveAllBtn, &QPushButton::clicked, this, &RankingPage::onSaveAll);
}

bool RankingPage::candidatesView() const
{
    return m_viewBox->currentIndex() == 1;
}

void RankingPage::onViewChanged()
{
    const bool recruiter = candidatesView();
    m_subjectLabel->setText(recruiter ? tr("Job") : tr("Candidate"));
    m_table->setHorizontalHeaderItem(ColJob, new QTableWidgetItem(recruiter ? tr("Candidate") : tr("Job")));
    reloadData();
}

void RankingPage::reloadData()
{
    {
        QSignalBlocker block(m_subjectBox);
        m_subjectBox->clear();
        if (candidatesView()) {
            for (const auto& j : m_jobs.findAll())
                m_subjectBox->addItem(toQ(j->displayName()), j->id());
            selectComboData(m_subjectBox, m_lastJobId);
            m_lastJobId = m_subjectBox->currentData().toInt();
        } else {
            for (const auto& c : m_candidates.findAll())
                m_subjectBox->addItem(toQ(c->name()), c->id());
            selectComboData(m_subjectBox, m_lastCandidateId);
            m_lastCandidateId = m_subjectBox->currentData().toInt();
        }
    }
    rank();
}

void RankingPage::rank()
{
    m_results.clear();
    m_table->setRowCount(0);
    m_openBtn->setEnabled(false);

    m_saveAllBtn->setEnabled(false);
    m_saveAllBtn->setText(tr("Save ranking to history"));

    const auto type = static_cast<cm::StrategyType>(m_methodBox->currentData().toInt());
    m_engine.setStrategy(cm::MatchStrategyFactory::create(type));
    const bool recruiter = candidatesView();
    const int subjectId = m_subjectBox->currentData().toInt();

    if (recruiter) {
        // Recruiter view: every candidate against one job.
        const auto job = m_jobs.findById(subjectId);
        const auto candidates = m_candidates.findAll();
        if (!job) {
            m_summary->setText(tr("Add a job to see rankings."));
            return;
        }
        if (candidates.empty()) {
            m_summary->setText(tr("Add candidates to see rankings."));
            return;
        }
        m_results = m_engine.rankCandidates(*job, candidates);
    } else {
        // Candidate view: every job for one candidate.
        const auto candidate = m_candidates.findById(subjectId);
        const auto jobs = m_jobs.findAll();
        if (!candidate) {
            m_summary->setText(tr("Add a candidate to see rankings."));
            return;
        }
        if (jobs.empty()) {
            m_summary->setText(tr("Add jobs to see rankings."));
            return;
        }
        m_results = m_engine.rank(*candidate, jobs);
    }

    m_table->setRowCount(static_cast<int>(m_results.size()));
    for (int row = 0; row < static_cast<int>(m_results.size()); ++row) {
        const auto& r = m_results[static_cast<std::size_t>(row)];
        m_table->setItem(row, ColRank, cell(QString::number(row + 1), Qt::AlignCenter));
        auto* nameItem = recruiter
            ? cell(toQ(r.candidateName) + QLatin1Char('\n') + toQ(r.jobTitle))
            : cell(toQ(r.jobTitle) + QLatin1Char('\n') + toQ(r.company));
        nameItem->setToolTip(toQ(r.candidateName + " vs " + r.jobTitle + " - " + r.company));
        m_table->setItem(row, ColJob, nameItem);

        // Score bar + number in one cell
        auto* scoreWidget = new QWidget(m_table);
        auto* sl = new QHBoxLayout(scoreWidget);
        sl->setContentsMargins(8, 0, 10, 0);
        sl->setSpacing(8);
        auto* bar = new QProgressBar(scoreWidget);
        bar->setRange(0, 1000);
        bar->setValue(static_cast<int>(std::lround(r.overall * 10)));
        bar->setTextVisible(false);
        bar->setFixedHeight(6);
        auto* num = new QLabel(QStringLiteral("%1%").arg(r.overall, 0, 'f', 1), scoreWidget);
        num->setObjectName(QStringLiteral("rowValue"));
        num->setMinimumWidth(48);
        num->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        sl->addWidget(bar, 1);
        sl->addWidget(num);
        m_table->setCellWidget(row, ColScore, scoreWidget);
        auto* sortKey = cell(QString());
        sortKey->setData(Qt::UserRole, r.overall);
        m_table->setItem(row, ColScore, sortKey);

        m_table->setItem(row, ColSkills, cell(QStringLiteral("%1 / %2").arg(r.matched.size()).arg(r.totalRequired()),
                                              Qt::AlignCenter));
        auto* crit = cell(r.missingCriticalCount() == 0 ? QStringLiteral("—")
                                                        : QString::number(r.missingCriticalCount()),
                          Qt::AlignCenter);
        if (r.missingCriticalCount() > 0) {
            QFont bold = crit->font();
            bold.setWeight(QFont::DemiBold);
            crit->setFont(bold);
            QStringList names;
            for (const auto& s : r.missingCritical())
                names << toQ(s.name());
            crit->setToolTip(names.join(QStringLiteral(", ")));
        }
        m_table->setItem(row, ColCritical, crit);

        // Neutral report style: dark text when met, slate grey when not.
        const QColor metColor(0x11, 0x18, 0x27);
        const QColor gapColor(0x64, 0x74, 0x8b);
        auto* exp = cell(r.experienceMet ? tr("Met") : tr("%1 short").arg(years(r.requiredYears - r.candidateYears)));
        exp->setForeground(r.experienceMet ? metColor : gapColor);
        m_table->setItem(row, ColExperience, exp);

        auto* edu = cell(r.educationMet ? tr("Met") : tr("Below"));
        edu->setForeground(r.educationMet ? metColor : gapColor);
        m_table->setItem(row, ColEducation, edu);

        auto* verdict = cell(toQ(r.verdict()));
        m_table->setItem(row, ColVerdict, verdict);
    }

    const auto& best = m_results.front();
    m_summary->setText((recruiter ? tr("%1 candidates ranked · best fit: <b>%2</b> (%3%)")
                                  : tr("%1 jobs ranked · best fit: <b>%2</b> (%3%)"))
                           .arg(m_results.size())
                           .arg(toQ(recruiter ? best.candidateName : best.jobTitle).toHtmlEscaped())
                           .arg(best.overall, 0, 'f', 1));
    m_saveAllBtn->setEnabled(true);
}

void RankingPage::onRowActivated(int row)
{
    if (row < 0 || row >= static_cast<int>(m_results.size()))
        return;
    const auto& r = m_results[static_cast<std::size_t>(row)];
    emit openMatchRequested(r.candidateId, r.jobId,
                            static_cast<cm::StrategyType>(m_methodBox->currentData().toInt()));
}

void RankingPage::onSaveAll()
{
    if (!m_saveAllBtn->isEnabled())   // nothing ranked, or already saved
        return;
    int saved = 0;
    for (const auto& r : m_results) {
        if (!m_history.add(r)) {
            QMessageBox::warning(this, tr("Cannot save"), m_history.lastError());
            break;
        }
        ++saved;
    }
    if (saved > 0) {
        // Prevent saving the same ranking twice; rank() re-enables the button.
        m_saveAllBtn->setEnabled(false);
        m_saveAllBtn->setText(tr("Saved"));
        emit historyChanged();
        emit statusMessage(tr("%1 ranked result(s) saved to history.").arg(saved));
    }
}

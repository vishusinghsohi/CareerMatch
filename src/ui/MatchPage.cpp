#include "ui/MatchPage.h"

#include "ui/ScoreRing.h"
#include "ui/UiHelpers.h"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStandardPaths>
#include <QStackedWidget>
#include <QStyle>
#include <QTableWidget>
#include <QTextDocument>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace ui;

namespace {

struct RequirementRow {
    cm::RequiredSkill skill;
    bool matched = false;
};

// Every required skill, most important first; matched before missing on ties.
// Shared by the on-screen table and the PDF report so both list the same order.
std::vector<RequirementRow> orderedRequirements(const cm::MatchResult& r)
{
    std::vector<RequirementRow> rows;
    rows.reserve(r.totalRequired());
    for (const auto& s : r.matched) rows.push_back({s, true});
    for (const auto& s : r.missing) rows.push_back({s, false});
    std::stable_sort(rows.begin(), rows.end(), [](const RequirementRow& a, const RequirementRow& b) {
        if (a.skill.weight() != b.skill.weight())
            return a.skill.weight() > b.skill.weight();
        return a.matched && !b.matched;
    });
    return rows;
}

QString esc(const std::string& s) { return toQ(s).toHtmlEscaped(); }

// Builds a plain, print-friendly HTML report of one match result.
QString buildReportHtml(const cm::MatchResult& r, const cm::Candidate* candidate, const cm::Job* job)
{
    auto pct = [](double fraction) { return QString::number(std::lround(fraction * 100.0)) + QLatin1Char('%'); };
    auto pts = [](double fraction, double weight) { return QString::number(fraction * weight * 100.0, 'f', 1); };

    QString h;
    h += QStringLiteral("<html><body style='font-family:Segoe UI, Arial, sans-serif; color:#111827; font-size:10pt;'>");
    h += QStringLiteral("<h1 style='font-size:18pt; margin:0;'>CareerMatch &ndash; Match Report</h1>");
    h += QStringLiteral("<p style='color:#6b7280; margin-top:2px;'>Generated %1 &nbsp;&middot;&nbsp; Scoring method: %2</p>")
             .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm")), esc(r.strategyName));

    // Candidate and job
    QString cand = QStringLiteral("<b>%1</b>").arg(esc(r.candidateName));
    if (candidate) {
        if (!candidate->headline().empty())
            cand += QStringLiteral("<br>%1").arg(esc(candidate->headline()));
        cand += QStringLiteral("<br>%1 experience &middot; %2")
                    .arg(years(candidate->yearsExperience()), toQ(cm::toString(candidate->education())).toHtmlEscaped());
    }
    QString jobText = QStringLiteral("<b>%1</b><br>%2").arg(esc(r.jobTitle), esc(r.company));
    if (job && !job->location().empty())
        jobText += QStringLiteral(" &middot; %1").arg(esc(job->location()));
    jobText += QStringLiteral("<br>Requires %1 &middot; %2")
                   .arg(years(r.requiredYears), toQ(cm::toString(r.requiredEducation)).toHtmlEscaped());

    h += QStringLiteral("<table width='100%' cellspacing='0' cellpadding='6' style='margin-top:10px;'>"
                        "<tr><td width='50%' style='color:#6b7280;'>CANDIDATE</td><td style='color:#6b7280;'>JOB</td></tr>"
                        "<tr><td valign='top'>%1</td><td valign='top'>%2</td></tr></table>").arg(cand, jobText);

    // Overall
    h += QStringLiteral("<p style='margin-top:14px;'><span style='font-size:26pt; font-weight:600;'>%1%</span>"
                        "&nbsp;&nbsp;<span style='font-size:11pt; color:#334155;'>%2</span></p>")
             .arg(QString::number(r.overall, 'f', 1), toQ(r.verdict()).toUpper().toHtmlEscaped());

    // Breakdown
    const QString th = QStringLiteral("style='background:#f1f5f9; text-align:left;'");
    h += QStringLiteral("<h2 style='font-size:12pt; margin-top:14px;'>Score breakdown</h2>");
    h += QStringLiteral("<table width='100%' cellspacing='0' cellpadding='5' border='0'>"
                        "<tr><th %1>Component</th><th %1>Score</th><th %1>Weight</th><th %1>Points</th><th %1>Detail</th></tr>").arg(th);
    auto brow = [&](const QString& name, double f, double w, const QString& detail) {
        h += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td><td style='color:#475569;'>%5</td></tr>")
                 .arg(name, pct(f), pct(w), pts(f, w), detail.toHtmlEscaped());
    };
    brow(QStringLiteral("Skills"), r.skillScore, r.skillWeight,
         QStringLiteral("%1 of %2 requirements met").arg(r.matched.size()).arg(r.totalRequired()));
    brow(QStringLiteral("Experience"), r.experienceScore, r.experienceWeight,
         r.requiredYears <= 0.0 ? QStringLiteral("No minimum required")
         : r.experienceMet ? QStringLiteral("%1 of %2 required, meets requirement").arg(years(r.candidateYears), years(r.requiredYears))
                           : QStringLiteral("%1 of %2 required, %3 short").arg(years(r.candidateYears), years(r.requiredYears),
                                                                                years(r.requiredYears - r.candidateYears)));
    brow(QStringLiteral("Education"), r.educationScore, r.educationWeight,
         r.requiredEducation == cm::Education::None ? QStringLiteral("No minimum required")
         : QStringLiteral("%1, %2").arg(toQ(cm::toString(r.candidateEducation)),
                                        r.educationMet ? QStringLiteral("meets requirement") : QStringLiteral("below requirement")));
    h += QStringLiteral("</table>");
    h += QStringLiteral("<p style='color:#6b7280;'>Overall = %1 &times; skills + %2 &times; experience + %3 &times; education</p>")
             .arg(pct(r.skillWeight), pct(r.experienceWeight), pct(r.educationWeight));

    // Skill requirements
    h += QStringLiteral("<h2 style='font-size:12pt; margin-top:14px;'>Skill requirements</h2>");
    h += QStringLiteral("<table width='100%' cellspacing='0' cellpadding='5' border='0'>"
                        "<tr><th %1>Skill</th><th %1>Importance</th><th %1>Status</th></tr>").arg(th);
    for (const auto& row : orderedRequirements(r)) {
        const bool criticalGap = !row.matched && row.skill.isCritical();
        h += QStringLiteral("<tr><td%1>%2</td><td>%3</td><td style='%4'>%5</td></tr>")
                 .arg(criticalGap ? QStringLiteral(" style='font-weight:600;'") : QString(),
                      esc(row.skill.name()), toQ(cm::toString(row.skill.importance())).toHtmlEscaped(),
                      row.matched ? QStringLiteral("color:#1d4ed8; font-weight:600;")
                                  : (criticalGap ? QStringLiteral("font-weight:600;") : QStringLiteral("color:#64748b;")),
                      row.matched ? QStringLiteral("Matched") : QStringLiteral("Missing"));
    }
    h += QStringLiteral("</table>");
    if (!r.additional.empty()) {
        QStringList extra;
        for (const auto& s : r.additional)
            extra << esc(s.name());
        h += QStringLiteral("<p style='color:#475569;'>Additional skills: %1</p>").arg(extra.join(QStringLiteral(", ")));
    }

    // Next steps
    h += QStringLiteral("<h2 style='font-size:12pt; margin-top:14px;'>Recommended next steps</h2><ol>");
    for (const auto& text : r.recommendations())
        h += QStringLiteral("<li style='margin-bottom:4px;'>%1</li>").arg(esc(text));
    h += QStringLiteral("</ol>");

    h += QStringLiteral("<p style='color:#9ca3af; font-size:8pt; margin-top:18px;'>Generated by CareerMatch &ndash; Team Sprinters</p>");
    h += QStringLiteral("</body></html>");
    return h;
}

} // namespace

MatchPage::MatchPage(QWidget* parent)
    : QWidget(parent)
{
    buildUi();
}

void MatchPage::buildUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(16);
    root->addWidget(makePageHeader(tr("Match analysis"),
        tr("Compare one candidate with one job and see exactly why they do or don't fit."), this));

    // --- Selection bar -----------------------------------------------------
    QVBoxLayout* barLayout = nullptr;
    QFrame* bar = makeCard(&barLayout, this);
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(4);
    m_candidateBox = new QComboBox(bar);
    m_jobBox = new QComboBox(bar);
    m_methodBox = new QComboBox(bar);
    for (auto type : cm::MatchStrategyFactory::available())
        m_methodBox->addItem(toQ(cm::MatchStrategyFactory::label(type)), static_cast<int>(type));
    m_analyzeBtn = new QPushButton(tr("Analyze match"), bar);
    m_analyzeBtn->setObjectName(QStringLiteral("primary"));
    grid->addWidget(makeMutedLabel(tr("Candidate"), bar), 0, 0);
    grid->addWidget(makeMutedLabel(tr("Job"), bar), 0, 1);
    grid->addWidget(makeMutedLabel(tr("Scoring method"), bar), 0, 2);
    grid->addWidget(m_candidateBox, 1, 0);
    grid->addWidget(m_jobBox, 1, 1);
    grid->addWidget(m_methodBox, 1, 2);
    grid->addWidget(m_analyzeBtn, 1, 3);
    grid->setColumnStretch(0, 3);
    grid->setColumnStretch(1, 4);
    grid->setColumnStretch(2, 3);
    barLayout->addLayout(grid);
    root->addWidget(bar);

    // --- Results -----------------------------------------------------------
    m_stack = new QStackedWidget(this);
    m_placeholder = new QLabel(m_stack);
    m_placeholder->setObjectName(QStringLiteral("placeholder"));
    m_placeholder->setAlignment(Qt::AlignCenter);
    m_placeholder->setWordWrap(true);
    m_stack->addWidget(m_placeholder);
    // The results sit in a scroll area so nothing overlaps on small screens.
    auto* scroll = new QScrollArea(m_stack);
    scroll->setObjectName(QStringLiteral("resultsScroll"));
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(buildResultsView());
    m_stack->addWidget(scroll);
    root->addWidget(m_stack, 1);

    connect(m_analyzeBtn, &QPushButton::clicked, this, &MatchPage::onAnalyze);
    connect(m_saveBtn, &QPushButton::clicked, this, &MatchPage::onSaveToHistory);
    connect(m_exportBtn, &QPushButton::clicked, this, &MatchPage::onExportPdf);
    connect(m_candidateBox, &QComboBox::currentIndexChanged, this, &MatchPage::onInputsChanged);
    connect(m_jobBox, &QComboBox::currentIndexChanged, this, &MatchPage::onInputsChanged);
    connect(m_methodBox, &QComboBox::currentIndexChanged, this, [this] {
        if (m_last)
            onAnalyze();          // re-score instantly when the method changes
    });
}

QWidget* MatchPage::buildResultsView()
{
    auto* view = new QWidget;
    view->setObjectName(QStringLiteral("resultsView"));
    auto* layout = new QVBoxLayout(view);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    // Row 1: summary + breakdown
    auto* top = new QHBoxLayout;
    top->setSpacing(16);

    QVBoxLayout* summaryLayout = nullptr;
    QFrame* summary = makeCard(&summaryLayout, view);
    summary->setFixedWidth(300);
    summary->setMinimumHeight(330);
    summaryLayout->addWidget(makeSectionLabel(tr("Overall result"), summary));
    m_ring = new ScoreRing(summary);
    m_verdict = new QLabel(summary);
    m_verdict->setObjectName(QStringLiteral("verdictBadge"));
    m_verdict->setAlignment(Qt::AlignCenter);
    m_pairLabel = new QLabel(summary);
    m_pairLabel->setAlignment(Qt::AlignCenter);
    m_pairLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_saveBtn = new QPushButton(tr("Save to history"), summary);
    m_saveBtn->setToolTip(tr("Save this result to history (Ctrl+S)"));
    m_exportBtn = new QPushButton(tr("Export PDF"), summary);
    m_exportBtn->setToolTip(tr("Save this match report as a PDF (Ctrl+E)"));
    summaryLayout->addSpacing(4);
    summaryLayout->addWidget(m_ring, 0, Qt::AlignHCenter);
    summaryLayout->addSpacing(8);
    summaryLayout->addWidget(m_verdict, 0, Qt::AlignHCenter);
    summaryLayout->addSpacing(4);
    summaryLayout->addWidget(m_pairLabel);
    summaryLayout->addStretch();
    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    buttons->addWidget(m_saveBtn, 1);
    buttons->addWidget(m_exportBtn, 1);
    summaryLayout->addLayout(buttons);
    top->addWidget(summary);

    QVBoxLayout* breakdownLayout = nullptr;
    QFrame* breakdown = makeCard(&breakdownLayout, view);
    breakdownLayout->addWidget(makeSectionLabel(tr("Score breakdown"), breakdown));
    breakdownLayout->addSpacing(6);
    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(2);
    grid->setColumnStretch(1, 1);
    m_skillRow = addBreakdownRow(grid, 0, tr("Skills"));
    m_expRow = addBreakdownRow(grid, 2, tr("Experience"));
    m_eduRow = addBreakdownRow(grid, 4, tr("Education"));
    breakdownLayout->addLayout(grid);
    breakdownLayout->addStretch();
    m_formula = makeMutedLabel(QString(), breakdown);
    m_formula->setWordWrap(false);
    m_formula->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    breakdownLayout->addWidget(m_formula);
    top->addWidget(breakdown, 1);
    layout->addLayout(top);

    // Row 2: skill requirements table + recommended next steps
    auto* bottom = new QHBoxLayout;
    bottom->setSpacing(16);

    QVBoxLayout* reqLayout = nullptr;
    QFrame* reqCard = makeCard(&reqLayout, view);
    auto* reqHeader = new QHBoxLayout;
    reqHeader->addWidget(makeSectionLabel(tr("Skill requirements"), reqCard));
    reqHeader->addSpacing(8);
    m_reqSummary = makeMutedLabel(QString(), reqCard);
    m_reqSummary->setWordWrap(false);
    reqHeader->addWidget(m_reqSummary);
    reqHeader->addStretch();
    reqLayout->addLayout(reqHeader);

    m_reqTable = new QTableWidget(0, 3, reqCard);
    m_reqTable->setHorizontalHeaderLabels({tr("Skill"), tr("Importance"), tr("Status")});
    auto* header = m_reqTable->horizontalHeader();
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::Fixed);
    header->setSectionResizeMode(2, QHeaderView::Fixed);
    m_reqTable->setColumnWidth(1, 130);
    m_reqTable->setColumnWidth(2, 110);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setHighlightSections(false);
    m_reqTable->verticalHeader()->setVisible(false);
    m_reqTable->verticalHeader()->setDefaultSectionSize(34);
    m_reqTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_reqTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_reqTable->setFocusPolicy(Qt::NoFocus);
    m_reqTable->setShowGrid(false);
    m_reqTable->setWordWrap(false);
    m_reqTable->setMinimumHeight(200);
    reqLayout->addWidget(m_reqTable, 1);

    m_additional = makeMutedLabel(QString(), reqCard);
    m_additional->setWordWrap(false);
    m_additional->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    reqLayout->addWidget(m_additional);
    bottom->addWidget(reqCard, 3);

    QVBoxLayout* recLayout = nullptr;
    QFrame* recCard = makeCard(&recLayout, view);
    m_recommendations = new QListWidget(recCard);
    m_recommendations->setObjectName(QStringLiteral("plainList"));
    m_recommendations->setSelectionMode(QAbstractItemView::NoSelection);
    m_recommendations->setFocusPolicy(Qt::NoFocus);
    m_recommendations->setMinimumHeight(90);
    m_recommendations->setWordWrap(true);
    recLayout->addWidget(makeSectionLabel(tr("Recommended next steps"), recCard));
    recLayout->addWidget(m_recommendations, 1);
    bottom->addWidget(recCard, 2);

    layout->addLayout(bottom, 1);
    return view;
}

MatchPage::BreakdownRow MatchPage::addBreakdownRow(QGridLayout* grid, int row, const QString& title)
{
    BreakdownRow r;
    QWidget* parent = grid->parentWidget();
    r.title = new QLabel(title, parent);
    r.title->setObjectName(QStringLiteral("rowTitle"));
    r.title->setMinimumWidth(100);
    r.bar = new QProgressBar(parent);
    r.bar->setRange(0, 100);
    r.bar->setTextVisible(false);
    r.bar->setFixedHeight(6);
    r.value = new QLabel(parent);
    r.value->setObjectName(QStringLiteral("rowValue"));
    r.value->setMinimumWidth(44);
    r.value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    r.contribution = makeMutedLabel(QString(), parent);
    r.contribution->setWordWrap(false);
    r.contribution->setMinimumWidth(130);
    r.contribution->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    r.detail = makeMutedLabel(QString(), parent);
    r.detail->setWordWrap(false);
    r.detail->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    grid->addWidget(r.title, row, 0);
    grid->addWidget(r.bar, row, 1);
    grid->addWidget(r.value, row, 2);
    grid->addWidget(r.contribution, row, 3);
    grid->addWidget(r.detail, row + 1, 0, 1, 4);
    grid->setRowMinimumHeight(row + 1, 36);
    return r;
}

void MatchPage::setRow(BreakdownRow& row, double fraction, double weight, const QString& detail)
{
    const int pct = static_cast<int>(std::lround(fraction * 100.0));
    row.bar->setValue(pct);
    row.value->setText(QStringLiteral("%1%").arg(pct));
    // How many points of the overall score this component contributes.
    row.contribution->setText(tr("× %1  =  %2 pts")
                                  .arg(percent(weight))
                                  .arg(fraction * weight * 100.0, 0, 'f', 1));
    row.detail->setText(detail);
}

void MatchPage::reloadData()
{
    const int candId = m_candidateBox->currentData().toInt();
    const int jobId = m_jobBox->currentData().toInt();

    const auto candidates = m_candidates.findAll();
    const auto jobs = m_jobs.findAll();

    {
        QSignalBlocker b1(m_candidateBox);
        QSignalBlocker b2(m_jobBox);
        m_candidateBox->clear();
        for (const auto& c : candidates)
            m_candidateBox->addItem(toQ(c->name()), c->id());
        m_jobBox->clear();
        for (const auto& j : jobs)
            m_jobBox->addItem(toQ(j->displayName()), j->id());
        selectComboData(m_candidateBox, candId);
        selectComboData(m_jobBox, jobId);
    }

    const bool ready = m_candidateBox->count() > 0 && m_jobBox->count() > 0;
    m_analyzeBtn->setEnabled(ready);
    if (!ready) {
        m_placeholder->setText(m_candidateBox->count() == 0
            ? tr("Add a candidate on the Candidates page to start matching.")
            : tr("Add a job on the Jobs page to start matching."));
        m_last.reset();
        m_stack->setCurrentIndex(0);
        return;
    }

    // If the result on screen still refers to existing data, refresh it.
    if (m_last && m_candidateBox->findData(m_last->candidateId) >= 0
               && m_jobBox->findData(m_last->jobId) >= 0
               && m_candidateBox->currentData().toInt() == m_last->candidateId
               && m_jobBox->currentData().toInt() == m_last->jobId) {
        onAnalyze();
    } else {
        onInputsChanged();
    }
}

void MatchPage::onInputsChanged()
{
    m_last.reset();
    m_placeholder->setText(tr("Choose a candidate and a job, then select “Analyze match”."));
    m_stack->setCurrentIndex(0);
}

void MatchPage::analyze(int candidateId, int jobId, cm::StrategyType strategy)
{
    QSignalBlocker b1(m_candidateBox);
    QSignalBlocker b2(m_jobBox);
    QSignalBlocker b3(m_methodBox);
    selectComboData(m_candidateBox, candidateId);
    selectComboData(m_jobBox, jobId);
    selectComboData(m_methodBox, static_cast<int>(strategy));
    onAnalyze();
}

void MatchPage::onAnalyze()
{
    const auto candidate = m_candidates.findById(m_candidateBox->currentData().toInt());
    const auto job = m_jobs.findById(m_jobBox->currentData().toInt());
    if (!candidate || !job) {
        QMessageBox::information(this, tr("Match analysis"), tr("Please choose both a candidate and a job."));
        return;
    }
    const auto type = static_cast<cm::StrategyType>(m_methodBox->currentData().toInt());
    m_engine.setStrategy(cm::MatchStrategyFactory::create(type));
    m_last = m_engine.match(*candidate, *job);
    m_lastSaved = false;
    showResult(*m_last);
}

void MatchPage::showResult(const cm::MatchResult& r)
{
    // --- Summary -------------------------------------------------------------
    m_ring->setScore(r.overall);
    m_verdict->setText(toQ(r.verdict()).toUpper());
    m_verdict->setProperty("tone", r.overall >= 80.0 ? QStringLiteral("strong") : QStringLiteral("neutral"));
    m_verdict->style()->unpolish(m_verdict);
    m_verdict->style()->polish(m_verdict);
    m_pairLabel->setText(QStringLiteral("<b>%1</b><br><span style='color:#6b7280'>%2<br>%3</span>")
                             .arg(toQ(r.candidateName).toHtmlEscaped(), toQ(r.jobTitle).toHtmlEscaped(),
                                  toQ(r.company).toHtmlEscaped()));
    m_pairLabel->setToolTip(toQ(r.candidateName + " vs " + r.jobTitle + " - " + r.company));
    m_saveBtn->setEnabled(true);
    m_saveBtn->setText(tr("Save to history"));

    // --- Breakdown -----------------------------------------------------------
    QString skillDetail = tr("%1 of %2 requirements met").arg(r.matched.size()).arg(r.totalRequired());
    if (r.strategyName == "Weighted" && r.totalRequired() > 0)
        skillDetail += tr("  ·  weighted by importance");
    setRow(m_skillRow, r.skillScore, r.skillWeight, skillDetail);

    QString expDetail;
    if (r.requiredYears <= 0.0)
        expDetail = tr("No minimum required  ·  candidate has %1").arg(years(r.candidateYears));
    else if (r.experienceMet)
        expDetail = tr("%1 of %2 required  ·  meets requirement")
                        .arg(years(r.candidateYears), years(r.requiredYears));
    else
        expDetail = tr("%1 of %2 required  ·  %3 short")
                        .arg(years(r.candidateYears), years(r.requiredYears),
                             years(r.requiredYears - r.candidateYears));
    setRow(m_expRow, r.experienceScore, r.experienceWeight, expDetail);

    QString eduDetail;
    if (r.requiredEducation == cm::Education::None)
        eduDetail = tr("No minimum required  ·  candidate has %1").arg(toQ(cm::toString(r.candidateEducation)));
    else
        eduDetail = tr("%1  ·  requires %2  ·  %3")
                        .arg(toQ(cm::toString(r.candidateEducation)),
                             toQ(cm::toString(r.requiredEducation)),
                             r.educationMet ? tr("meets requirement") : tr("below requirement"));
    setRow(m_eduRow, r.educationScore, r.educationWeight, eduDetail);

    m_formula->setText(tr("Method: %1  ·  Overall = %2 skills + %3 experience + %4 education")
                           .arg(toQ(r.strategyName), percent(r.skillWeight),
                                percent(r.experienceWeight), percent(r.educationWeight)));

    // --- Skill requirements table -------------------------------------------
    const std::vector<RequirementRow> rows = orderedRequirements(r);

    const QColor accent(0x1d, 0x4e, 0xd8);
    const QColor muted(0x64, 0x74, 0x8b);
    const QColor strong(0x11, 0x18, 0x27);
    m_reqTable->setRowCount(static_cast<int>(rows.size()));
    for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
        const RequirementRow& row = rows[static_cast<std::size_t>(i)];
        const bool criticalGap = !row.matched && row.skill.isCritical();

        auto* name = new QTableWidgetItem(toQ(row.skill.name()));
        auto* importance = new QTableWidgetItem(toQ(cm::toString(row.skill.importance())));
        importance->setForeground(row.skill.isCritical() ? strong : muted);
        auto* status = new QTableWidgetItem(row.matched ? tr("Matched") : tr("Missing"));
        QFont f = status->font();
        f.setWeight(row.matched || criticalGap ? QFont::DemiBold : QFont::Normal);
        status->setFont(f);
        status->setForeground(row.matched ? accent : (criticalGap ? strong : muted));
        if (criticalGap) {
            QFont nf = name->font();
            nf.setWeight(QFont::DemiBold);
            name->setFont(nf);
        }
        m_reqTable->setItem(i, 0, name);
        m_reqTable->setItem(i, 1, importance);
        m_reqTable->setItem(i, 2, status);
    }

    QString reqSummary = tr("%1 of %2 met").arg(r.matched.size()).arg(r.totalRequired());
    if (r.missingCriticalCount() > 0)
        reqSummary += tr("  ·  %1 critical missing").arg(r.missingCriticalCount());
    m_reqSummary->setText(reqSummary);

    QStringList extra;
    for (const auto& s : r.additional)
        extra << toQ(s.name());
    m_additional->setText(extra.isEmpty() ? QString()
                                          : tr("Additional skills: %1").arg(extra.join(QStringLiteral(", "))));
    m_additional->setToolTip(m_additional->text());
    m_additional->setVisible(!extra.isEmpty());

    // --- Recommended next steps ---------------------------------------------
    m_recommendations->clear();
    int n = 0;
    for (const auto& text : r.recommendations())
        new QListWidgetItem(QStringLiteral("%1.  %2").arg(++n).arg(toQ(text)), m_recommendations);

    m_stack->setCurrentIndex(1);
}

void MatchPage::onSaveToHistory()
{
    if (!m_last || m_lastSaved)
        return;
    if (!m_history.add(*m_last)) {
        QMessageBox::warning(this, tr("Cannot save"), m_history.lastError());
        return;
    }
    m_lastSaved = true;
    m_saveBtn->setEnabled(false);
    m_saveBtn->setText(tr("Saved"));
    emit historyChanged();
    emit statusMessage(tr("Match result saved to history."));
}

void MatchPage::onExportPdf()
{
    if (!m_last || m_stack->currentIndex() != 1)
        return;
    const cm::MatchResult& r = *m_last;

    QString baseName = QStringLiteral("CareerMatch - %1 - %2").arg(toQ(r.candidateName), toQ(r.jobTitle));
    baseName.remove(QRegularExpression(QStringLiteral(R"([\\/:*?"<>|])")));
    const QString defaultPath = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                                    .filePath(baseName + QStringLiteral(".pdf"));
    QString path = QFileDialog::getSaveFileName(this, tr("Export match report"), defaultPath,
                                                tr("PDF files (*.pdf)"));
    if (path.isEmpty())
        return;
    if (!path.endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive))
        path += QStringLiteral(".pdf");

    // Extra profile details (headline, location) come from the database if still present.
    const auto candidate = m_candidates.findById(r.candidateId);
    const auto job = m_jobs.findById(r.jobId);

    QTextDocument doc;
    doc.setHtml(buildReportHtml(r, candidate.get(), job.get()));

    {
        QPdfWriter writer(path);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
        writer.setResolution(300);
        writer.setTitle(QStringLiteral("CareerMatch Match Report"));
        writer.setCreator(QStringLiteral("CareerMatch"));
        doc.print(&writer);
    }

    if (!QFile::exists(path) || QFile(path).size() == 0) {
        QMessageBox::warning(this, tr("Export failed"),
                             tr("Could not write the PDF to:\n%1").arg(QDir::toNativeSeparators(path)));
        return;
    }
    emit statusMessage(tr("Match report exported to %1").arg(QDir::toNativeSeparators(path)));
}

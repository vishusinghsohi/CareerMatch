#include "ui/HistoryPage.h"

#include "ui/UiHelpers.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTextStream>
#include <QVBoxLayout>

#include <set>

using namespace ui;

namespace {
enum Col { ColDate, ColCandidate, ColJob, ColCompany, ColScore, ColSkills, ColMethod, ColMissing, ColCount };

// Item that sorts by a numeric key instead of its display text.
class SortableItem : public QTableWidgetItem {
public:
    SortableItem(const QString& text, double key) : QTableWidgetItem(text) { setData(SortKeyRole, key); }
    bool operator<(const QTableWidgetItem& other) const override
    {
        return data(SortKeyRole).toDouble() < other.data(SortKeyRole).toDouble();
    }
    static constexpr int SortKeyRole = Qt::UserRole + 1;
};

QString csvField(const QString& value)
{
    QString v = value;
    if (v.contains(QLatin1Char('"')) || v.contains(QLatin1Char(',')) || v.contains(QLatin1Char('\n'))) {
        v.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + v + QLatin1Char('"');
    }
    return v;
}
} // namespace

HistoryPage::HistoryPage(QWidget* parent)
    : QWidget(parent)
{
    buildUi();
}

void HistoryPage::buildUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(16);
    root->addWidget(makePageHeader(tr("Match history"),
        tr("Previously saved match results. Export to CSV for analysis in Excel or Power BI."), this));

    QVBoxLayout* cardLayout = nullptr;
    QFrame* card = makeCard(&cardLayout, this);

    auto* top = new QHBoxLayout;
    m_search = new QLineEdit(card);
    m_search->setPlaceholderText(tr("Filter by candidate, job, company or skill..."));
    m_search->setClearButtonEnabled(true);
    m_search->setMaximumWidth(380);
    m_stats = makeMutedLabel(QString(), card);
    m_stats->setWordWrap(false);
    top->addWidget(m_search, 1);
    top->addSpacing(12);
    top->addWidget(m_stats);
    top->addStretch();
    cardLayout->addLayout(top);

    m_table = new QTableWidget(0, ColCount, card);
    m_table->setHorizontalHeaderLabels({tr("Date"), tr("Candidate"), tr("Job"), tr("Company"), tr("Score"),
                                        tr("Skills"), tr("Method"), tr("Missing skills")});
    auto* header = m_table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColMissing, QHeaderView::Stretch);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->verticalHeader()->setVisible(false);
    m_table->verticalHeader()->setDefaultSectionSize(36);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setAlternatingRowColors(true);
    header->setSortIndicator(ColDate, Qt::DescendingOrder);
    m_table->setSortingEnabled(true);
    m_table->setWordWrap(false);
    cardLayout->addWidget(m_table, 1);

    auto* actions = new QHBoxLayout;
    m_deleteBtn = new QPushButton(tr("Delete selected"), card);
    m_deleteBtn->setEnabled(false);
    m_clearBtn = new QPushButton(tr("Clear all"), card);
    m_clearBtn->setObjectName(QStringLiteral("danger"));
    m_exportBtn = new QPushButton(tr("Export CSV..."), card);
    m_exportBtn->setObjectName(QStringLiteral("primary"));
    actions->addWidget(m_deleteBtn);
    actions->addWidget(m_clearBtn);
    actions->addStretch();
    actions->addWidget(m_exportBtn);
    cardLayout->addLayout(actions);
    root->addWidget(card, 1);

    connect(m_search, &QLineEdit::textChanged, this, &HistoryPage::onFilter);
    connect(m_table, &QTableWidget::itemSelectionChanged, this,
            [this] { m_deleteBtn->setEnabled(!m_table->selectionModel()->selectedRows().isEmpty()); });
    connect(m_deleteBtn, &QPushButton::clicked, this, &HistoryPage::onDeleteSelected);
    connect(m_clearBtn, &QPushButton::clicked, this, &HistoryPage::onClearAll);
    connect(m_exportBtn, &QPushButton::clicked, this, &HistoryPage::onExportCsv);
}

void HistoryPage::reload()
{
    m_entries = m_repo.findAll();
    if (!m_repo.lastError().isEmpty())
        QMessageBox::warning(this, tr("Database error"), m_repo.lastError());

    m_table->setSortingEnabled(false);
    m_table->setRowCount(m_entries.size());
    double total = 0.0;
    for (int row = 0; row < m_entries.size(); ++row) {
        const HistoryEntry& e = m_entries[row];
        total += e.overall;

        auto* date = new SortableItem(e.createdAt.toString(QStringLiteral("yyyy-MM-dd  HH:mm")),
                                      static_cast<double>(e.createdAt.toMSecsSinceEpoch()));
        date->setData(Qt::UserRole, e.id);
        m_table->setItem(row, ColDate, date);
        m_table->setItem(row, ColCandidate, new QTableWidgetItem(e.candidateName));
        m_table->setItem(row, ColJob, new QTableWidgetItem(e.jobTitle));
        m_table->setItem(row, ColCompany, new QTableWidgetItem(e.company));

        auto* score = new SortableItem(QStringLiteral("%1%").arg(e.overall, 0, 'f', 1), e.overall);
        score->setToolTip(e.verdict);
        m_table->setItem(row, ColScore, score);

        m_table->setItem(row, ColSkills,
                         new QTableWidgetItem(QStringLiteral("%1 / %2").arg(e.skillsMatched).arg(e.skillsRequired)));
        auto* missing = new QTableWidgetItem(e.missingSkills.isEmpty() ? QStringLiteral("—") : e.missingSkills);
        missing->setToolTip(e.missingSkills);
        m_table->setItem(row, ColMissing, missing);
        m_table->setItem(row, ColMethod, new QTableWidgetItem(e.strategy));
    }
    m_table->setSortingEnabled(true);

    m_stats->setText(m_entries.isEmpty()
        ? tr("No saved results yet. Use “Save to history” on the Match or Ranking page.")
        : tr("%1 result(s) · average score %2%").arg(m_entries.size()).arg(total / m_entries.size(), 0, 'f', 1));
    m_clearBtn->setEnabled(!m_entries.isEmpty());
    m_exportBtn->setEnabled(!m_entries.isEmpty());
    onFilter(m_search->text());
}

void HistoryPage::onFilter(const QString& text)
{
    const QString needle = text.trimmed();
    for (int row = 0; row < m_table->rowCount(); ++row) {
        bool match = needle.isEmpty();
        for (int col = 0; col < ColCount && !match; ++col) {
            const auto* item = m_table->item(row, col);
            match = item && item->text().contains(needle, Qt::CaseInsensitive);
        }
        m_table->setRowHidden(row, !match);
    }
}

void HistoryPage::onDeleteSelected()
{
    const auto rows = m_table->selectionModel()->selectedRows(ColDate);
    if (rows.isEmpty())
        return;
    if (QMessageBox::question(this, tr("Delete results"),
            tr("Delete %1 selected result(s)?").arg(rows.size())) != QMessageBox::Yes)
        return;
    for (const QModelIndex& idx : rows) {
        if (!m_repo.remove(idx.data(Qt::UserRole).toInt())) {
            QMessageBox::warning(this, tr("Cannot delete"), m_repo.lastError());
            break;
        }
    }
    reload();
    emit statusMessage(tr("%1 result(s) deleted.").arg(rows.size()));
}

void HistoryPage::onClearAll()
{
    if (QMessageBox::question(this, tr("Clear history"),
            tr("Delete all %1 saved results? This cannot be undone.").arg(m_entries.size()))
        != QMessageBox::Yes)
        return;
    if (!m_repo.clear()) {
        QMessageBox::warning(this, tr("Cannot clear history"), m_repo.lastError());
        return;
    }
    reload();
    emit statusMessage(tr("History cleared."));
}

void HistoryPage::onExportCsv()
{
    const QString defaultPath = QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                                    .filePath(QStringLiteral("careermatch_history.csv"));
    const QString path = QFileDialog::getSaveFileName(this, tr("Export history"), defaultPath,
                                                      tr("CSV files (*.csv)"));
    if (path.isEmpty())
        return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        QMessageBox::warning(this, tr("Export failed"), file.errorString());
        return;
    }
    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out.setGenerateByteOrderMark(true);   // lets Excel detect UTF-8 (accented names)
    out << "date,candidate,job,company,method,overall_pct,skill_pct,experience_pct,education_pct,"
           "skills_matched,skills_required,experience_met,education_met,verdict,matched_skills,missing_skills\n";
    for (const HistoryEntry& e : m_entries) {
        const QStringList fields = {
            e.createdAt.toString(Qt::ISODate), e.candidateName, e.jobTitle, e.company, e.strategy,
            QString::number(e.overall, 'f', 1),
            QString::number(e.skillScore * 100.0, 'f', 1),
            QString::number(e.experienceScore * 100.0, 'f', 1),
            QString::number(e.educationScore * 100.0, 'f', 1),
            QString::number(e.skillsMatched), QString::number(e.skillsRequired),
            e.experienceMet ? QStringLiteral("yes") : QStringLiteral("no"),
            e.educationMet ? QStringLiteral("yes") : QStringLiteral("no"),
            e.verdict, e.matchedSkills, e.missingSkills,
        };
        QStringList escaped;
        for (const QString& f : fields)
            escaped << csvField(f);
        out << escaped.join(QLatin1Char(',')) << '\n';
    }
    file.close();
    emit statusMessage(tr("Exported %1 result(s) to %2").arg(m_entries.size()).arg(QDir::toNativeSeparators(path)));
}

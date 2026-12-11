#include "ui/JobPage.h"

#include "ui/UiHelpers.h"

#include <QComboBox>
#include <QCompleter>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStringListModel>
#include <QTableWidget>
#include <QVBoxLayout>

#include <set>

using namespace ui;

namespace {
enum ReqColumn { ColSkill = 0, ColImportance = 1 };
}

JobPage::JobPage(QWidget* parent)
    : QWidget(parent)
{
    buildUi();
}

void JobPage::buildUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(16);
    root->addWidget(makePageHeader(tr("Jobs"),
        tr("Add, view, update and delete job postings, including the skills each role needs and how much they matter."),
        this));

    auto* body = new QHBoxLayout;
    body->setSpacing(16);
    root->addLayout(body, 1);

    // --- Left: list --------------------------------------------------------
    QVBoxLayout* left = nullptr;
    QFrame* listCard = makeCard(&left, this);
    listCard->setFixedWidth(290);
    m_search = new QLineEdit(listCard);
    m_search->setPlaceholderText(tr("Search jobs or companies..."));
    m_search->setClearButtonEnabled(true);
    m_list = new QListWidget(listCard);
    m_list->setObjectName(QStringLiteral("entityList"));
    auto* newBtn = new QPushButton(tr("+  New job"), listCard);
    newBtn->setToolTip(tr("Start a new job (Ctrl+N)"));
    left->addWidget(m_search);
    left->addWidget(m_list, 1);
    left->addWidget(newBtn);
    body->addWidget(listCard);

    // --- Right: form -------------------------------------------------------
    QVBoxLayout* right = nullptr;
    QFrame* formCard = makeCard(&right, this);
    body->addWidget(formCard, 1);

    m_formTitle = makeSectionLabel(tr("New job"), formCard);
    right->addWidget(m_formTitle);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(18);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    m_title = new QLineEdit(formCard);
    m_title->setPlaceholderText(tr("Job title (required)"));
    m_company = new QLineEdit(formCard);
    m_company->setPlaceholderText(tr("Company (required)"));
    m_location = new QLineEdit(formCard);
    m_location->setPlaceholderText(tr("City or Remote"));
    m_minYears = new QDoubleSpinBox(formCard);
    m_minYears->setRange(0.0, 60.0);
    m_minYears->setSingleStep(0.5);
    m_minYears->setDecimals(1);
    m_minYears->setSuffix(tr(" years"));
    m_minYears->setMaximumWidth(160);
    m_minEducation = new QComboBox(formCard);
    fillEducationCombo(m_minEducation);
    form->addRow(tr("Title"), m_title);
    form->addRow(tr("Company"), m_company);
    form->addRow(tr("Location"), m_location);
    form->addRow(tr("Min. experience"), m_minYears);
    form->addRow(tr("Min. education"), m_minEducation);
    columns->addLayout(form, 3);

    auto* descBox = new QVBoxLayout;
    descBox->setSpacing(6);
    descBox->addWidget(makeMutedLabel(tr("Description"), formCard));
    m_description = new QPlainTextEdit(formCard);
    m_description->setPlaceholderText(tr("Short summary of the role (optional)"));
    descBox->addWidget(m_description, 1);
    columns->addLayout(descBox, 2);
    right->addLayout(columns);

    auto* reqHeader = new QHBoxLayout;
    reqHeader->addWidget(makeSectionLabel(tr("Required skills"), formCard));
    m_reqSummary = makeMutedLabel(QString(), formCard);
    reqHeader->addWidget(m_reqSummary);
    reqHeader->addStretch();
    right->addSpacing(6);
    right->addLayout(reqHeader);

    auto* addRow = new QHBoxLayout;
    m_skillInput = new QLineEdit(formCard);
    m_skillInput->setPlaceholderText(tr("Skill name (separate several with commas)"));
    m_completer = new QCompleter(new QStringListModel(this), this);
    m_completer->setCaseSensitivity(Qt::CaseInsensitive);
    m_completer->setFilterMode(Qt::MatchContains);
    m_skillInput->setCompleter(m_completer);
    m_importanceInput = new QComboBox(formCard);
    fillImportanceCombo(m_importanceInput);
    selectComboData(m_importanceInput, static_cast<int>(cm::Importance::Important));
    auto* addBtn = new QPushButton(tr("Add"), formCard);
    addRow->addWidget(m_skillInput, 1);
    addRow->addWidget(m_importanceInput);
    addRow->addWidget(addBtn);
    right->addLayout(addRow);

    m_requirements = new QTableWidget(0, 2, formCard);
    m_requirements->setHorizontalHeaderLabels({tr("Skill"), tr("Importance")});
    m_requirements->horizontalHeader()->setSectionResizeMode(ColSkill, QHeaderView::Stretch);
    m_requirements->horizontalHeader()->setSectionResizeMode(ColImportance, QHeaderView::Fixed);
    m_requirements->setColumnWidth(ColImportance, 180);
    m_requirements->verticalHeader()->setVisible(false);
    m_requirements->verticalHeader()->setDefaultSectionSize(42);
    m_requirements->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_requirements->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_requirements->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_requirements->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_requirements->setShowGrid(false);
    right->addWidget(m_requirements, 1);

    m_removeReq = new QPushButton(tr("Remove selected skill"), formCard);
    m_removeReq->setEnabled(false);
    auto* removeRow = new QHBoxLayout;
    removeRow->addWidget(m_removeReq);
    removeRow->addStretch();
    auto* weightsHint = makeMutedLabel(tr("Weights: Critical 3x · Important 2x · Nice to have 1x"), formCard);
    weightsHint->setWordWrap(false);
    removeRow->addWidget(weightsHint);
    right->addLayout(removeRow);

    auto* actions = new QHBoxLayout;
    m_delete = new QPushButton(tr("Delete"), formCard);
    m_delete->setObjectName(QStringLiteral("danger"));
    m_save = new QPushButton(tr("Save job"), formCard);
    m_save->setObjectName(QStringLiteral("primary"));
    m_save->setDefault(true);
    m_save->setToolTip(tr("Save (Ctrl+S)"));
    actions->addWidget(m_delete);
    actions->addStretch();
    actions->addWidget(m_save);
    right->addSpacing(4);
    right->addLayout(actions);

    // --- Connections -------------------------------------------------------
    connect(m_search, &QLineEdit::textChanged, this, &JobPage::onFilter);
    connect(m_list, &QListWidget::currentRowChanged, this, &JobPage::onSelectionChanged);
    connect(newBtn, &QPushButton::clicked, this, &JobPage::onNew);
    connect(m_save, &QPushButton::clicked, this, &JobPage::onSave);
    connect(m_delete, &QPushButton::clicked, this, &JobPage::onDelete);
    connect(addBtn, &QPushButton::clicked, this, &JobPage::onAddRequirement);
    connect(m_skillInput, &QLineEdit::returnPressed, this, &JobPage::onAddRequirement);
    connect(m_removeReq, &QPushButton::clicked, this, &JobPage::onRemoveRequirement);
    connect(m_requirements, &QTableWidget::itemSelectionChanged, this,
            [this] { m_removeReq->setEnabled(!m_requirements->selectionModel()->selectedRows().isEmpty()); });

    auto markDirty = [this] { if (!m_loading) setDirty(true); };
    connect(m_title, &QLineEdit::textEdited, this, markDirty);
    connect(m_company, &QLineEdit::textEdited, this, markDirty);
    connect(m_location, &QLineEdit::textEdited, this, markDirty);
    connect(m_minYears, &QDoubleSpinBox::valueChanged, this, markDirty);
    connect(m_minEducation, &QComboBox::currentIndexChanged, this, markDirty);
    connect(m_description, &QPlainTextEdit::textChanged, this, markDirty);

    clearForm();
}

void JobPage::setSkillSuggestions(const QStringList& skills)
{
    if (auto* model = qobject_cast<QStringListModel*>(m_completer->model()))
        model->setStringList(skills);
}

void JobPage::reload(int selectId)
{
    if (selectId < 0)
        selectId = m_currentId;

    m_items = m_repo.findAll();
    if (!m_repo.lastError().isEmpty())
        QMessageBox::warning(this, tr("Database error"), m_repo.lastError());

    m_loading = true;
    m_list->clear();
    int rowToSelect = -1;
    for (const auto& j : m_items) {
        QString text = toQ(j->title()) + QLatin1Char('\n') + toQ(j->company());
        if (!j->location().empty())
            text += QStringLiteral("  ·  ") + toQ(j->location());
        auto* item = new QListWidgetItem(text, m_list);
        item->setData(Qt::UserRole, j->id());
        item->setToolTip(toQ(j->summary()));
        if (j->id() == selectId)
            rowToSelect = m_list->count() - 1;
    }
    onFilter(m_search->text());
    m_loading = false;

    if (rowToSelect < 0 && !m_items.empty())
        rowToSelect = 0;

    m_dirty = false;
    if (rowToSelect >= 0) {
        {
            QSignalBlocker block(m_list);
            m_list->setCurrentRow(rowToSelect);
        }
        showRow(rowToSelect);
    } else {
        clearForm();
    }
}

void JobPage::onFilter(const QString& text)
{
    const QString needle = text.trimmed();
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem* item = m_list->item(i);
        item->setHidden(!needle.isEmpty() && !item->text().contains(needle, Qt::CaseInsensitive)
                        && !item->toolTip().contains(needle, Qt::CaseInsensitive));
    }
}

void JobPage::onSelectionChanged()
{
    if (m_loading)
        return;
    const int row = m_list->currentRow();
    if (row == m_listRowShown || row < 0)
        return;
    if (!confirmDiscard()) {
        QSignalBlocker block(m_list);
        m_list->setCurrentRow(m_listRowShown);
        return;
    }
    showRow(row);
}

void JobPage::showRow(int row)
{
    if (row < 0 || row >= m_list->count())
        return;
    const int id = m_list->item(row)->data(Qt::UserRole).toInt();
    for (const auto& j : m_items) {
        if (j->id() == id) {
            showJob(*j);
            m_listRowShown = row;
            return;
        }
    }
}

void JobPage::showJob(const cm::Job& job)
{
    m_loading = true;
    m_currentId = job.id();
    m_formTitle->setText(toQ(job.displayName()));
    m_title->setText(toQ(job.title()));
    m_company->setText(toQ(job.company()));
    m_location->setText(toQ(job.location()));
    m_minYears->setValue(job.minYears());
    selectComboData(m_minEducation, static_cast<int>(job.minEducation()));
    m_description->setPlainText(toQ(job.description()));
    m_requirements->setRowCount(0);
    for (const auto& s : job.requirements())
        appendRequirementRow(s);
    m_skillInput->clear();
    m_delete->setEnabled(true);
    m_loading = false;
    setDirty(false);
    updateRequirementSummary();
}

void JobPage::clearForm()
{
    m_loading = true;
    m_currentId = 0;
    m_listRowShown = -1;
    m_formTitle->setText(tr("New job"));
    m_title->clear();
    m_company->clear();
    m_location->clear();
    m_minYears->setValue(0.0);
    m_minEducation->setCurrentIndex(0);
    m_description->clear();
    m_requirements->setRowCount(0);
    m_skillInput->clear();
    m_delete->setEnabled(false);
    m_loading = false;
    setDirty(false);
    updateRequirementSummary();
}

void JobPage::appendRequirementRow(const cm::RequiredSkill& skill)
{
    const int row = m_requirements->rowCount();
    m_requirements->insertRow(row);
    auto* nameItem = new QTableWidgetItem(toQ(skill.name()));
    nameItem->setData(Qt::UserRole, toQ(skill.key()));
    nameItem->setTextAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_requirements->setItem(row, ColSkill, nameItem);

    auto* combo = new QComboBox(m_requirements);
    fillImportanceCombo(combo);
    selectComboData(combo, skill.weight());
    connect(combo, &QComboBox::currentIndexChanged, this, [this] {
        if (!m_loading) {
            setDirty(true);
            updateRequirementSummary();
        }
    });
    m_requirements->setCellWidget(row, ColImportance, combo);
}

void JobPage::onNew()
{
    if (!confirmDiscard())
        return;
    {
        QSignalBlocker block(m_list);
        m_list->clearSelection();
        m_list->setCurrentRow(-1);
    }
    clearForm();
    m_title->setFocus();
}

cm::Job JobPage::formToJob() const
{
    cm::Job job;
    job.setId(m_currentId);
    job.setTitle(toStd(m_title->text()));
    job.setCompany(toStd(m_company->text()));
    job.setLocation(toStd(m_location->text()));
    job.setDescription(m_description->toPlainText().trimmed().toStdString());
    job.setMinYears(m_minYears->value());
    job.setMinEducation(cm::educationFromInt(m_minEducation->currentData().toInt()));
    for (int r = 0; r < m_requirements->rowCount(); ++r) {
        const auto* combo = qobject_cast<QComboBox*>(m_requirements->cellWidget(r, ColImportance));
        const int weight = combo ? combo->currentData().toInt() : 2;
        job.addRequirement(cm::RequiredSkill(toStd(m_requirements->item(r, ColSkill)->text()),
                                             cm::importanceFromInt(weight)));
    }
    return job;
}

void JobPage::onSave()
{
    cm::Job job = formToJob();
    if (!m_repo.save(job)) {
        QMessageBox::warning(this, tr("Cannot save job"), m_repo.lastError());
        return;
    }
    const bool wasNew = m_currentId == 0;
    m_dirty = false;
    m_currentId = job.id();
    m_listRowShown = -1;
    reload(job.id());
    emit dataChanged();
    emit statusMessage(wasNew ? tr("Job \"%1\" added.").arg(toQ(job.title()))
                              : tr("Job \"%1\" updated.").arg(toQ(job.title())));
}

void JobPage::onDelete()
{
    if (m_currentId == 0)
        return;
    const QString title = m_title->text();
    if (QMessageBox::question(this, tr("Delete job"),
            tr("Delete the job \"%1\"?\nSaved match history is kept.").arg(title))
        != QMessageBox::Yes)
        return;
    if (!m_repo.remove(m_currentId)) {
        QMessageBox::warning(this, tr("Cannot delete job"), m_repo.lastError());
        return;
    }
    m_dirty = false;
    m_currentId = 0;
    m_listRowShown = -1;
    reload(0);
    emit dataChanged();
    emit statusMessage(tr("Job \"%1\" deleted.").arg(title));
}

void JobPage::onAddRequirement()
{
    const QStringList parts = m_skillInput->text().split(QRegularExpression(QStringLiteral("[,;]")),
                                                         Qt::SkipEmptyParts);
    const auto importance = cm::importanceFromInt(m_importanceInput->currentData().toInt());
    QStringList updated;
    int added = 0;
    for (const QString& part : parts) {
        const cm::RequiredSkill skill(toStd(part), importance);
        if (skill.empty())
            continue;
        const QString key = toQ(skill.key());
        int existingRow = -1;
        for (int r = 0; r < m_requirements->rowCount() && existingRow < 0; ++r) {
            if (m_requirements->item(r, ColSkill)->data(Qt::UserRole).toString() == key)
                existingRow = r;
        }
        if (existingRow >= 0) {
            if (auto* combo = qobject_cast<QComboBox*>(m_requirements->cellWidget(existingRow, ColImportance)))
                selectComboData(combo, skill.weight());
            updated << toQ(skill.name());
            continue;
        }
        appendRequirementRow(skill);
        ++added;
    }
    m_skillInput->clear();
    if (added > 0 || !updated.isEmpty()) {
        setDirty(true);
        updateRequirementSummary();
    }
    if (!updated.isEmpty())
        emit statusMessage(tr("Already listed, importance updated: %1").arg(updated.join(QStringLiteral(", "))));
}

void JobPage::onRemoveRequirement()
{
    const auto rows = m_requirements->selectionModel()->selectedRows();
    if (rows.isEmpty())
        return;
    std::set<int, std::greater<int>> ordered;
    for (const QModelIndex& idx : rows)
        ordered.insert(idx.row());
    for (int r : ordered)
        m_requirements->removeRow(r);
    setDirty(true);
    updateRequirementSummary();
}

void JobPage::updateRequirementSummary()
{
    int critical = 0;
    const int n = m_requirements->rowCount();
    for (int r = 0; r < n; ++r) {
        const auto* combo = qobject_cast<QComboBox*>(m_requirements->cellWidget(r, ColImportance));
        if (combo && combo->currentData().toInt() == static_cast<int>(cm::Importance::Critical))
            ++critical;
    }
    if (n == 0)
        m_reqSummary->setText(tr("none yet - add at least one"));
    else
        m_reqSummary->setText(tr("%1 skill(s), %2 critical").arg(n).arg(critical));
}

void JobPage::setDirty(bool dirty)
{
    m_dirty = dirty;
    m_save->setText(dirty ? tr("Save changes  •") : tr("Save job"));
}

bool JobPage::confirmLeave()
{
    if (!m_dirty)
        return true;
    const auto answer = QMessageBox::question(this, tr("Unsaved changes"),
        tr("You have unsaved changes to this job. Save them before leaving?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Save) {
        onSave();
        return !m_dirty;            // stays dirty if validation or saving failed
    }
    if (answer == QMessageBox::Discard) {
        m_dirty = false;
        reload();                   // restore the saved version in the form
        return true;
    }
    return false;
}

bool JobPage::confirmDiscard()
{
    if (!m_dirty)
        return true;
    const auto answer = QMessageBox::question(this, tr("Unsaved changes"),
        tr("You have unsaved changes to this job. Discard them?"),
        QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer == QMessageBox::Discard) {
        m_dirty = false;
        return true;
    }
    return false;
}

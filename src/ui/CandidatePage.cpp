#include "ui/CandidatePage.h"

#include "ui/UiHelpers.h"

#include <QComboBox>
#include <QCompleter>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QStringListModel>
#include <QVBoxLayout>

using namespace ui;

CandidatePage::CandidatePage(QWidget* parent)
    : QWidget(parent)
{
    buildUi();
}

void CandidatePage::buildUi()
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(28, 24, 28, 20);
    root->setSpacing(16);
    root->addWidget(makePageHeader(tr("Candidates"),
        tr("Create and maintain candidate profiles: experience, education and skills."), this));

    auto* body = new QHBoxLayout;
    body->setSpacing(16);
    root->addLayout(body, 1);

    // --- Left: list --------------------------------------------------------
    QVBoxLayout* left = nullptr;
    QFrame* listCard = makeCard(&left, this);
    listCard->setFixedWidth(290);
    m_search = new QLineEdit(listCard);
    m_search->setPlaceholderText(tr("Search candidates..."));
    m_search->setClearButtonEnabled(true);
    m_list = new QListWidget(listCard);
    m_list->setObjectName(QStringLiteral("entityList"));
    auto* newBtn = new QPushButton(tr("+  New candidate"), listCard);
    newBtn->setToolTip(tr("Start a new candidate (Ctrl+N)"));
    left->addWidget(m_search);
    left->addWidget(m_list, 1);
    left->addWidget(newBtn);
    body->addWidget(listCard);

    // --- Right: form -------------------------------------------------------
    QVBoxLayout* right = nullptr;
    QFrame* formCard = makeCard(&right, this);
    body->addWidget(formCard, 1);

    m_formTitle = makeSectionLabel(tr("New candidate"), formCard);
    right->addWidget(m_formTitle);

    auto* form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setHorizontalSpacing(14);
    form->setVerticalSpacing(10);
    m_name = new QLineEdit(formCard);
    m_name->setPlaceholderText(tr("Full name (required)"));
    m_email = new QLineEdit(formCard);
    m_email->setPlaceholderText(tr("name@example.com"));
    m_headline = new QLineEdit(formCard);
    m_headline->setPlaceholderText(tr("e.g. Junior C++ Developer"));
    m_years = new QDoubleSpinBox(formCard);
    m_years->setRange(0.0, 60.0);
    m_years->setSingleStep(0.5);
    m_years->setDecimals(1);
    m_years->setSuffix(tr(" years"));
    m_years->setMaximumWidth(160);
    m_education = new QComboBox(formCard);
    fillEducationCombo(m_education);
    m_education->setItemText(0, tr("None / not specified"));
    m_education->setMaximumWidth(260);
    form->addRow(tr("Name"), m_name);
    form->addRow(tr("Email"), m_email);
    form->addRow(tr("Headline"), m_headline);
    form->addRow(tr("Experience"), m_years);
    form->addRow(tr("Education"), m_education);
    right->addLayout(form);

    auto* skillsHeader = new QHBoxLayout;
    skillsHeader->addWidget(makeSectionLabel(tr("Skills"), formCard));
    m_skillCount = makeMutedLabel(QString(), formCard);
    skillsHeader->addWidget(m_skillCount);
    skillsHeader->addStretch();
    right->addSpacing(6);
    right->addLayout(skillsHeader);

    auto* addRow = new QHBoxLayout;
    m_skillInput = new QLineEdit(formCard);
    m_skillInput->setPlaceholderText(tr("Type a skill and press Enter (separate several with commas)"));
    m_completer = new QCompleter(new QStringListModel(this), this);
    m_completer->setCaseSensitivity(Qt::CaseInsensitive);
    m_completer->setFilterMode(Qt::MatchContains);
    m_skillInput->setCompleter(m_completer);
    auto* addSkillBtn = new QPushButton(tr("Add"), formCard);
    addRow->addWidget(m_skillInput, 1);
    addRow->addWidget(addSkillBtn);
    right->addLayout(addRow);

    m_skills = new QListWidget(formCard);
    m_skills->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_skills->setFlow(QListView::LeftToRight);
    m_skills->setWrapping(true);
    m_skills->setResizeMode(QListView::Adjust);
    m_skills->setSpacing(4);
    m_skills->setObjectName(QStringLiteral("chipList"));
    right->addWidget(m_skills, 1);

    m_removeSkill = new QPushButton(tr("Remove selected skill"), formCard);
    m_removeSkill->setEnabled(false);
    auto* removeRow = new QHBoxLayout;
    removeRow->addWidget(m_removeSkill);
    removeRow->addStretch();
    right->addLayout(removeRow);

    auto* actions = new QHBoxLayout;
    m_delete = new QPushButton(tr("Delete"), formCard);
    m_delete->setObjectName(QStringLiteral("danger"));
    m_save = new QPushButton(tr("Save candidate"), formCard);
    m_save->setObjectName(QStringLiteral("primary"));
    m_save->setDefault(true);
    m_save->setToolTip(tr("Save (Ctrl+S)"));
    actions->addWidget(m_delete);
    actions->addStretch();
    actions->addWidget(m_save);
    right->addSpacing(4);
    right->addLayout(actions);

    // --- Connections -------------------------------------------------------
    connect(m_search, &QLineEdit::textChanged, this, &CandidatePage::onFilter);
    connect(m_list, &QListWidget::currentRowChanged, this, &CandidatePage::onSelectionChanged);
    connect(newBtn, &QPushButton::clicked, this, &CandidatePage::onNew);
    connect(m_save, &QPushButton::clicked, this, &CandidatePage::onSave);
    connect(m_delete, &QPushButton::clicked, this, &CandidatePage::onDelete);
    connect(addSkillBtn, &QPushButton::clicked, this, &CandidatePage::onAddSkill);
    connect(m_skillInput, &QLineEdit::returnPressed, this, &CandidatePage::onAddSkill);
    connect(m_removeSkill, &QPushButton::clicked, this, &CandidatePage::onRemoveSkill);
    connect(m_skills, &QListWidget::itemSelectionChanged, this,
            [this] { m_removeSkill->setEnabled(!m_skills->selectedItems().isEmpty()); });

    auto markDirty = [this] { if (!m_loading) setDirty(true); };
    connect(m_name, &QLineEdit::textEdited, this, markDirty);
    connect(m_email, &QLineEdit::textEdited, this, markDirty);
    connect(m_headline, &QLineEdit::textEdited, this, markDirty);
    connect(m_years, &QDoubleSpinBox::valueChanged, this, markDirty);
    connect(m_education, &QComboBox::currentIndexChanged, this, markDirty);

    clearForm();
}

void CandidatePage::setSkillSuggestions(const QStringList& skills)
{
    if (auto* model = qobject_cast<QStringListModel*>(m_completer->model()))
        model->setStringList(skills);
}

void CandidatePage::reload(int selectId)
{
    if (selectId < 0)
        selectId = m_currentId;

    m_items = m_repo.findAll();
    if (!m_repo.lastError().isEmpty())
        QMessageBox::warning(this, tr("Database error"), m_repo.lastError());

    m_loading = true;
    m_list->clear();
    int rowToSelect = -1;
    for (const auto& c : m_items) {
        QString text = toQ(c->name());
        if (!c->headline().empty())
            text += QLatin1Char('\n') + toQ(c->headline());
        auto* item = new QListWidgetItem(text, m_list);
        item->setData(Qt::UserRole, c->id());
        item->setToolTip(toQ(c->summary()));
        if (c->id() == selectId)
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

void CandidatePage::showRow(int row)
{
    if (row < 0 || row >= m_list->count())
        return;
    const int id = m_list->item(row)->data(Qt::UserRole).toInt();
    for (const auto& c : m_items) {
        if (c->id() == id) {
            showCandidate(*c);
            m_listRowShown = row;
            return;
        }
    }
}

void CandidatePage::onFilter(const QString& text)
{
    const QString needle = text.trimmed();
    for (int i = 0; i < m_list->count(); ++i) {
        QListWidgetItem* item = m_list->item(i);
        item->setHidden(!needle.isEmpty() && !item->text().contains(needle, Qt::CaseInsensitive)
                        && !item->toolTip().contains(needle, Qt::CaseInsensitive));
    }
}

void CandidatePage::onSelectionChanged()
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

void CandidatePage::showCandidate(const cm::Candidate& c)
{
    m_loading = true;
    m_currentId = c.id();
    m_formTitle->setText(toQ(c.name()));
    m_name->setText(toQ(c.name()));
    m_email->setText(toQ(c.email()));
    m_headline->setText(toQ(c.headline()));
    m_years->setValue(c.yearsExperience());
    selectComboData(m_education, static_cast<int>(c.education()));
    m_skills->clear();
    for (const auto& s : c.skills()) {
        auto* item = new QListWidgetItem(toQ(s.name()), m_skills);
        item->setData(Qt::UserRole, toQ(s.key()));
    }
    m_skillInput->clear();
    m_delete->setEnabled(true);
    m_loading = false;
    setDirty(false);
    updateSkillCount();
}

void CandidatePage::clearForm()
{
    m_loading = true;
    m_currentId = 0;
    m_listRowShown = -1;
    m_formTitle->setText(tr("New candidate"));
    m_name->clear();
    m_email->clear();
    m_headline->clear();
    m_years->setValue(0.0);
    m_education->setCurrentIndex(0);
    m_skills->clear();
    m_skillInput->clear();
    m_delete->setEnabled(false);
    m_loading = false;
    setDirty(false);
    updateSkillCount();
}

void CandidatePage::onNew()
{
    if (!confirmDiscard())
        return;
    {
        QSignalBlocker block(m_list);
        m_list->clearSelection();
        m_list->setCurrentRow(-1);
    }
    clearForm();
    m_name->setFocus();
}

cm::Candidate CandidatePage::formToCandidate() const
{
    cm::Candidate c;
    c.setId(m_currentId);
    c.setName(toStd(m_name->text()));
    c.setEmail(toStd(m_email->text()));
    c.setHeadline(toStd(m_headline->text()));
    c.setYearsExperience(m_years->value());
    c.setEducation(cm::educationFromInt(m_education->currentData().toInt()));
    for (int i = 0; i < m_skills->count(); ++i)
        c.addSkill(cm::Skill(toStd(m_skills->item(i)->text())));
    return c;
}

void CandidatePage::onSave()
{
    cm::Candidate c = formToCandidate();
    if (!m_repo.save(c)) {
        QMessageBox::warning(this, tr("Cannot save candidate"), m_repo.lastError());
        return;
    }
    const bool wasNew = m_currentId == 0;
    m_dirty = false;
    m_currentId = c.id();
    m_listRowShown = -1;
    reload(c.id());
    emit dataChanged();
    emit statusMessage(wasNew ? tr("Candidate \"%1\" added.").arg(toQ(c.name()))
                              : tr("Candidate \"%1\" updated.").arg(toQ(c.name())));
}

void CandidatePage::onDelete()
{
    if (m_currentId == 0)
        return;
    const QString name = m_name->text();
    if (QMessageBox::question(this, tr("Delete candidate"),
            tr("Delete \"%1\" and all of their skills?\nSaved match history is kept.").arg(name))
        != QMessageBox::Yes)
        return;
    if (!m_repo.remove(m_currentId)) {
        QMessageBox::warning(this, tr("Cannot delete candidate"), m_repo.lastError());
        return;
    }
    m_dirty = false;
    m_currentId = 0;
    m_listRowShown = -1;
    reload(0);
    emit dataChanged();
    emit statusMessage(tr("Candidate \"%1\" deleted.").arg(name));
}

void CandidatePage::onAddSkill()
{
    const QStringList parts = m_skillInput->text().split(QRegularExpression(QStringLiteral("[,;]")),
                                                         Qt::SkipEmptyParts);
    QStringList duplicates;
    int added = 0;
    for (const QString& part : parts) {
        const cm::Skill skill(toStd(part));
        if (skill.empty())
            continue;
        const QString key = toQ(skill.key());
        bool exists = false;
        for (int i = 0; i < m_skills->count() && !exists; ++i)
            exists = m_skills->item(i)->data(Qt::UserRole).toString() == key;
        if (exists) {
            duplicates << toQ(skill.name());
            continue;
        }
        auto* item = new QListWidgetItem(toQ(skill.name()), m_skills);
        item->setData(Qt::UserRole, key);
        ++added;
    }
    m_skillInput->clear();
    if (added > 0) {
        setDirty(true);
        updateSkillCount();
    }
    if (!duplicates.isEmpty())
        emit statusMessage(tr("Already listed: %1").arg(duplicates.join(QStringLiteral(", "))));
}

void CandidatePage::onRemoveSkill()
{
    const auto selected = m_skills->selectedItems();
    if (selected.isEmpty())
        return;
    qDeleteAll(selected);
    setDirty(true);
    updateSkillCount();
}

void CandidatePage::updateSkillCount()
{
    const int n = m_skills->count();
    m_skillCount->setText(n == 0 ? tr("no skills added yet")
                                 : (n == 1 ? tr("1 skill") : tr("%1 skills").arg(n)));
}

void CandidatePage::setDirty(bool dirty)
{
    m_dirty = dirty;
    m_save->setText(dirty ? tr("Save changes  •") : tr("Save candidate"));
}

bool CandidatePage::confirmLeave()
{
    if (!m_dirty)
        return true;
    const auto answer = QMessageBox::question(this, tr("Unsaved changes"),
        tr("You have unsaved changes to this candidate. Save them before leaving?"),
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

bool CandidatePage::confirmDiscard()
{
    if (!m_dirty)
        return true;
    const auto answer = QMessageBox::question(this, tr("Unsaved changes"),
        tr("You have unsaved changes to this candidate. Discard them?"),
        QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer == QMessageBox::Discard) {
        m_dirty = false;
        return true;
    }
    return false;
}

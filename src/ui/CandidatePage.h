#pragma once

#include "core/Candidate.h"
#include "data/CandidateRepository.h"

#include <QWidget>

#include <memory>
#include <vector>

class QComboBox;
class QCompleter;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

class CandidatePage : public QWidget {
    Q_OBJECT
public:
    explicit CandidatePage(QWidget* parent = nullptr);

    void reload(int selectId = -1);
    void setSkillSuggestions(const QStringList& skills);

    // Called before the user navigates to another page. If the form has
    // unsaved changes, asks Save / Discard / Cancel. Returns false to stay.
    bool confirmLeave();

public slots:
    void onNew();    // Ctrl+N
    void onSave();   // Ctrl+S

signals:
    void dataChanged();
    void statusMessage(const QString& message);

private slots:
    void onSelectionChanged();
    void onDelete();
    void onAddSkill();
    void onRemoveSkill();
    void onFilter(const QString& text);

private:
    void buildUi();
    void showRow(int row);
    void showCandidate(const cm::Candidate& c);
    void clearForm();
    cm::Candidate formToCandidate() const;
    bool confirmDiscard();
    void setDirty(bool dirty);
    void updateSkillCount();

    CandidateRepository m_repo;
    std::vector<std::shared_ptr<cm::Candidate>> m_items;
    int m_currentId = 0;
    int m_listRowShown = -1;
    bool m_dirty = false;
    bool m_loading = false;

    QLineEdit* m_search = nullptr;
    QListWidget* m_list = nullptr;
    QLabel* m_formTitle = nullptr;
    QLineEdit* m_name = nullptr;
    QLineEdit* m_email = nullptr;
    QLineEdit* m_headline = nullptr;
    QDoubleSpinBox* m_years = nullptr;
    QComboBox* m_education = nullptr;
    QLineEdit* m_skillInput = nullptr;
    QCompleter* m_completer = nullptr;
    QListWidget* m_skills = nullptr;
    QLabel* m_skillCount = nullptr;
    QPushButton* m_removeSkill = nullptr;
    QPushButton* m_save = nullptr;
    QPushButton* m_delete = nullptr;
};

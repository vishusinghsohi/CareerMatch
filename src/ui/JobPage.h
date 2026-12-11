#pragma once

#include "core/Job.h"
#include "data/JobRepository.h"

#include <QWidget>

#include <memory>
#include <vector>

class QComboBox;
class QCompleter;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

class JobPage : public QWidget {
    Q_OBJECT
public:
    explicit JobPage(QWidget* parent = nullptr);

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
    void onAddRequirement();
    void onRemoveRequirement();
    void onFilter(const QString& text);

private:
    void buildUi();
    void showRow(int row);
    void showJob(const cm::Job& job);
    void clearForm();
    void appendRequirementRow(const cm::RequiredSkill& skill);
    cm::Job formToJob() const;
    bool confirmDiscard();
    void setDirty(bool dirty);
    void updateRequirementSummary();

    JobRepository m_repo;
    std::vector<std::shared_ptr<cm::Job>> m_items;
    int m_currentId = 0;
    int m_listRowShown = -1;
    bool m_dirty = false;
    bool m_loading = false;

    QLineEdit* m_search = nullptr;
    QListWidget* m_list = nullptr;
    QLabel* m_formTitle = nullptr;
    QLineEdit* m_title = nullptr;
    QLineEdit* m_company = nullptr;
    QLineEdit* m_location = nullptr;
    QDoubleSpinBox* m_minYears = nullptr;
    QComboBox* m_minEducation = nullptr;
    QPlainTextEdit* m_description = nullptr;
    QLineEdit* m_skillInput = nullptr;
    QComboBox* m_importanceInput = nullptr;
    QCompleter* m_completer = nullptr;
    QTableWidget* m_requirements = nullptr;
    QLabel* m_reqSummary = nullptr;
    QPushButton* m_removeReq = nullptr;
    QPushButton* m_save = nullptr;
    QPushButton* m_delete = nullptr;
};

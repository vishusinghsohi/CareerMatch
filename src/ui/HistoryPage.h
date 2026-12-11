#pragma once

#include "data/HistoryRepository.h"

#include <QVector>
#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class HistoryPage : public QWidget {
    Q_OBJECT
public:
    explicit HistoryPage(QWidget* parent = nullptr);
    void reload();

signals:
    void statusMessage(const QString& message);

private slots:
    void onDeleteSelected();
    void onClearAll();
    void onExportCsv();
    void onFilter(const QString& text);

private:
    void buildUi();

    HistoryRepository m_repo;
    QVector<HistoryEntry> m_entries;

    QLineEdit* m_search = nullptr;
    QLabel* m_stats = nullptr;
    QTableWidget* m_table = nullptr;
    QPushButton* m_deleteBtn = nullptr;
    QPushButton* m_clearBtn = nullptr;
    QPushButton* m_exportBtn = nullptr;
};

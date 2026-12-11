#pragma once

#include <QSqlDatabase>
#include <QString>

// Singleton that owns the application's SQLite connection and schema.
class DatabaseManager {
public:
    static DatabaseManager& instance();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    bool open(const QString& filePath, QString* error = nullptr);
    void close();
    bool isOpen() const;
    QSqlDatabase database() const;
    QString filePath() const { return m_filePath; }

    // Inserts a small set of sample candidates and jobs on first run.
    bool seedSampleDataIfEmpty();

    static constexpr int SchemaVersion = 1;

private:
    DatabaseManager() = default;
    ~DatabaseManager() = default;

    bool createSchema(QString* error);

    const QString m_connectionName = QStringLiteral("careermatch");
    QString m_filePath;
};

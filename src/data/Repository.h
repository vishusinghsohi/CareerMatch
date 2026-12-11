#pragma once

#include "core/Entity.h"

#include <QSqlDatabase>
#include <QString>

#include <memory>
#include <vector>

#include <string>

class QSqlQuery;

// Converts text for binding to a NOT NULL column: Qt binds a null QString
// as SQL NULL, so empty values are always bound as an empty string.
inline QString sqlText(const QString& value)
{
    return value.isNull() ? QStringLiteral("") : value;
}
inline QString sqlText(const std::string& value)
{
    return sqlText(QString::fromStdString(value));
}

// Generic CRUD interface (Repository pattern) for domain entities.
template <typename T>
class IRepository {
public:
    virtual ~IRepository() = default;

    virtual std::vector<std::shared_ptr<T>> findAll() = 0;
    virtual std::shared_ptr<T> findById(int id) = 0;
    virtual bool save(T& entity) = 0;   // insert when new, otherwise update
    virtual bool remove(int id) = 0;
};

// Shared plumbing for SQLite-backed repositories.
class SqlRepositoryBase {
public:
    QString lastError() const { return m_lastError; }

protected:
    QSqlDatabase db() const;
    bool fail(const QSqlQuery& query);
    bool fail(const QString& message);
    // Polymorphic validation: works for any Entity (Candidate, Job, ...)
    // by calling the virtual Entity::isValid().
    bool validate(const cm::Entity& entity);
    void clearError() { m_lastError.clear(); }

private:
    QString m_lastError;
};

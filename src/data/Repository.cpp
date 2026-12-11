#include "data/Repository.h"

#include "data/DatabaseManager.h"

#include <QSqlError>
#include <QSqlQuery>

QSqlDatabase SqlRepositoryBase::db() const
{
    return DatabaseManager::instance().database();
}

bool SqlRepositoryBase::fail(const QSqlQuery& query)
{
    m_lastError = query.lastError().text();
    return false;
}

bool SqlRepositoryBase::validate(const cm::Entity& entity)
{
    std::string error;
    if (entity.isValid(&error))
        return true;
    return fail(QString::fromStdString(error));
}

bool SqlRepositoryBase::fail(const QString& message)
{
    m_lastError = message;
    return false;
}

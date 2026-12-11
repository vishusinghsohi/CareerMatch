#include "data/DatabaseManager.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStyleFactory>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("CareerMatch"));
    QApplication::setOrganizationName(QStringLiteral("Sprinters"));
    QApplication::setApplicationVersion(QStringLiteral("1.0.0"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFile style(QStringLiteral(":/style.qss"));
    if (style.open(QIODevice::ReadOnly | QIODevice::Text))
        app.setStyleSheet(QString::fromUtf8(style.readAll()));

    // The database lives in the per-user application data folder.
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    const QString dbPath = QDir(dataDir).filePath(QStringLiteral("careermatch.db"));

    QString error;
    DatabaseManager& db = DatabaseManager::instance();
    if (!db.open(dbPath, &error)) {
        QMessageBox::critical(nullptr, QStringLiteral("CareerMatch"),
                              QStringLiteral("Could not open the database:\n%1\n\n%2").arg(dbPath, error));
        return 1;
    }
    db.seedSampleDataIfEmpty();

    int result = 0;
    {
        MainWindow window;
        window.show();
        result = app.exec();
    }
    db.close();
    return result;
}

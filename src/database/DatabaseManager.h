#pragma once

#include <QSqlDatabase>
#include <QString>

namespace momentum {

inline QString dbText(const QString& s) {
    return s.isNull() ? QStringLiteral("") : s;
}

class DatabaseTransaction {
public:
    explicit DatabaseTransaction(QSqlDatabase db);
    ~DatabaseTransaction();

    DatabaseTransaction(const DatabaseTransaction&) = delete;
    DatabaseTransaction& operator=(const DatabaseTransaction&) = delete;

    bool commit();
    void rollback();
    bool isActive() const { return m_active; }

private:
    QSqlDatabase m_db;
    bool m_active = false;
    bool m_committed = false;
};

class DatabaseManager {
public:
    explicit DatabaseManager(const QString& dbPath = QString(), const QString& connectionName = QStringLiteral("momentum_main"));
    ~DatabaseManager();

    DatabaseManager(const DatabaseManager&) = delete;
    DatabaseManager& operator=(const DatabaseManager&) = delete;

    static QString defaultDatabasePath();

    bool initialize(QString* errorOut = nullptr);
    void close();

    QSqlDatabase database() const;
    QString databasePath() const { return m_dbPath; }
    QString connectionName() const { return m_connectionName; }
    int schemaVersion() const;

    bool backupTo(const QString& destFilePath, QString* errorOut = nullptr);
    bool restoreFrom(const QString& sourceFilePath, QString* errorOut = nullptr);
    bool exportAllToCsvDirectory(const QString& dirPath, QString* errorOut = nullptr);
    bool resetAllData(QString* errorOut = nullptr);

private:
    bool openConnection(QString* errorOut);
    bool configurePragmas(QString* errorOut);
    bool runMigrations(QString* errorOut);
    bool applyMigrationV1(QString* errorOut);
    bool applyMigrationV2(QString* errorOut);
    bool seedInitialData(QString* errorOut);

    QString m_dbPath;
    QString m_connectionName;
    bool m_initialized = false;
};

} // namespace momentum

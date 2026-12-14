#include <QtTest>
#include <QTemporaryDir>
#include <QSqlQuery>

#include "database/DatabaseManager.h"
#include "repositories/TaskRepository.h"
#include "repositories/SessionRepository.h"
#include "utils/TimeUtils.h"

using namespace momentum;

class TestDatabase : public QObject {
    Q_OBJECT
private slots:
    void initAndSchemaVersion() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString dbPath = dir.filePath(QStringLiteral("test.db"));

        DatabaseManager db(dbPath, QStringLiteral("test_db_init"));
        QString err;
        QVERIFY2(db.initialize(&err), qPrintable(err));
        QCOMPARE(db.schemaVersion(), 2);

        QSqlQuery q(db.database());
        QVERIFY(q.exec(QStringLiteral("PRAGMA foreign_keys;")) && q.next());
        QCOMPARE(q.value(0).toInt(), 1);
    }

    void transactionRollbackWorks() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("tx.db")), QStringLiteral("test_db_tx"));
        QVERIFY(db.initialize());

        TaskRepository tasks(db);
        {
            DatabaseTransaction tx(db.database());
            QVERIFY(tx.isActive());
            Task t;
            t.title = QStringLiteral("Rolled back task");
            QVERIFY(tasks.createTask(t) > 0);
            tx.rollback();
        }
        QCOMPARE(tasks.listAll().size(), 0);
    }

    void taskDeletionPreservesSessions() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("fk.db")), QStringLiteral("test_db_fk"));
        QVERIFY(db.initialize());

        TaskRepository tasks(db);
        SessionRepository sessions(db);

        Task t;
        t.title = QStringLiteral("Temporary task");
        const qint64 taskId = tasks.createTask(t);
        QVERIFY(taskId > 0);

        FocusSession fs;
        fs.taskId = taskId;
        fs.mode = QStringLiteral("focus");
        fs.plannedSeconds = 2400;
        fs.actualSeconds = 2400;
        fs.status = QStringLiteral("completed");
        fs.startedAtUtc = timeutil::nowUtcIso();
        fs.endedAtUtc = timeutil::nowUtcIso();
        fs.localDate = timeutil::todayLocalDateStr();
        const qint64 fsId = sessions.insertFocusSession(fs);
        QVERIFY(fsId > 0);

        QVERIFY(tasks.deleteTask(taskId));
        QVERIFY(!tasks.findById(taskId).has_value());

        const auto recent = sessions.listRecentFocusSessions(10);
        QCOMPARE(recent.size(), 1);
        QCOMPARE(recent[0].id, fsId);
        QCOMPARE(recent[0].actualSeconds, 2400);
        QCOMPARE(recent[0].taskId, 0); // SET NULL preserved session history!
    }

    void backupRestoreAndCsvExport() {
        QTemporaryDir dir;
        const QString dbPath = dir.filePath(QStringLiteral("main.db"));
        const QString backupPath = dir.filePath(QStringLiteral("backup.db"));
        const QString csvDir = dir.filePath(QStringLiteral("csv"));

        DatabaseManager db(dbPath, QStringLiteral("test_db_bkp"));
        QVERIFY(db.initialize());

        TaskRepository tasks(db);
        Task t;
        t.title = QStringLiteral("Persisted before backup");
        QVERIFY(tasks.createTask(t) > 0);

        QString err;
        QVERIFY2(db.backupTo(backupPath, &err), qPrintable(err));
        QVERIFY(QFile::exists(backupPath));

        QVERIFY2(db.exportAllToCsvDirectory(csvDir, &err), qPrintable(err));
        QVERIFY(QFile::exists(csvDir + QStringLiteral("/tasks.csv")));

        // Mutate and restore
        Task t2;
        t2.title = QStringLiteral("After backup");
        QVERIFY(tasks.createTask(t2) > 0);
        QCOMPARE(tasks.listAll().size(), 2);

        QVERIFY2(db.restoreFrom(backupPath, &err), qPrintable(err));
        QCOMPARE(tasks.listAll().size(), 1);
        QCOMPARE(tasks.listAll().first().title, QStringLiteral("Persisted before backup"));
    }
};

QTEST_MAIN(TestDatabase)
#include "test_database.moc"

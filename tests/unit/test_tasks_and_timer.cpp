#include <QtTest>
#include <QSignalSpy>
#include <QTemporaryDir>

#include "database/DatabaseManager.h"
#include "repositories/NorthStarRepository.h"
#include "repositories/SessionRepository.h"
#include "repositories/TaskRepository.h"
#include "timers/TimerEngine.h"
#include "utils/TimeUtils.h"

using namespace momentum;

class TestTasksAndTimer : public QObject {
    Q_OBJECT
private slots:
    void taskCrudAndDailyPriorityCap() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("tasks.db")), QStringLiteral("test_tasks_1"));
        QVERIFY(db.initialize());
        TaskRepository repo(db);

        for (int i = 1; i <= 3; ++i) {
            Task t;
            t.title = QStringLiteral("Priority %1").arg(i);
            t.isDailyPriority = true;
            QVERIFY(repo.createTask(t) > 0);
        }
        Task t4;
        t4.title = QStringLiteral("Priority 4");
        t4.isDailyPriority = true;
        QString err;
        QCOMPARE(repo.createTask(t4, &err), 0);
        QVERIFY(!err.isEmpty());

        t4.isDailyPriority = false;
        const qint64 id4 = repo.createTask(t4);
        QVERIFY(id4 > 0);

        QVERIFY(repo.setStatus(id4, TaskStatus::Completed));
        QCOMPARE(repo.findById(id4)->status, TaskStatus::Completed);
        QVERIFY(repo.setStatus(id4, TaskStatus::Todo));
        QCOMPARE(repo.findById(id4)->status, TaskStatus::Todo);
    }

    void pomodoroCountdownBreaksExcludedAndMilestones() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("timer1.db")), QStringLiteral("test_timer_1"));
        QVERIFY(db.initialize());

        TaskRepository tasks(db);
        SessionRepository sessions(db);
        NorthStarRepository settings(db);
        TimerEngine engine(sessions, tasks, settings);
        engine.initialize();

        Task t;
        t.title = QStringLiteral("Algorithms Study");
        const qint64 taskId = tasks.createTask(t);
        engine.setActiveTask(taskId);
        engine.setMode(TimerMode::Pomodoro);
        QCOMPARE(engine.plannedSeconds(), 40 * 60);

        QSignalSpy milestoneSpy(&engine, &TimerEngine::studyMilestoneReached);
        QSignalSpy phaseSpy(&engine, &TimerEngine::phaseCompleted);

        engine.start();
        QCOMPARE(engine.runStatus(), TimerRunStatus::Running);

        // Advance 30 min -> milestone 30 should fire once
        engine.advanceActiveTimeForTesting(30 * 60 * 1000LL);
        QCOMPARE(milestoneSpy.count(), 1);
        QCOMPARE(milestoneSpy.at(0).at(0).toInt(), 30);

        // Pause for 150ms and verify paused time is NOT counted
        engine.pause();
        const int secBeforePause = engine.elapsedSeconds();
        QTest::qWait(150);
        QCOMPARE(engine.elapsedSeconds(), secBeforePause);

        engine.resume();
        // Complete remaining 10 minutes -> total 40 min focus completed!
        engine.advanceActiveTimeForTesting(10 * 60 * 1000LL);
        QCOMPARE(phaseSpy.count(), 1);
        QCOMPARE(engine.pomodoroPhase(), PomodoroPhase::ShortBreak);

        // Verify task actual duration updated
        QCOMPARE(tasks.findById(taskId)->actualSeconds, 40 * 60);

        // Run through Short Break (10 min) and verify break does NOT count toward study time
        const qint64 studyAfterFocus = sessions.totalActiveStudySecondsForDate(timeutil::todayLocalDateStr());
        QCOMPARE(studyAfterFocus, 40 * 60);

        engine.start();
        engine.advanceActiveTimeForTesting(10 * 60 * 1000LL);
        QCOMPARE(sessions.totalActiveStudySecondsForDate(timeutil::todayLocalDateStr()), 40 * 60);
    }

    void stopwatchAndRestartRecoveryNoDuplicate() {
        QTemporaryDir dir;
        const QString dbPath = dir.filePath(QStringLiteral("timer_rec.db"));
        qint64 taskId = 0;

        {
            DatabaseManager db(dbPath, QStringLiteral("test_timer_rec_1"));
            QVERIFY(db.initialize());
            TaskRepository tasks(db);
            SessionRepository sessions(db);
            NorthStarRepository settings(db);
            TimerEngine engine(sessions, tasks, settings);
            engine.initialize();

            Task t;
            t.title = QStringLiteral("C++ Architecture");
            taskId = tasks.createTask(t);
            engine.setActiveTask(taskId);
            engine.setMode(TimerMode::Stopwatch);
            engine.start();
            engine.advanceActiveTimeForTesting(35 * 60 * 1000LL);
            engine.forcePersistState();
            // Simulate app closing while running!
        }

        // Reopen in fresh DatabaseManager + TimerEngine
        DatabaseManager db2(dbPath, QStringLiteral("test_timer_rec_2"));
        QVERIFY(db2.initialize());
        TaskRepository tasks2(db2);
        SessionRepository sessions2(db2);
        NorthStarRepository settings2(db2);
        TimerEngine engine2(sessions2, tasks2, settings2);
        engine2.initialize();

        QCOMPARE(engine2.mode(), TimerMode::Stopwatch);
        QCOMPARE(engine2.runStatus(), TimerRunStatus::Paused);
        QCOMPARE(engine2.elapsedSeconds(), 35 * 60);
        // Should not have created a duplicate saved session yet
        QCOMPARE(sessions2.listRecentStudySessions(10).size(), 0);

        QSignalSpy msSpy(&engine2, &TimerEngine::studyMilestoneReached);
        engine2.resume();
        // Advance 25 more min -> total 60 min: 30m was already awarded before restart, so ONLY 60m should fire!
        engine2.advanceActiveTimeForTesting(25 * 60 * 1000LL);
        QCOMPARE(msSpy.count(), 1);
        QCOMPARE(msSpy.at(0).at(0).toInt(), 60);

        engine2.stopStopwatchAndSave();
        QCOMPARE(sessions2.listRecentStudySessions(10).size(), 1);
        QCOMPARE(tasks2.findById(taskId)->actualSeconds, 60 * 60);

        // Manual entry marked clearly
        const qint64 manId = engine2.recordManualStudySession(taskId, 20, QStringLiteral("Offline textbook reading"));
        QVERIFY(manId > 0);
        const auto recent = sessions2.listRecentStudySessions(10);
        QCOMPARE(recent.size(), 2);
        QVERIFY(recent[0].isManual);
        QCOMPARE(tasks2.findById(taskId)->actualSeconds, 80 * 60);
    }

    void distractionCaptureAndReview() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("dist.db")), QStringLiteral("test_dist"));
        QVERIFY(db.initialize());
        TaskRepository tasks(db);
        SessionRepository sessions(db);
        NorthStarRepository settings(db);
        TimerEngine engine(sessions, tasks, settings);
        engine.initialize();

        const qint64 dId = engine.captureDistraction(QStringLiteral("Social media"), QStringLiteral("Urge to check feed"));
        QVERIFY(dId > 0);
        QCOMPARE(sessions.listDistractions(false).size(), 1);
        QVERIFY(sessions.markDistractionReviewed(dId));
        QVERIFY(sessions.dismissDistraction(dId));
        QCOMPARE(sessions.listDistractions(false).size(), 0);
    }

    void switchingTasksMidTimerSavesProgressResetsTimerAndKeepsMultitasking() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("switch.db")), QStringLiteral("test_switch"));
        QVERIFY(db.initialize());
        TaskRepository tasks(db);
        SessionRepository sessions(db);
        NorthStarRepository settings(db);
        TimerEngine engine(sessions, tasks, settings);
        engine.initialize();

        Task t1; t1.title = QStringLiteral("Task Alpha");
        Task t2; t2.title = QStringLiteral("Task Beta");
        const qint64 id1 = tasks.createTask(t1);
        const qint64 id2 = tasks.createTask(t2);
        QVERIFY(id1 > 0 && id2 > 0);
        QCOMPARE(tasks.findById(id1)->status, TaskStatus::Todo);
        QCOMPARE(tasks.findById(id2)->status, TaskStatus::Todo);

        // Select Task 1 -> promoted to InProgress; run Pomodoro for 15 minutes
        engine.setMode(TimerMode::Pomodoro);
        engine.setActiveTask(id1);
        QCOMPARE(tasks.findById(id1)->status, TaskStatus::InProgress);
        engine.start();
        engine.advanceActiveTimeForTesting(15 * 60 * 1000LL);

        // Switch to Task 2 mid-timer -> Task 1 saves 15m, timer resets to Idle 40m for Task 2,
        // and BOTH Task 1 and Task 2 remain in InProgress (active tasks board)
        engine.setActiveTask(id2);
        QCOMPARE(engine.runStatus(), TimerRunStatus::Idle);
        QCOMPARE(engine.remainingSeconds(), 40 * 60);
        QCOMPARE(engine.activeTaskId(), id2);
        QCOMPARE(tasks.findById(id1)->actualSeconds, 15 * 60);
        QCOMPARE(tasks.findById(id1)->status, TaskStatus::InProgress);
        QCOMPARE(tasks.findById(id2)->status, TaskStatus::InProgress);
        QCOMPARE(sessions.listRecentFocusSessions(10).size(), 1);
    }

    void stopwatchBreakTimerTracksPausesSeparatelyFromStudy() {
        QTemporaryDir dir;
        const QString dbPath = dir.filePath(QStringLiteral("swbrk.db"));
        {
            DatabaseManager db(dbPath, QStringLiteral("test_sw_brk1"));
            QVERIFY(db.initialize());
            TaskRepository tasks(db);
            SessionRepository sessions(db);
            NorthStarRepository settings(db);
            TimerEngine engine(sessions, tasks, settings);
            engine.initialize();

            Task t; t.title = QStringLiteral("Algorithms Deep Dive");
            const qint64 taskId = tasks.createTask(t);
            QVERIFY(taskId > 0);

            engine.setMode(TimerMode::Stopwatch);
            engine.setActiveTask(taskId);
            engine.start();
            engine.advanceActiveTimeForTesting(10 * 60 * 1000LL);
            QCOMPARE(engine.elapsedSeconds(), 10 * 60);
            QCOMPARE(engine.stopwatchBreakSeconds(), 0);

            // Pause: study stops, break starts
            engine.pause();
            QCOMPARE(engine.runStatus(), TimerRunStatus::Paused);
            engine.advanceBreakTimeForTesting(5 * 60 * 1000LL);
            QCOMPARE(engine.elapsedSeconds(), 10 * 60);
            QCOMPARE(engine.stopwatchBreakSeconds(), 5 * 60);

            // Resume: break stops, study resumes
            engine.resume();
            QCOMPARE(engine.runStatus(), TimerRunStatus::Running);
            engine.advanceActiveTimeForTesting(10 * 60 * 1000LL);
            QCOMPARE(engine.elapsedSeconds(), 20 * 60);
            QCOMPARE(engine.stopwatchBreakSeconds(), 5 * 60);

            // Pause again right before simulated restart to test persisted break recovery
            engine.pause();
            engine.advanceBreakTimeForTesting(2 * 60 * 1000LL);
            QCOMPARE(engine.stopwatchBreakSeconds(), 7 * 60);
            engine.forcePersistState();
        }

        // Simulate restart & recovery
        {
            DatabaseManager db2(dbPath, QStringLiteral("test_sw_brk2"));
            QVERIFY(db2.initialize());
            TaskRepository tasks2(db2);
            SessionRepository sessions2(db2);
            NorthStarRepository settings2(db2);
            TimerEngine engine2(sessions2, tasks2, settings2);
            engine2.initialize();

            QCOMPARE(engine2.mode(), TimerMode::Stopwatch);
            QCOMPARE(engine2.runStatus(), TimerRunStatus::Paused);
            QCOMPARE(engine2.elapsedSeconds(), 20 * 60);
            QCOMPARE(engine2.stopwatchBreakSeconds(), 7 * 60);

            const qint64 taskId = engine2.activeTaskId();
            engine2.stopStopwatchAndSave();

            const auto saved = sessions2.listRecentStudySessions(10);
            QCOMPARE(saved.size(), 1);
            QCOMPARE(saved[0].actualSeconds, 20 * 60);
            QCOMPARE(saved[0].breakSeconds, 7 * 60);
            QCOMPARE(engine2.todayStudySeconds(), static_cast<qint64>(20 * 60)); // Break time excluded!
            QCOMPARE(tasks2.findById(taskId)->actualSeconds, 20 * 60);
        }
    }
};

QTEST_MAIN(TestTasksAndTimer)
#include "test_tasks_and_timer.moc"

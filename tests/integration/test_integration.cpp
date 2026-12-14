#include <QtTest>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>

#include "core/ApplicationController.h"
#include "ui/mainwindow/MainWindow.h"
#include "ui/logs/LogsPage.h"
#include "widgets/FloatingTimerWidget.h"
#include "utils/TimeUtils.h"

using namespace momentum;

class TestIntegration : public QObject {
    Q_OBJECT
private slots:
    void workflowPomodoroCommitmentsReviewStreak() {
        QTemporaryDir dir;
        ApplicationController app(dir.filePath(QStringLiteral("int1.db")), QStringLiteral("int_conn_1"));
        QString err;
        QVERIFY2(app.initialize(&err), qPrintable(err));

        // 1. Create task
        Task t;
        t.title = QStringLiteral("Implement AVL Tree");
        t.estimatedMinutes = 40;
        const qint64 taskId = app.tasks().createTask(t);
        QVERIFY(taskId > 0);

        // 2. Create & confirm daily commitment
        DailyCommitment dc;
        dc.localDate = timeutil::todayLocalDateStr();
        dc.title = QStringLiteral("Finish AVL Tree");
        dc.taskId = taskId;
        const qint64 dcId = app.commitments().createCommitment(dc);
        QVERIFY(dcId > 0);
        QVERIFY(app.commitments().confirmContractForDate(dc.localDate));

        // 3. Start Pomodoro & reach 30m milestone + complete 40m + 25m more (total 65m >= 60m streak threshold)
        app.timer().setActiveTask(taskId);
        app.timer().setMode(TimerMode::Pomodoro);
        app.timer().start();
        app.timer().advanceActiveTimeForTesting(40 * 60 * 1000LL); // completes 40m focus & triggers 30m milestone

        // Add 25m stopwatch session to exceed 60m daily study requirement
        app.timer().setMode(TimerMode::Stopwatch);
        app.timer().start();
        app.timer().advanceActiveTimeForTesting(25 * 60 * 1000LL);
        app.timer().stopStopwatchAndSave(); // hits 60m milestone too!

        // 5. Verify MP and XP earned
        QVERIFY(app.gamification().mpBalance() >= 25); // 10 (30m) + 15 (60m)
        QVERIFY(app.gamification().totalXp() > 0);

        // 6. Complete task and commitment
        QVERIFY(app.completeTaskAndReward(taskId));
        QVERIFY(app.completeCommitmentAndEvaluate(dcId));

        // 7-8. Complete daily review
        DailyReview rev;
        rev.localDate = dc.localDate;
        rev.completedSummary = QStringLiteral("AVL Tree completed");
        rev.completedCount = 1;
        rev.totalCount = 1;
        QVERIFY(app.submitDailyReview(rev));

        // 9-10. Verify streak qualification & achievements
        QCOMPARE(app.streaks().currentStreak(), 1);
        QVERIFY(app.gamificationRepo().isAchievementUnlocked(QStringLiteral("focus_first")));
        QVERIFY(app.gamificationRepo().isAchievementUnlocked(QStringLiteral("task_1")));
        QVERIFY(app.gamificationRepo().isAchievementUnlocked(QStringLiteral("consistency_first_review")));
        QVERIFY(app.gamificationRepo().isAchievementUnlocked(QStringLiteral("consistency_contract_1")));

        // Verify analytics reflects real data
        const auto sum = app.analytics().buildSummary(AnalyticsRange::Day);
        QCOMPARE(sum.totalFocusedSeconds, 65 * 60);
        QCOMPARE(sum.pomodoroSessions, 1);
        QCOMPARE(sum.stopwatchSessions, 1);
        QCOMPARE(sum.tasksCompleted, 1);
    }

    void floatingWidgetSyncAndContinuity() {
        QTemporaryDir dir;
        ApplicationController app(dir.filePath(QStringLiteral("int2.db")), QStringLiteral("int_conn_2"));
        QVERIFY(app.initialize());

        MainWindow win(app);
        FloatingTimerWidget* fw = win.floatingWidget();
        QVERIFY(fw != nullptr);
        QVERIFY(fw->windowFlags() & Qt::WindowStaysOnTopHint);

        // Full, Compact (~2/3 size), and Icon (36x36) state transitions
        QCOMPARE(fw->widgetState(), FloatingWidgetState::Full);
        fw->setWidgetState(FloatingWidgetState::Compact);
        QVERIFY(fw->isCompact());
        QVERIFY(!fw->isIconOnly());
        QVERIFY(fw->height() <= 36);

        fw->setWidgetState(FloatingWidgetState::Icon);
        QVERIFY(fw->isIconOnly());
        QVERIFY(!fw->isCompact());
        QCOMPARE(fw->size(), QSize(36, 36));

        // Opacity preference applies cleanly
        app.northStarRepo().setSetting(QStringLiteral("widget.opacity"), QStringLiteral("75"));
        fw->applySavedPreferences();
        QVERIFY(qAbs(fw->windowOpacity() - 0.75) < 0.02);

        // Clicking the mere icon restores the Full widget window
        QTest::mouseClick(fw, Qt::LeftButton, Qt::NoModifier, QPoint(18, 18));
        QCOMPARE(fw->widgetState(), FloatingWidgetState::Full);

        // Expanded widget Pomodoro settings drawer expands & persists durations
        QVERIFY(!fw->isSettingsExpanded());
        fw->setSettingsExpanded(true);
        QVERIFY(fw->isSettingsExpanded());
        fw->setSettingsExpanded(false);
        QVERIFY(!fw->isSettingsExpanded());

        // Expanded widget task selector drawer expands & collapses cleanly
        QVERIFY(!fw->isTaskDrawerExpanded());
        fw->setTaskDrawerExpanded(true);
        QVERIFY(fw->isTaskDrawerExpanded());
        fw->setTaskDrawerExpanded(false);
        QVERIFY(!fw->isTaskDrawerExpanded());

        // Start timer via engine and verify hiding floating widget never pauses/stops session
        QCOMPARE(app.northStarRepo().getSetting(QStringLiteral("timer.completion_sound")), QStringLiteral("1"));
        app.timer().setMode(TimerMode::Stopwatch);
        app.timer().start();
        fw->show();
        QCOMPARE(app.timer().runStatus(), TimerRunStatus::Running);
        fw->setWidgetState(FloatingWidgetState::Compact);
        auto* breakLbl = fw->findChild<QLabel*>(QStringLiteral("CompactBreakClock"));
        QVERIFY(breakLbl != nullptr && !breakLbl->isHidden());
        QVERIFY(!breakLbl->text().startsWith(QLatin1String("BRK")));
        auto* toFullBtn = fw->findChild<QPushButton*>(QStringLiteral("CompactToFullBtn"));
        QVERIFY(toFullBtn != nullptr && !toFullBtn->isHidden());

        // Regression test: crossing 1 hour (01:00:00) on Study AND Break timers must expand Compact widget width cleanly
        const int baseCompactW = fw->width();
        app.timer().advanceActiveTimeForTesting(61 * 60 * 1000LL);
        QApplication::processEvents();
        QVERIFY(fw->width() > baseCompactW);
        const int studyHrCompactW = fw->width();
        app.timer().pause();
        app.timer().advanceBreakTimeForTesting(62 * 60 * 1000LL);
        QApplication::processEvents();
        QCOMPARE(breakLbl->text(), QStringLiteral("01:02:00"));
        QVERIFY(fw->width() > studyHrCompactW);
        app.timer().resume();

        toFullBtn->click();
        QCOMPARE(fw->widgetState(), FloatingWidgetState::Full);

        fw->close(); // hides widget
        QVERIFY(!fw->isVisible());
        QCOMPARE(app.timer().runStatus(), TimerRunStatus::Running);
        app.timer().reset();
        app.timer().setMode(TimerMode::Pomodoro);

        // Navigate across Analytics and Logs destinations cleanly & verify Logs table columns/formats
        win.navigateTo(QStringLiteral("analytics"));
        StudySession sampleLog;
        sampleLog.taskTitle = QStringLiteral("Linear Algebra");
        sampleLog.actualSeconds = 600;
        sampleLog.breakSeconds = 120;
        sampleLog.startedAtUtc = QStringLiteral("2026-12-14T06:15:00.000Z");
        sampleLog.endedAtUtc = QStringLiteral("2026-12-14T06:27:00.000Z");
        sampleLog.localDate = QStringLiteral("2026-12-14");
        QVERIFY(app.sessions().insertStudySession(sampleLog) > 0);
        LogsPage logsPage(app);
        auto* tbl = logsPage.findChild<QTableWidget*>();
        QVERIFY(tbl != nullptr);
        QCOMPARE(tbl->columnCount(), 7);
        QCOMPARE(tbl->horizontalHeaderItem(0)->text(), QStringLiteral("Date"));
        QCOMPARE(tbl->horizontalHeaderItem(1)->text(), QStringLiteral("Time"));
        QCOMPARE(tbl->horizontalHeaderItem(2)->text(), QStringLiteral("Study"));
        QCOMPARE(tbl->horizontalHeaderItem(3)->text(), QStringLiteral("Break"));
        QCOMPARE(tbl->rowCount(), 1);
        QCOMPARE(tbl->item(0, 0)->text(), QStringLiteral("14 Dec '26"));
        QVERIFY(tbl->item(0, 1)->text().contains(QLatin1String(" - ")) && tbl->item(0, 1)->text().contains(QLatin1String("(12 mins)")));
        QCOMPARE(tbl->item(0, 2)->text(), QStringLiteral("10m"));
        QCOMPARE(tbl->item(0, 3)->text(), QStringLiteral("2m"));
        win.navigateTo(QStringLiteral("logs"));
        win.navigateTo(QStringLiteral("dashboard"));
    }

    void workflowStopwatchAnalyticsAndRewards() {
        QTemporaryDir dir;
        ApplicationController app(dir.filePath(QStringLiteral("int3.db")), QStringLiteral("int_conn_3"));
        QVERIFY(app.initialize());

        Task t;
        t.title = QStringLiteral("System Design Reading");
        const qint64 taskId = app.tasks().createTask(t);
        QVERIFY(taskId > 0);

        // Start normal stopwatch, record active time, pause/resume, stop
        app.timer().setMode(TimerMode::Stopwatch);
        app.timer().setActiveTask(taskId);
        app.timer().setSessionNotes(QStringLiteral("Chapter 4"));
        app.timer().start();
        app.timer().advanceActiveTimeForTesting(30 * 60 * 1000LL); // 30m -> hits milestone 1 (10 MP, 25 XP)
        app.timer().pause();
        const int pausedSec = app.timer().elapsedSeconds();
        QTest::qWait(80);
        QCOMPARE(app.timer().elapsedSeconds(), pausedSec);
        app.timer().resume();
        app.timer().advanceActiveTimeForTesting(30 * 60 * 1000LL); // 60m -> hits milestone 2 (15 MP, 35 XP)
        app.timer().stopStopwatchAndSave();

        QCOMPARE(app.tasks().findById(taskId)->actualSeconds, 60 * 60);
        QVERIFY(app.gamification().mpBalance() >= 25);

        // Verify analytics reflects actual stopwatch session & series points in hours (Year + Lifetime included)
        const auto sum = app.analytics().buildSummary(AnalyticsRange::Week);
        QCOMPARE(sum.stopwatchSessions, 1);
        QCOMPARE(sum.totalFocusedSeconds, 60 * 60);
        const auto series = app.analytics().buildSeries(AnalyticsRange::Week, AnalyticsMetric::HoursStudied);
        QCOMPARE(series.size(), 7);
        QCOMPARE(series.last().value, 1.0);

        const auto yearSeries = app.analytics().buildSeries(AnalyticsRange::Year, AnalyticsMetric::HoursStudied);
        QCOMPARE(yearSeries.size(), 12);
        QCOMPARE(yearSeries.last().value, 1.0);

        const auto lifeSum = app.analytics().buildSummary(AnalyticsRange::Lifetime);
        QCOMPARE(lifeSum.totalFocusedSeconds, 60 * 60);
        const auto lifeSeries = app.analytics().buildSeries(AnalyticsRange::Lifetime, AnalyticsMetric::HoursStudied);
        QVERIFY(lifeSeries.size() >= 2);
        QCOMPARE(lifeSeries.last().value, 1.0);

        // Grant enough MP to redeem Music session (60 MP) and verify transactional voucher
        QVERIFY(app.gamification().awardEvent(QStringLiteral("bonus_mp"), QStringLiteral("test"), 40, 0, QStringLiteral("Bonus")));
        const auto rewards = app.rewards().listRewards(true);
        QString err;
        auto voucher = app.rewards().redeemReward(rewards[0].id, QString(), &err);
        QVERIFY2(voucher.has_value(), qPrintable(err));
        QCOMPARE(app.rewards().listRedemptions().size(), 1);
    }
};

QTEST_MAIN(TestIntegration)
#include "test_integration.moc"

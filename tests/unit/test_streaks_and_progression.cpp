#include <QtTest>
#include <QTemporaryDir>

#include "database/DatabaseManager.h"
#include "gamification/achievements/AchievementEngine.h"
#include "gamification/boss_battles/BossBattleService.h"
#include "gamification/personal_records/PersonalRecordService.h"
#include "gamification/points/GamificationEngine.h"
#include "gamification/quests/QuestService.h"
#include "gamification/streaks/StreakEngine.h"
#include "repositories/CommitmentRepository.h"
#include "repositories/GamificationRepository.h"
#include "repositories/NorthStarRepository.h"
#include "repositories/ProgressionRepository.h"
#include "repositories/SessionRepository.h"
#include "repositories/TaskRepository.h"
#include "utils/TimeUtils.h"

using namespace momentum;

class TestStreaksAndProgression : public QObject {
    Q_OBJECT
private slots:
    void combinedStreakQualificationRestDaysAndBreaks() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("streak.db")), QStringLiteral("test_streak_1"));
        QVERIFY(db.initialize());

        TaskRepository tasks(db);
        SessionRepository sessions(db);
        CommitmentRepository commitments(db);
        GamificationRepository gamRepo(db);
        NorthStarRepository settings(db);
        ProgressionRepository progRepo(db);
        GamificationEngine gam(db, gamRepo, settings, progRepo);
        StreakEngine streaks(commitments, sessions, gamRepo, settings, gam);
        AchievementEngine achievements(db, gamRepo, sessions, tasks, commitments, progRepo, gam);

        const QDate today = QDate::currentDate();
        const QDate dMinus3 = today.addDays(-3);
        const QDate dMinus2 = today.addDays(-2);
        const QDate dMinus1 = today.addDays(-1);

        auto qualifyDay = [&](const QDate& d, int totalCommits, int doneCommits, int studyMins) -> StreakDayRecord {
            const QString ds = d.toString(Qt::ISODate);
            for (int i = 1; i <= totalCommits; ++i) {
                DailyCommitment c;
                c.localDate = ds;
                c.title = QStringLiteral("Commit %1").arg(i);
                const qint64 cid = commitments.createCommitment(c);
                if (cid <= 0) return {};
                if (i <= doneCommits) {
                    commitments.setCommitmentStatus(cid, QStringLiteral("completed"));
                }
            }
            commitments.confirmContractForDate(ds);

            StudySession ss;
            ss.actualSeconds = studyMins * 60;
            ss.localDate = ds;
            ss.startedAtUtc = QDateTime(d, QTime(10, 0)).toUTC().toString(Qt::ISODateWithMs);
            ss.endedAtUtc = QDateTime(d, QTime(11, 0)).toUTC().toString(Qt::ISODateWithMs);
            sessions.insertStudySession(ss);

            DailyReview rev;
            rev.localDate = ds;
            rev.completedCount = doneCommits;
            rev.totalCount = totalCommits;
            commitments.saveDailyReview(rev);

            return streaks.evaluateDate(d);
        };

        // Day -3: 2/2 commits (100% with <3 commits!), 65m study, review -> Qualifies!
        auto r3 = qualifyDay(dMinus3, 2, 2, 65);
        QVERIFY(r3.qualified);
        QCOMPARE(r3.streakCount, 1);

        // Day -2: Scheduled rest day -> bridges streak at 1 without breaking!
        QVERIFY(streaks.scheduleRestDay(dMinus2, QStringLiteral("rest_day"), QStringLiteral("Recovery")));
        auto r2 = gamRepo.getStreakRecord(dMinus2.toString(Qt::ISODate));
        QVERIFY(r2.has_value());
        QVERIFY(r2->isRestDay);
        QCOMPARE(r2->streakCount, 1);

        // Day -1: Qualifies -> streak becomes 2
        auto r1 = qualifyDay(dMinus1, 1, 1, 60);
        QVERIFY(r1.qualified);
        QCOMPARE(r1.streakCount, 2);

        // Today: 2/3 commits = 66.7% < 80% -> NOT yet qualified even with study & review!
        auto r0 = qualifyDay(today, 3, 2, 70);
        QVERIFY(!r0.qualified);

        // Complete 3rd commitment -> 3/3 = 100% -> Streak hits 3 -> First Steps achievement unlocked & rewarded!
        const auto todayList = commitments.listForDate(today.toString(Qt::ISODate));
        QVERIFY(commitments.setCommitmentStatus(todayList[2].id, QStringLiteral("completed")));
        r0 = streaks.evaluateDate(today);
        QVERIFY(r0.qualified);
        QCOMPARE(r0.streakCount, 3);
        QVERIFY(gamRepo.isAchievementUnlocked(QStringLiteral("streak_3")));
        achievements.evaluateAll(today);
        QVERIFY(gamRepo.hasProcessedEvent(QStringLiteral("ach_reward_streak_3")));

        // Verify permanent achievement remains even if tomorrow breaks!
        auto tomorrowFail = streaks.evaluateDate(today.addDays(1));
        QVERIFY(!tomorrowFail.qualified);
        QVERIFY(gamRepo.isAchievementUnlocked(QStringLiteral("streak_3")));
    }

    void bossBattleComebackQuestsAndRecords() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("boss.db")), QStringLiteral("test_boss"));
        QVERIFY(db.initialize());

        TaskRepository tasks(db);
        SessionRepository sessions(db);
        CommitmentRepository commitments(db);
        GamificationRepository gamRepo(db);
        NorthStarRepository settings(db);
        ProgressionRepository progRepo(db);
        GamificationEngine gam(db, gamRepo, settings, progRepo);
        AchievementEngine achievements(db, gamRepo, sessions, tasks, commitments, progRepo, gam);
        BossBattleService bosses(progRepo, gam, achievements);
        PersonalRecordService records(db, progRepo, gamRepo);
        QuestService quests(db, progRepo, sessions, commitments, gamRepo, gam);

        BossBattle b;
        b.name = QStringLiteral("The Mathematics Mountain");
        b.difficulty = QStringLiteral("Hard");
        BossObjective o1; o1.title = QStringLiteral("Theory notes");
        BossObjective o2; o2.title = QStringLiteral("10 PYQs");
        b.objectives = {o1, o2};
        const qint64 bossId = bosses.createBoss(b);
        QVERIFY(bossId > 0);

        // Cannot complete boss before measurable objectives are finished
        QString err;
        QVERIFY(!bosses.completeBoss(bossId, &err));

        // Simulate abandonment then comeback!
        QVERIFY(bosses.abandonBoss(bossId));
        QVERIFY(bosses.resumeBoss(bossId));

        const auto loaded = bosses.findBoss(bossId);
        QVERIFY(loaded.has_value());
        QVERIFY(bosses.toggleObjective(bossId, loaded->objectives[0].id, true));
        QVERIFY(bosses.toggleObjective(bossId, loaded->objectives[1].id, true));
        QVERIFY2(bosses.completeBoss(bossId, &err), qPrintable(err));

        // Verify boss_1 AND comeback_never_gave_up unlocked!
        QVERIFY(gamRepo.isAchievementUnlocked(QStringLiteral("boss_1")));
        QVERIFY(gamRepo.isAchievementUnlocked(QStringLiteral("comeback_never_gave_up")));

        // Personal records reflect actual boss completion
        records.evaluateAllRecords();
        const auto bossRec = progRepo.getPersonalRecord(QStringLiteral("most_bosses_completed"));
        QVERIFY(bossRec.has_value());
        QCOMPARE(bossRec->currentValue, 1.0);

        // Quests reflect real DB state
        quests.ensureActiveQuests();
        const auto qList = quests.refreshProgressAndClaim();
        QVERIFY(qList.size() >= 7);
    }
};

QTEST_MAIN(TestStreaksAndProgression)
#include "test_streaks_and_progression.moc"

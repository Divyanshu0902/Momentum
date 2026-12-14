#include <QtTest>
#include <QTemporaryDir>

#include "database/DatabaseManager.h"
#include "gamification/consequences/ConsequenceEngine.h"
#include "gamification/points/GamificationEngine.h"
#include "gamification/reminders/ReminderEngine.h"
#include "gamification/rewards/RewardEngine.h"
#include "repositories/GamificationRepository.h"
#include "repositories/NorthStarRepository.h"
#include "repositories/ProgressionRepository.h"
#include "repositories/RewardsConsequenceRepository.h"

using namespace momentum;

class TestGamification : public QObject {
    Q_OBJECT
private slots:
    void mpXpSeparationIdempotencyCapAndNonNegative() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("gam.db")), QStringLiteral("test_gam_1"));
        QVERIFY(db.initialize());

        GamificationRepository gamRepo(db);
        NorthStarRepository settings(db);
        ProgressionRepository progRepo(db);
        GamificationEngine engine(db, gamRepo, settings, progRepo);

        // Award milestone 30m twice with same blockKey -> only awarded once!
        QVERIFY(engine.onStudyMilestoneReached(30, QStringLiteral("day_2026-12-14")));
        QVERIFY(!engine.onStudyMilestoneReached(30, QStringLiteral("day_2026-12-14")));
        QCOMPARE(engine.mpBalance(), 10);
        QCOMPARE(engine.totalXp(), 25);

        // Anti-farming: session < 60s grants 0 XP
        QVERIFY(!engine.onSessionCompleted(QStringLiteral("stopwatch"), 1, 45));
        QCOMPARE(engine.totalXp(), 25);

        // Level progression: reach 200 XP -> Level 2 Apprentice
        QVERIFY(engine.awardEvent(QStringLiteral("ev_xp_boost"), QStringLiteral("test"), 0, 180, QStringLiteral("Test XP")));
        const auto prog = engine.currentProgression();
        QCOMPARE(prog.totalXp, 205);
        QCOMPARE(prog.level, 2);
        QCOMPARE(prog.levelTitle, QStringLiteral("Apprentice"));

        // Daily cap test (default 300 MP/day)
        QVERIFY(engine.awardEvent(QStringLiteral("ev_big_mp"), QStringLiteral("test"), 500, 0, QStringLiteral("Big MP")));
        QCOMPARE(engine.mpBalance(), 300); // 10 + 290 capped at 300

        // Deduct more than balance -> clamped at 0 MP, XP untouched!
        const int deducted = engine.deductMp(QStringLiteral("deduct_1"), 999, QStringLiteral("Clamp check"));
        QCOMPARE(deducted, 300);
        QCOMPARE(engine.mpBalance(), 0);
        QCOMPARE(engine.totalXp(), 205);
    }

    void rewardRedemptionAndConsequenceCaps() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("rew.db")), QStringLiteral("test_gam_2"));
        QVERIFY(db.initialize());

        GamificationRepository gamRepo(db);
        NorthStarRepository settings(db);
        ProgressionRepository progRepo(db);
        RewardsConsequenceRepository rcRepo(db);
        GamificationEngine gam(db, gamRepo, settings, progRepo);
        RewardEngine rewards(db, rcRepo, gam);
        ConsequenceEngine consequences(rcRepo, settings, gam);

        // Grant 100 MP
        QVERIFY(gam.awardEvent(QStringLiteral("seed_mp"), QStringLiteral("test"), 100, 50, QStringLiteral("Seed")));

        const auto catalog = rewards.listRewards(true);
        QVERIFY(catalog.size() >= 3); // Music 60, Web-series 120, Movie 250

        // Music session costs 60 MP -> succeeds; Movie night (250 MP) -> fails
        QString err;
        auto v1 = rewards.redeemReward(catalog[0].id, QStringLiteral("idem_redeem_1"), &err);
        QVERIFY2(v1.has_value(), qPrintable(err));
        QCOMPARE(gam.mpBalance(), 40);

        // Duplicate idempotency key blocked
        auto dup = rewards.redeemReward(catalog[0].id, QStringLiteral("idem_redeem_1"), &err);
        QVERIFY(!dup.has_value());
        QCOMPARE(gam.mpBalance(), 40);

        // Insufficient MP check
        auto expensive = rewards.redeemReward(catalog[2].id, QString(), &err);
        QVERIFY(!expensive.has_value());
        QCOMPARE(gam.mpBalance(), 40);

        // Adaptive consequences escalate but cap at Level 3, and respect valid reasons
        const auto validAssess = consequences.assessEscalation(true, false);
        QCOMPARE(validAssess.level, 0);
        QCOMPARE(validAssess.suggestedMpDeduction, 0);

        for (int i = 0; i < 5; ++i) {
            auto rec = consequences.applyConsequence(QStringLiteral("abandon_commitment"),
                                                     QStringLiteral("Test unexplained %1").arg(i),
                                                     QStringLiteral("15m restart"),
                                                     false, false, true);
            QVERIFY(rec.escalationLevel <= 3);
        }
        QVERIFY(gam.mpBalance() >= 0);

        // Digital detox override logged transparently
        const qint64 detoxId = consequences.createDetoxContract(QStringLiteral("No Shorts"), QStringLiteral("YouTube Shorts"), 2);
        QVERIFY(detoxId > 0);
        QVERIFY(consequences.emergencyOverrideDetox(detoxId, QStringLiteral("Needed tutorial")));
        QCOMPARE(consequences.listDetoxContracts().first().overrideCount, 1);

        // Physical challenge safety guard: blocked when pain/fatigue reported
        const auto phys = consequences.listPhysicalChallenges();
        QVERIFY(!phys.isEmpty());
        QVERIFY(!consequences.completePhysicalChallenge(phys[0].id, true));
        QVERIFY(consequences.completePhysicalChallenge(phys[0].id, false));
    }

    void reminderPriorityAndQuietHours() {
        QTemporaryDir dir;
        DatabaseManager db(dir.filePath(QStringLiteral("rem.db")), QStringLiteral("test_rem"));
        QVERIFY(db.initialize());
        NorthStarRepository repo(db);
        ReminderEngine rem(repo);

        // Quiet hours 23..6
        QVERIFY(rem.isWithinQuietHours(0));
        QVERIFY(rem.isWithinQuietHours(23));
        QVERIFY(!rem.isWithinQuietHours(14));

        // Personal reminder overrides built-in reminders
        repo.setSetting(QStringLiteral("reminders.quiet_start_hour"), QStringLiteral("0"));
        repo.setSetting(QStringLiteral("reminders.quiet_end_hour"), QStringLiteral("0"));
        const qint64 rId = repo.createReminder(QStringLiteral("Overcoming procrastination"), QStringLiteral("My custom personal reminder!"));
        QVERIFY(rId > 0);
        const QString picked = rem.selectMessage(ReminderTrigger::SessionStart);
        QCOMPARE(picked, QStringLiteral("My custom personal reminder!"));
    }
};

QTEST_MAIN(TestGamification)
#include "test_gamification.moc"

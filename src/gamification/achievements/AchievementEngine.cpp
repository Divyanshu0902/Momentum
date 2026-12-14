#include "AchievementEngine.h"
#include "../../utils/TimeUtils.h"

#include <QSqlQuery>

namespace momentum {

AchievementEngine::AchievementEngine(DatabaseManager& db,
                                     GamificationRepository& gamificationRepo,
                                     SessionRepository& sessionRepo,
                                     TaskRepository& taskRepo,
                                     CommitmentRepository& commitmentRepo,
                                     ProgressionRepository& progressionRepo,
                                     GamificationEngine& gamification,
                                     QObject* parent)
    : QObject(parent),
      m_db(db),
      m_repo(gamificationRepo),
      m_sessions(sessionRepo),
      m_tasks(taskRepo),
      m_commitments(commitmentRepo),
      m_progression(progressionRepo),
      m_gamification(gamification) {}

QList<Achievement> AchievementEngine::allAchievements() const {
    return m_repo.listAllAchievements();
}

void AchievementEngine::tryUnlock(const QString& code, const QList<Achievement>& catalog, QList<Achievement>& newlyUnlocked) {
    if (m_repo.isAchievementUnlocked(code)) return;
    if (!m_repo.unlockAchievement(code)) return;

    for (auto a : catalog) {
        if (a.code == code) {
            a.unlocked = true;
            a.unlockedAtUtc = timeutil::nowUtcIso();
            if (a.mpReward > 0 || a.xpReward > 0) {
                m_gamification.awardEvent(QStringLiteral("ach_reward_%1").arg(code),
                                          QStringLiteral("achievement_unlocked"),
                                          a.mpReward,
                                          a.xpReward,
                                          QStringLiteral("Achievement unlocked: %1").arg(a.name),
                                          QStringLiteral("achievement"),
                                          0,
                                          QString(),
                                          true);
            }
            TimelineEvent tev;
            tev.eventKey = QStringLiteral("timeline_ach_%1").arg(code);
            tev.category = (a.category == QLatin1String("Streaks")) ? QStringLiteral("Streaks") : QStringLiteral("Achievements");
            tev.title = QStringLiteral("Achievement: %1").arg(a.name);
            tev.description = a.description;
            m_progression.insertTimelineEvent(tev);

            newlyUnlocked.append(a);
            emit achievementUnlocked(a);
            break;
        }
    }
}

QList<Achievement> AchievementEngine::evaluateAll(const QDate& referenceDate) {
    QList<Achievement> newlyUnlocked;
    const auto catalog = m_repo.listAllAchievements();

    // 1. Focus sessions count
    const int sessionCount = m_sessions.countCompletedStudyAndFocusSessionsTotal();
    if (sessionCount >= 1) tryUnlock(QStringLiteral("focus_first"), catalog, newlyUnlocked);
    if (sessionCount >= 10) tryUnlock(QStringLiteral("focus_10"), catalog, newlyUnlocked);
    if (sessionCount >= 50) tryUnlock(QStringLiteral("focus_50"), catalog, newlyUnlocked);

    // 2. Tasks completed count
    int completedTasks = 0;
    {
        QSqlQuery q(m_db.database());
        q.exec(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE status = 'completed'"));
        if (q.next()) completedTasks = q.value(0).toInt();
    }
    if (completedTasks >= 1) tryUnlock(QStringLiteral("task_1"), catalog, newlyUnlocked);
    if (completedTasks >= 25) tryUnlock(QStringLiteral("task_25"), catalog, newlyUnlocked);
    if (completedTasks >= 100) {
        tryUnlock(QStringLiteral("task_100"), catalog, newlyUnlocked);
        TimelineEvent tev;
        tev.eventKey = QStringLiteral("first_100_tasks");
        tev.category = QStringLiteral("Achievements");
        tev.title = QStringLiteral("First 100 Completed Tasks");
        tev.description = QStringLiteral("Reached 100 completed tasks.");
        m_progression.insertTimelineEvent(tev);
    }

    // 3. Daily reviews & contracts
    {
        QSqlQuery q(m_db.database());
        q.exec(QStringLiteral("SELECT COUNT(*) FROM daily_reviews"));
        if (q.next() && q.value(0).toInt() >= 1) {
            tryUnlock(QStringLiteral("consistency_first_review"), catalog, newlyUnlocked);
        }
    }

    const QString refStr = referenceDate.toString(Qt::ISODate);
    const auto todayCommitments = m_commitments.listForDate(refStr);
    if (!todayCommitments.isEmpty()) {
        int confirmed = 0;
        int done = 0;
        for (const auto& c : todayCommitments) {
            if (!c.confirmedAtUtc.isEmpty()) {
                ++confirmed;
                if (c.status == QLatin1String("completed")) ++done;
            }
        }
        if (confirmed > 0 && done == confirmed) {
            tryUnlock(QStringLiteral("consistency_contract_1"), catalog, newlyUnlocked);
            m_gamification.onDailyContractCompleted(refStr);
        }
    }

    // 4. Bosses
    const int bossesDone = m_progression.countCompletedBosses();
    if (bossesDone >= 1) tryUnlock(QStringLiteral("boss_1"), catalog, newlyUnlocked);
    if (bossesDone >= 5) tryUnlock(QStringLiteral("boss_5"), catalog, newlyUnlocked);

    // 5. Levels
    const auto prog = m_gamification.currentProgression();
    if (prog.level >= 4) tryUnlock(QStringLiteral("level_4"), catalog, newlyUnlocked);
    if (prog.level >= 7) tryUnlock(QStringLiteral("level_7"), catalog, newlyUnlocked);

    // 6. Personal records
    for (const auto& rec : m_progression.listPersonalRecords()) {
        if (rec.currentValue > 0.0) {
            tryUnlock(QStringLiteral("record_first"), catalog, newlyUnlocked);
            break;
        }
    }

    // 7. Streaks & Comeback achievements!
    const auto streakHist = m_repo.listStreakRecords(90); // ordered DESC by local_date
    // Check if there was a prior missed/unqualified day followed by recovery!
    bool sawRecentBreak = false;
    int recoveryQualifiedDays = 0;
    for (int i = 0; i < streakHist.size(); ++i) {
        const auto& r = streakHist[i];
        if (r.qualified) {
            ++recoveryQualifiedDays;
        } else if (!r.isRestDay && !r.isEmergencyPause && i > 0) {
            // An earlier day failed qualification while later days qualified
            sawRecentBreak = true;
            break;
        } else if (!r.isRestDay && !r.isEmergencyPause && i == 0) {
            // Today itself not qualified yet; check previous day
            continue;
        }
    }

    // "Back on Track": Complete a commitment after a missed day
    {
        bool hadMissedDayBefore = false;
        for (const auto& r : streakHist) {
            if (r.localDate < refStr && !r.qualified && !r.isRestDay && !r.isEmergencyPause) {
                hadMissedDayBefore = true;
                break;
            }
        }
        if (hadMissedDayBefore) {
            for (const auto& c : todayCommitments) {
                if (c.status == QLatin1String("completed")) {
                    tryUnlock(QStringLiteral("comeback_back_on_track"), catalog, newlyUnlocked);
                    break;
                }
            }
        }
    }

    if (sawRecentBreak && recoveryQualifiedDays >= 3) {
        tryUnlock(QStringLiteral("comeback_the_return"), catalog, newlyUnlocked);
    }
    if (sawRecentBreak && recoveryQualifiedDays >= 7) {
        tryUnlock(QStringLiteral("comeback_resilience"), catalog, newlyUnlocked);
    }

    // "Second Wind": Current week's qualifying days > previous week's qualifying days when previous week had <= 2 qualifying days
    {
        const QDate thisMonday = referenceDate.addDays(-(referenceDate.dayOfWeek() - 1));
        const QDate prevMonday = thisMonday.addDays(-7);
        int thisWeekQual = 0;
        int prevWeekQual = 0;
        for (const auto& r : streakHist) {
            if (!r.qualified) continue;
            QDate d = QDate::fromString(r.localDate, Qt::ISODate);
            if (d >= thisMonday && d <= thisMonday.addDays(6)) ++thisWeekQual;
            else if (d >= prevMonday && d <= prevMonday.addDays(6)) ++prevWeekQual;
        }
        if (prevWeekQual <= 2 && thisWeekQual >= prevWeekQual + 2) {
            // Ensure previous week actually had tracked activity or missed records
            int prevWeekTracked = 0;
            for (const auto& r : streakHist) {
                QDate d = QDate::fromString(r.localDate, Qt::ISODate);
                if (d >= prevMonday && d <= prevMonday.addDays(6)) ++prevWeekTracked;
            }
            if (prevWeekTracked > 0) {
                tryUnlock(QStringLiteral("comeback_second_wind"), catalog, newlyUnlocked);
            }
        }
    }

    // Check streak milestone codes (grant reward/timeline/toast even if StreakEngine already unlocked the DB row)
    const int longest = qMax(m_repo.longestHistoricalStreak(), m_repo.listStreakRecords(1).isEmpty() ? 0 : m_repo.listStreakRecords(1).first().streakCount);
    const int thresholds[] = {3, 7, 14, 21, 30, 60, 90, 180, 365};
    const char* codes[] = {"streak_3", "streak_7", "streak_14", "streak_21", "streak_30", "streak_60", "streak_90", "streak_180", "streak_365"};
    for (int i = 0; i < 9; ++i) {
        if (longest >= thresholds[i]) {
            const QString code = QString::fromUtf8(codes[i]);
            if (!m_repo.isAchievementUnlocked(code)) {
                tryUnlock(code, catalog, newlyUnlocked);
            } else if (!m_repo.hasProcessedEvent(QStringLiteral("ach_reward_%1").arg(code))) {
                for (auto a : catalog) {
                    if (a.code == code) {
                        a.unlocked = true;
                        a.unlockedAtUtc = timeutil::nowUtcIso();
                        m_gamification.awardEvent(QStringLiteral("ach_reward_%1").arg(code),
                                                  QStringLiteral("achievement_unlocked"),
                                                  a.mpReward,
                                                  a.xpReward,
                                                  QStringLiteral("Achievement unlocked: %1").arg(a.name),
                                                  QStringLiteral("achievement"),
                                                  0,
                                                  QString(),
                                                  true);
                        TimelineEvent tev;
                        tev.eventKey = QStringLiteral("timeline_ach_%1").arg(code);
                        tev.category = QStringLiteral("Streaks");
                        tev.title = QStringLiteral("Achievement: %1").arg(a.name);
                        tev.description = a.description;
                        m_progression.insertTimelineEvent(tev);
                        newlyUnlocked.append(a);
                        emit achievementUnlocked(a);
                        break;
                    }
                }
            }
        }
    }

    return newlyUnlocked;
}

bool AchievementEngine::triggerBossResumedAndCompleted() {
    QList<Achievement> newly;
    const auto catalog = m_repo.listAllAchievements();
    tryUnlock(QStringLiteral("comeback_never_gave_up"), catalog, newly);
    return !newly.isEmpty();
}

} // namespace momentum

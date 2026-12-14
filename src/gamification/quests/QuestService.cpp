#include "QuestService.h"
#include "../../utils/TimeUtils.h"

#include <QSqlQuery>

namespace momentum {

QuestService::QuestService(DatabaseManager& db,
                           ProgressionRepository& progression,
                           SessionRepository& sessions,
                           CommitmentRepository& commitments,
                           GamificationRepository& gamRepo,
                           GamificationEngine& gamification,
                           QObject* parent)
    : QObject(parent),
      m_db(db),
      m_progression(progression),
      m_sessions(sessions),
      m_commitments(commitments),
      m_gamRepo(gamRepo),
      m_gamification(gamification) {}

void QuestService::ensureActiveQuests() {
    const QString today = timeutil::todayLocalDateStr();
    const QString weekStart = timeutil::weekStartLocalDateStr();
    const auto existing = m_progression.listQuests();

    auto findCode = [&](const QString& code) -> const Quest* {
        for (const auto& q : existing) {
            if (q.code == code) return &q;
        }
        return nullptr;
    };

    struct QuestTemplate {
        const char* code; const char* scope; const char* title; const char* desc;
        const char* metric; int target; int mp; int xp;
    };
    const QuestTemplate templates[] = {
        {"daily_study_2h", "daily", "Two Hours of Focus", "Accumulate 120 minutes of active non-break study today.", "study_minutes", 120, 15, 45},
        {"daily_commitments_done", "daily", "Keep Today's Priorities", "Complete your confirmed priority commitments today.", "priority_tasks", 3, 20, 50},
        {"daily_review_done", "daily", "Evening Reflection", "Complete today's daily review.", "daily_review", 1, 10, 30},
        {"daily_distraction_review", "daily", "Clear Distraction Inbox", "Review any captured distractions from today.", "distractions_reviewed", 1, 10, 25},
        {"weekly_study_12h", "weekly", "12-Hour Deep Work Week", "Accumulate 720 minutes (12 hours) of active study this week.", "study_minutes", 720, 45, 140},
        {"weekly_streak_5d", "weekly", "Five Qualifying Days", "Qualify at least 5 streak days this week.", "streak_days", 5, 35, 110},
        {"weekly_review_done", "weekly", "Weekly Strategy Review", "Complete your weekly review for this week.", "weekly_review", 1, 20, 60}
    };

    for (const auto& t : templates) {
        const QString period = (QLatin1String(t.scope) == QLatin1String("daily")) ? today : weekStart;
        const Quest* cur = findCode(QString::fromUtf8(t.code));
        if (!cur || cur->periodKey != period) {
            Quest q;
            q.code = QString::fromUtf8(t.code);
            q.scope = QString::fromUtf8(t.scope);
            q.title = QString::fromUtf8(t.title);
            q.description = QString::fromUtf8(t.desc);
            q.metricType = QString::fromUtf8(t.metric);
            q.targetValue = t.target;
            q.currentValue = 0;
            q.mpReward = t.mp;
            q.xpReward = t.xp;
            q.periodKey = period;
            q.isCompleted = false;
            q.rewardClaimed = false;
            q.isEnabled = cur ? cur->isEnabled : true;
            m_progression.upsertQuest(q);
        }
    }
}

QList<Quest> QuestService::refreshProgressAndClaim() {
    ensureActiveQuests();
    const QString today = timeutil::todayLocalDateStr();
    const QString weekStart = timeutil::weekStartLocalDateStr();
    const QString weekEnd = QDate::fromString(weekStart, Qt::ISODate).addDays(6).toString(Qt::ISODate);

    const int todayStudyMins = static_cast<int>(m_sessions.totalActiveStudySecondsForDate(today) / 60);

    // Weekly study mins
    int weekStudyMins = 0;
    {
        QSqlQuery q(m_db.database());
        q.prepare(QStringLiteral(
            "SELECT (SELECT COALESCE(SUM(actual_seconds), 0) FROM focus_sessions WHERE mode = 'focus' AND local_date >= ? AND local_date <= ?) + "
            "(SELECT COALESCE(SUM(actual_seconds), 0) FROM study_sessions WHERE local_date >= ? AND local_date <= ?)"));
        q.addBindValue(weekStart);
        q.addBindValue(weekEnd);
        q.addBindValue(weekStart);
        q.addBindValue(weekEnd);
        if (q.exec() && q.next()) weekStudyMins = static_cast<int>(q.value(0).toLongLong() / 60);
    }

    // Priority commitments completed today
    int todayCommitDone = 0;
    int todayCommitTarget = 3;
    const auto todayCommits = m_commitments.listForDate(today);
    if (!todayCommits.isEmpty()) {
        todayCommitTarget = todayCommits.size();
        for (const auto& c : todayCommits) {
            if (c.status == QLatin1String("completed")) ++todayCommitDone;
        }
    }

    const int dailyRevDone = m_commitments.getDailyReview(today).has_value() ? 1 : 0;
    const int weeklyRevDone = m_commitments.getWeeklyReview(weekStart).has_value() ? 1 : 0;

    int distractionsReviewedToday = 0;
    {
        QSqlQuery q(m_db.database());
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM distractions WHERE local_date = ? AND is_reviewed = 1"));
        q.addBindValue(today);
        if (q.exec() && q.next()) distractionsReviewedToday = q.value(0).toInt();
    }

    int weekQualifiedDays = 0;
    {
        QSqlQuery q(m_db.database());
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM streak_records WHERE local_date >= ? AND local_date <= ? AND qualified = 1"));
        q.addBindValue(weekStart);
        q.addBindValue(weekEnd);
        if (q.exec() && q.next()) weekQualifiedDays = q.value(0).toInt();
    }

    auto quests = m_progression.listQuests();
    for (auto& qt : quests) {
        if (!qt.isEnabled) continue;
        int curVal = 0;
        int target = qt.targetValue;
        if (qt.code == QLatin1String("daily_study_2h")) curVal = todayStudyMins;
        else if (qt.code == QLatin1String("daily_commitments_done")) {
            curVal = todayCommitDone;
            target = qMax(1, todayCommitTarget);
            qt.targetValue = target;
            m_progression.upsertQuest(qt);
        }
        else if (qt.code == QLatin1String("daily_review_done")) curVal = dailyRevDone;
        else if (qt.code == QLatin1String("daily_distraction_review")) curVal = distractionsReviewedToday;
        else if (qt.code == QLatin1String("weekly_study_12h")) curVal = weekStudyMins;
        else if (qt.code == QLatin1String("weekly_streak_5d")) curVal = weekQualifiedDays;
        else if (qt.code == QLatin1String("weekly_review_done")) curVal = weeklyRevDone;

        const bool completed = curVal >= target;
        qt.currentValue = curVal;
        qt.isCompleted = completed;
        m_progression.updateQuestProgress(qt.code, qt.periodKey, curVal, completed);

        if (completed && !qt.rewardClaimed) {
            // Note: do not double-reward daily_review or weekly_review directly if already rewarded in GamificationEngine;
            // Quest rewards are distinct bonus rewards keyed per quest+period!
            const QString evId = QStringLiteral("quest_%1_%2").arg(qt.code, qt.periodKey);
            if (m_gamification.awardEvent(evId, QStringLiteral("quest_completed"), qt.mpReward, qt.xpReward,
                                          QStringLiteral("Quest completed: %1").arg(qt.title), QStringLiteral("quest"), qt.id)) {
                m_progression.markQuestRewardClaimed(qt.code, qt.periodKey);
                qt.rewardClaimed = true;
            }
        }
    }

    emit questsUpdated();
    return m_progression.listQuests();
}

QList<Quest> QuestService::listQuests() const {
    return m_progression.listQuests();
}

bool QuestService::setQuestEnabled(const QString& code, bool enabled) {
    QSqlQuery q(m_db.database());
    q.prepare(QStringLiteral("UPDATE quests SET is_enabled = ? WHERE code = ?"));
    q.addBindValue(enabled ? 1 : 0);
    q.addBindValue(code);
    const bool ok = q.exec() && q.numRowsAffected() > 0;
    if (ok) emit questsUpdated();
    return ok;
}

} // namespace momentum

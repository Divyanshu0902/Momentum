#include "GamificationEngine.h"
#include "../../utils/TimeUtils.h"

namespace momentum {

GamificationEngine::GamificationEngine(DatabaseManager& db,
                                       GamificationRepository& repo,
                                       NorthStarRepository& settings,
                                       ProgressionRepository& progression,
                                       QObject* parent)
    : QObject(parent),
      m_db(db),
      m_repo(repo),
      m_settings(settings),
      m_progression(progression) {}

int GamificationEngine::dailyMpCap() const {
    return qMax(10, m_settings.getIntSetting(QStringLiteral("gamification.daily_mp_cap"), 300));
}

int GamificationEngine::mpBalance() const {
    return m_repo.currentMpBalance();
}

int GamificationEngine::totalXp() const {
    return m_repo.currentTotalXp();
}

int GamificationEngine::levelForXp(int xp, QString* titleOut, int* currentMinOut, int* nextMinOut) const {
    const auto levels = m_repo.listLevelDefs();
    int lvl = 1;
    QString title = QStringLiteral("Beginner");
    int curMin = 0;
    int nextMin = 0;

    for (int i = 0; i < levels.size(); ++i) {
        if (xp >= levels[i].minXp) {
            lvl = levels[i].level;
            title = levels[i].title;
            curMin = levels[i].minXp;
            nextMin = (i + 1 < levels.size()) ? levels[i + 1].minXp : levels[i].minXp;
        }
    }
    if (titleOut) *titleOut = title;
    if (currentMinOut) *currentMinOut = curMin;
    if (nextMinOut) *nextMinOut = nextMin;
    return lvl;
}

UserProgression GamificationEngine::currentProgression() const {
    UserProgression p;
    p.totalXp = m_repo.currentTotalXp();
    p.mpBalance = m_repo.currentMpBalance();
    p.mpEarnedToday = m_repo.mpEarnedOnDate(timeutil::todayLocalDateStr());
    p.level = levelForXp(p.totalXp, &p.levelTitle, &p.currentLevelMinXp, &p.nextLevelMinXp);
    return p;
}

bool GamificationEngine::awardEvent(const QString& eventId,
                                    const QString& eventType,
                                    int mpAmount,
                                    int xpAmount,
                                    const QString& description,
                                    const QString& relatedType,
                                    qint64 relatedId,
                                    const QString& localDate,
                                    bool bypassDailyCap) {
    if (eventId.isEmpty()) return false;
    const QString dateStr = localDate.isEmpty() ? timeutil::todayLocalDateStr() : localDate;

    DatabaseTransaction tx(m_db.database());
    if (m_repo.hasProcessedEvent(eventId)) {
        return false;
    }
    if (!m_repo.markEventProcessed(eventId, eventType)) {
        return false;
    }

    int grantedMp = qMax(0, mpAmount);
    if (grantedMp > 0 && !bypassDailyCap) {
        const int cap = dailyMpCap();
        const int earnedToday = m_repo.mpEarnedOnDate(dateStr);
        const int remainingCap = qMax(0, cap - earnedToday);
        grantedMp = qMin(grantedMp, remainingCap);
    }

    if (grantedMp > 0) {
        PointsTransaction ptx;
        ptx.eventId = eventId;
        ptx.txType = QStringLiteral("earn");
        ptx.amount = grantedMp;
        ptx.balanceAfter = m_repo.currentMpBalance() + grantedMp;
        ptx.description = description;
        ptx.relatedType = relatedType;
        ptx.relatedId = relatedId;
        ptx.createdAtUtc = timeutil::nowUtcIso();
        ptx.localDate = dateStr;
        if (!m_repo.insertPointsTransaction(ptx)) {
            return false;
        }
    }

    const int oldXp = m_repo.currentTotalXp();
    const int oldLevel = levelForXp(oldXp);
    const int grantedXp = qMax(0, xpAmount);
    if (grantedXp > 0) {
        XpTransaction xtx;
        xtx.eventId = eventId;
        xtx.amount = grantedXp;
        xtx.totalXpAfter = oldXp + grantedXp;
        xtx.description = description;
        xtx.relatedType = relatedType;
        xtx.relatedId = relatedId;
        xtx.createdAtUtc = timeutil::nowUtcIso();
        if (!m_repo.insertXpTransaction(xtx)) {
            return false;
        }
    }

    if (!tx.commit()) return false;

    const auto prog = currentProgression();
    if (prog.level > oldLevel) {
        TimelineEvent tev;
        tev.eventKey = QStringLiteral("level_up_%1").arg(prog.level);
        tev.category = QStringLiteral("Achievements");
        tev.title = QStringLiteral("Reached Level %1: %2").arg(prog.level).arg(prog.levelTitle);
        tev.description = QStringLiteral("Accumulated %1 permanent XP.").arg(prog.totalXp);
        m_progression.insertTimelineEvent(tev);
        emit leveledUp(prog.level, prog.levelTitle);
    }
    if (grantedMp > 0 || grantedXp > 0) {
        emit rewardGranted(grantedMp, grantedXp, description);
    }
    emit progressionUpdated(prog);
    return true;
}

int GamificationEngine::configuredMpForMilestone(int minutes) const {
    switch (minutes) {
    case 30:  return m_settings.getIntSetting(QStringLiteral("gamification.mp_milestone_30"), 10);
    case 60:  return m_settings.getIntSetting(QStringLiteral("gamification.mp_milestone_60"), 15);
    case 90:  return m_settings.getIntSetting(QStringLiteral("gamification.mp_milestone_90"), 20);
    case 120: return m_settings.getIntSetting(QStringLiteral("gamification.mp_milestone_120"), 25);
    case 180: return m_settings.getIntSetting(QStringLiteral("gamification.mp_milestone_180"), 30);
    case 240: return m_settings.getIntSetting(QStringLiteral("gamification.mp_milestone_240"), 40);
    default:  return 10;
    }
}

bool GamificationEngine::onStudyMilestoneReached(int milestoneMinutes, const QString& blockKey, const QString& localDate) {
    const int mp = configuredMpForMilestone(milestoneMinutes);
    int xp = 25;
    if (milestoneMinutes >= 240) xp = 110;
    else if (milestoneMinutes >= 180) xp = 80;
    else if (milestoneMinutes >= 120) xp = 60;
    else if (milestoneMinutes >= 90) xp = 45;
    else if (milestoneMinutes >= 60) xp = 35;

    const QString eventId = QStringLiteral("study_milestone_%1_%2").arg(blockKey).arg(milestoneMinutes);
    return awardEvent(eventId,
                      QStringLiteral("study_milestone"),
                      mp,
                      xp,
                      QStringLiteral("%1-minute active study milestone").arg(milestoneMinutes),
                      QStringLiteral("milestone"),
                      milestoneMinutes,
                      localDate);
}

bool GamificationEngine::onSessionCompleted(const QString& sessionType, qint64 sessionId, int actualStudySeconds, const QString& localDate) {
    // Anti-farming: sessions under 60 seconds earn 0 XP.
    // Study MP is awarded at cumulative milestones to prevent double-counting.
    if (actualStudySeconds < 60 || sessionId <= 0) return false;
    const int xp = qBound(5, actualStudySeconds / 120, 60); // 1 XP per 2 active minutes, min 5 for >=1m, capped at 60 per session
    const QString eventId = QStringLiteral("session_xp_%1_%2").arg(sessionType).arg(sessionId);
    const bool ok = awardEvent(eventId,
                               QStringLiteral("session_completed"),
                               0,
                               xp,
                               QStringLiteral("Completed %1 min %2 session").arg(actualStudySeconds / 60).arg(sessionType),
                               sessionType,
                               sessionId,
                               localDate);
    if (ok) {
        TimelineEvent tev;
        tev.eventKey = QStringLiteral("first_focus_session");
        tev.category = QStringLiteral("Focus");
        tev.title = QStringLiteral("First Focus Session Logged");
        tev.description = QStringLiteral("Took the first concrete step in Momentum.");
        m_progression.insertTimelineEvent(tev);
    }
    return ok;
}

bool GamificationEngine::onTaskCompleted(qint64 taskId, const QString& taskTitle, const QString& localDate) {
    if (taskId <= 0) return false;
    const int mp = m_settings.getIntSetting(QStringLiteral("gamification.mp_task_complete"), 15);
    const QString eventId = QStringLiteral("task_complete_%1").arg(taskId);
    return awardEvent(eventId,
                      QStringLiteral("task_completed"),
                      mp,
                      30,
                      QStringLiteral("Completed task: %1").arg(taskTitle),
                      QStringLiteral("task"),
                      taskId,
                      localDate);
}

bool GamificationEngine::onDailyContractCompleted(const QString& localDate) {
    const QString d = localDate.isEmpty() ? timeutil::todayLocalDateStr() : localDate;
    const int mp = m_settings.getIntSetting(QStringLiteral("gamification.mp_daily_contract"), 25);
    return awardEvent(QStringLiteral("daily_contract_%1").arg(d),
                      QStringLiteral("daily_contract_completed"),
                      mp,
                      50,
                      QStringLiteral("Completed Daily Commitment Contract (%1)").arg(d),
                      QStringLiteral("daily_contract"),
                      0,
                      d);
}

bool GamificationEngine::onDailyReviewCompleted(const QString& localDate) {
    const QString d = localDate.isEmpty() ? timeutil::todayLocalDateStr() : localDate;
    const int mp = m_settings.getIntSetting(QStringLiteral("gamification.mp_daily_review"), 10);
    return awardEvent(QStringLiteral("daily_review_%1").arg(d),
                      QStringLiteral("daily_review_completed"),
                      mp,
                      25,
                      QStringLiteral("Completed Daily Review (%1)").arg(d),
                      QStringLiteral("daily_review"),
                      0,
                      d);
}

bool GamificationEngine::onStreakDayQualified(const QString& localDate, int streakCount) {
    const QString d = localDate.isEmpty() ? timeutil::todayLocalDateStr() : localDate;
    const int mp = m_settings.getIntSetting(QStringLiteral("gamification.mp_streak_day"), 10);
    return awardEvent(QStringLiteral("streak_day_%1").arg(d),
                      QStringLiteral("streak_day_qualified"),
                      mp,
                      30,
                      QStringLiteral("Qualifying streak day #%1 (%2)").arg(streakCount).arg(d),
                      QStringLiteral("streak"),
                      streakCount,
                      d);
}

bool GamificationEngine::onWeeklyReviewCompleted(const QString& weekStartDate) {
    const int mp = m_settings.getIntSetting(QStringLiteral("gamification.mp_weekly_review"), 20);
    return awardEvent(QStringLiteral("weekly_review_%1").arg(weekStartDate),
                      QStringLiteral("weekly_review_completed"),
                      mp,
                      60,
                      QStringLiteral("Completed Weekly Review (%1)").arg(weekStartDate),
                      QStringLiteral("weekly_review"),
                      0);
}

bool GamificationEngine::spendMp(const QString& eventId, int amount, const QString& description, const QString& relatedType, qint64 relatedId) {
    if (amount <= 0 || eventId.isEmpty()) return false;
    DatabaseTransaction tx(m_db.database());
    if (m_repo.hasProcessedEvent(eventId)) return false;

    const int bal = m_repo.currentMpBalance();
    if (bal < amount) return false;

    if (!m_repo.markEventProcessed(eventId, QStringLiteral("reward_spend"))) return false;

    PointsTransaction ptx;
    ptx.eventId = eventId;
    ptx.txType = QStringLiteral("spend");
    ptx.amount = -amount;
    ptx.balanceAfter = bal - amount;
    ptx.description = description;
    ptx.relatedType = relatedType;
    ptx.relatedId = relatedId;
    ptx.createdAtUtc = timeutil::nowUtcIso();
    ptx.localDate = timeutil::todayLocalDateStr();
    if (!m_repo.insertPointsTransaction(ptx)) return false;

    if (!tx.commit()) return false;
    emit progressionUpdated(currentProgression());
    return true;
}

int GamificationEngine::deductMp(const QString& eventId, int requestedDeduction, const QString& description, const QString& relatedType, qint64 relatedId, const QString& localDate) {
    if (requestedDeduction <= 0 || eventId.isEmpty()) return 0;
    const QString d = localDate.isEmpty() ? timeutil::todayLocalDateStr() : localDate;

    DatabaseTransaction tx(m_db.database());
    if (m_repo.hasProcessedEvent(eventId)) return 0;
    if (!m_repo.markEventProcessed(eventId, QStringLiteral("mp_deduction"))) return 0;

    const int bal = m_repo.currentMpBalance();
    const int actualDeducted = qMin(bal, requestedDeduction); // Never negative!

    PointsTransaction ptx;
    ptx.eventId = eventId;
    ptx.txType = QStringLiteral("deduct");
    ptx.amount = -actualDeducted;
    ptx.balanceAfter = bal - actualDeducted;
    ptx.description = description;
    ptx.relatedType = relatedType;
    ptx.relatedId = relatedId;
    ptx.createdAtUtc = timeutil::nowUtcIso();
    ptx.localDate = d;
    if (!m_repo.insertPointsTransaction(ptx)) return 0;

    if (!tx.commit()) return 0;
    emit progressionUpdated(currentProgression());
    return actualDeducted;
}

} // namespace momentum

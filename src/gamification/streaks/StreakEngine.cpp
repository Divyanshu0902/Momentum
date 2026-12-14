#include "StreakEngine.h"
#include "../../utils/TimeUtils.h"

#include <cmath>

namespace momentum {

static const struct { int days; const char* code; const char* title; } kStreakMilestones[] = {
    {3,   "streak_3",   "First Steps"},
    {7,   "streak_7",   "Consistency Bronze"},
    {14,  "streak_14",  "Discipline Silver"},
    {21,  "streak_21",  "Habit Builder"},
    {30,  "streak_30",  "Consistency Gold"},
    {60,  "streak_60",  "Unstoppable"},
    {90,  "streak_90",  "Master of Momentum"},
    {180, "streak_180", "Discipline Elite"},
    {365, "streak_365", "Year of Consistency"}
};

StreakEngine::StreakEngine(CommitmentRepository& commitments,
                           SessionRepository& sessions,
                           GamificationRepository& gamificationRepo,
                           NorthStarRepository& settings,
                           GamificationEngine& gamification,
                           QObject* parent)
    : QObject(parent),
      m_commitments(commitments),
      m_sessions(sessions),
      m_repo(gamificationRepo),
      m_settings(settings),
      m_gamification(gamification) {}

StreakDayRecord StreakEngine::evaluateToday() {
    return evaluateDate(QDate::currentDate());
}

StreakDayRecord StreakEngine::evaluateDate(const QDate& localDate) {
    const QString dateStr = localDate.toString(Qt::ISODate);
    const int minStudyMin = qMax(1, m_settings.getIntSetting(QStringLiteral("gamification.streak_min_study_minutes"), 60));
    const int minCommitPct = qBound(1, m_settings.getIntSetting(QStringLiteral("gamification.streak_min_commitment_pct"), 80), 100);

    const auto restOpt = m_repo.getRestDay(dateStr);
    const bool isRestDay = restOpt && restOpt->kind == QLatin1String("rest_day");
    const bool isEmergencyPause = restOpt && restOpt->kind == QLatin1String("emergency_pause");

    const auto allCommitments = m_commitments.listForDate(dateStr);
    int confirmedCount = 0;
    int completedCount = 0;
    for (const auto& c : allCommitments) {
        if (!c.confirmedAtUtc.isEmpty()) {
            ++confirmedCount;
            if (c.status == QLatin1String("completed")) {
                ++completedCount;
            }
        }
    }

    // Handle fewer than 3 commitments against actual confirmed commitments count
    double commitmentPct = 0.0;
    if (confirmedCount > 0) {
        commitmentPct = (static_cast<double>(completedCount) * 100.0) / static_cast<double>(confirmedCount);
    }

    const qint64 studySeconds = m_sessions.totalActiveStudySecondsForDate(dateStr);
    const bool reviewDone = m_commitments.getDailyReview(dateStr).has_value();

    const bool commitmentMet = (confirmedCount > 0) && (std::round(commitmentPct * 100.0) / 100.0 >= static_cast<double>(minCommitPct));
    const bool studyMet = studySeconds >= static_cast<qint64>(minStudyMin) * 60;
    const bool qualified = (!isRestDay && !isEmergencyPause) && commitmentMet && studyMet && reviewDone;

    // Prior streak up to yesterday
    const int prevStreak = computeConsecutiveStreakEndingAt(localDate.addDays(-1));
    int streakCount = 0;
    if (qualified) {
        streakCount = prevStreak + 1;
    } else if (isRestDay || isEmergencyPause) {
        // Rest days / emergency pauses preserve the active streak without inflating or breaking it
        streakCount = prevStreak;
    } else {
        streakCount = 0;
    }

    StreakDayRecord rec;
    rec.localDate = dateStr;
    rec.commitmentPct = commitmentPct;
    rec.studySeconds = studySeconds;
    rec.reviewCompleted = reviewDone;
    rec.isRestDay = isRestDay;
    rec.isEmergencyPause = isEmergencyPause;
    rec.qualified = qualified;
    rec.streakCount = streakCount;
    rec.evaluatedAtUtc = timeutil::nowUtcIso();
    m_repo.upsertStreakRecord(rec);

    if (qualified) {
        m_gamification.onStreakDayQualified(dateStr, streakCount);
        for (const auto& ms : kStreakMilestones) {
            if (streakCount >= ms.days) {
                if (m_repo.unlockAchievement(QString::fromUtf8(ms.code))) {
                    emit streakMilestoneReached(ms.days, QString::fromUtf8(ms.title));
                }
            }
        }
    }

    emit streakUpdated(currentStreak(), longestStreak());
    return rec;
}

int StreakEngine::computeConsecutiveStreakEndingAt(const QDate& date) const {
    int count = 0;
    QDate cursor = date;
    // Walk backwards up to 730 days
    for (int i = 0; i < 730; ++i) {
        const QString dStr = cursor.toString(Qt::ISODate);
        const auto recOpt = m_repo.getStreakRecord(dStr);
        const auto restOpt = m_repo.getRestDay(dStr);
        if (recOpt && recOpt->qualified) {
            ++count;
        } else if ((recOpt && (recOpt->isRestDay || recOpt->isEmergencyPause)) || restOpt.has_value()) {
            // Bridged day: continue walking backwards without incrementing count
        } else {
            break;
        }
        cursor = cursor.addDays(-1);
    }
    return count;
}

int StreakEngine::currentStreak() const {
    const QDate today = QDate::currentDate();
    const auto todayRec = m_repo.getStreakRecord(today.toString(Qt::ISODate));
    if (todayRec && todayRec->qualified) {
        return computeConsecutiveStreakEndingAt(today);
    }
    // If today is still in progress (not yet qualified), preserve yesterday's ongoing streak!
    return computeConsecutiveStreakEndingAt(today.addDays(-1));
}

int StreakEngine::longestStreak() const {
    return qMax(currentStreak(), m_repo.longestHistoricalStreak());
}

int StreakEngine::nextMilestoneDays() const {
    const int cur = currentStreak();
    for (const auto& ms : kStreakMilestones) {
        if (cur < ms.days) return ms.days;
    }
    return 0;
}

QList<StreakDayRecord> StreakEngine::history(int days) const {
    return m_repo.listStreakRecords(days);
}

bool StreakEngine::scheduleRestDay(const QDate& localDate, const QString& kind, const QString& reason) {
    RestDay rd;
    rd.localDate = localDate.toString(Qt::ISODate);
    rd.kind = kind;
    rd.reason = reason;
    rd.createdAtUtc = timeutil::nowUtcIso();
    if (!m_repo.setRestDay(rd)) return false;
    evaluateDate(localDate);
    return true;
}

bool StreakEngine::cancelRestDay(const QDate& localDate) {
    if (!m_repo.removeRestDay(localDate.toString(Qt::ISODate))) return false;
    evaluateDate(localDate);
    return true;
}

} // namespace momentum

#include "PersonalRecordService.h"
#include "../../utils/TimeUtils.h"

#include <QSqlQuery>
#include <cmath>

namespace momentum {

PersonalRecordService::PersonalRecordService(DatabaseManager& db,
                                             ProgressionRepository& progression,
                                             GamificationRepository& gamRepo,
                                             QObject* parent)
    : QObject(parent),
      m_db(db),
      m_progression(progression),
      m_gamRepo(gamRepo) {}

void PersonalRecordService::evaluateHigherRecord(const QString& key, double value, const QString& dateStr) {
    if (value <= 0.0) return;
    auto existing = m_progression.getPersonalRecord(key);
    if (!existing) return;

    const double rounded = std::round(value * 100.0) / 100.0;
    if (rounded > existing->currentValue + 1e-6) {
        if (m_progression.updatePersonalRecord(key, rounded, dateStr)) {
            TimelineEvent tev;
            tev.eventKey = QStringLiteral("pr_%1_%2").arg(key).arg(QString::number(rounded, 'f', 1));
            tev.category = QStringLiteral("Personal records");
            tev.title = QStringLiteral("New Personal Record: %1").arg(existing->title);
            tev.description = QStringLiteral("Reached %1 %2 (previous: %3 %2)")
                .arg(rounded, 0, 'f', 1)
                .arg(existing->unit)
                .arg(existing->currentValue, 0, 'f', 1);
            m_progression.insertTimelineEvent(tev);

            auto updated = m_progression.getPersonalRecord(key);
            if (updated) emit newPersonalRecord(*updated);
        }
    }
}

QList<PersonalRecord> PersonalRecordService::evaluateAllRecords() {
    const QString today = timeutil::todayLocalDateStr();
    QSqlQuery q(m_db.database());

    // 1. Longest uninterrupted focus / study session (minutes) across Pomodoro and Stopwatch
    double bestSessionMin = 0.0;
    QString bestSessionDate;
    if (q.exec(QStringLiteral(
            "SELECT actual_seconds / 60.0, COALESCE(local_date, '') "
            "FROM focus_sessions WHERE mode = 'focus' AND status = 'completed' "
            "ORDER BY actual_seconds DESC LIMIT 1")) && q.next()) {
        bestSessionMin = q.value(0).toDouble();
        bestSessionDate = q.value(1).toString();
    }
    if (q.exec(QStringLiteral(
            "SELECT actual_seconds / 60.0, COALESCE(local_date, '') "
            "FROM study_sessions ORDER BY actual_seconds DESC LIMIT 1")) && q.next()) {
        const double swMin = q.value(0).toDouble();
        if (swMin > bestSessionMin) {
            bestSessionMin = swMin;
            bestSessionDate = q.value(1).toString();
        }
    }
    if (bestSessionMin > 0.0) {
        evaluateHigherRecord(QStringLiteral("longest_focus_min"), bestSessionMin, bestSessionDate);
    }

    // 2. Most focused hours in one week & 7. Highest focus sessions in one week
    const QString weekStart = timeutil::weekStartLocalDateStr();
    const QString weekEnd = QDate::fromString(weekStart, Qt::ISODate).addDays(6).toString(Qt::ISODate);
    q.prepare(QStringLiteral(
        "SELECT ((SELECT COALESCE(SUM(actual_seconds), 0) FROM focus_sessions WHERE mode = 'focus' AND local_date >= ? AND local_date <= ?) + "
        "(SELECT COALESCE(SUM(actual_seconds), 0) FROM study_sessions WHERE local_date >= ? AND local_date <= ?)) / 3600.0"));
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    if (q.exec() && q.next() && q.value(0).toDouble() > 0.0) {
        const double hrs = q.value(0).toDouble();
        evaluateHigherRecord(QStringLiteral("most_focused_hours_week"), hrs, weekStart);
        if (hrs >= 20.0) {
            TimelineEvent tev;
            tev.eventKey = QStringLiteral("first_20h_week");
            tev.category = QStringLiteral("Focus");
            tev.title = QStringLiteral("First 20-Hour Study Week");
            tev.description = QStringLiteral("Logged 20+ hours of real active study in one week.");
            m_progression.insertTimelineEvent(tev);
        }
    }

    q.prepare(QStringLiteral("SELECT COUNT(*) FROM focus_sessions WHERE mode = 'focus' AND status = 'completed' AND local_date >= ? AND local_date <= ?"));
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    if (q.exec() && q.next() && q.value(0).toInt() > 0) {
        evaluateHigherRecord(QStringLiteral("highest_focus_sessions_week"), q.value(0).toDouble(), weekStart);
    }

    // 3. Highest weekly commitment completion rate
    q.prepare(QStringLiteral(
        "SELECT COUNT(*), COALESCE(SUM(CASE WHEN status = 'completed' THEN 1 ELSE 0 END), 0) "
        "FROM daily_commitments WHERE local_date >= ? AND local_date <= ? AND confirmed_at IS NOT NULL AND confirmed_at != ''"));
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    if (q.exec() && q.next() && q.value(0).toInt() > 0) {
        const double pct = (q.value(1).toDouble() * 100.0) / q.value(0).toDouble();
        evaluateHigherRecord(QStringLiteral("highest_weekly_commitment_pct"), pct, weekStart);
    }

    // 4. Longest qualifying daily streak
    const int longestStreak = m_gamRepo.longestHistoricalStreak();
    if (longestStreak > 0) {
        evaluateHigherRecord(QStringLiteral("longest_streak_days"), static_cast<double>(longestStreak), today);
    }

    // 5. Most tasks completed in a local week (convert completed_at UTC -> local date)
    q.exec(QStringLiteral("SELECT completed_at FROM tasks WHERE status = 'completed' AND completed_at IS NOT NULL"));
    int tasksThisWeek = 0;
    while (q.next()) {
        const QString ld = timeutil::localDateFromUtcIso(q.value(0).toString());
        if (ld >= weekStart && ld <= weekEnd) {
            ++tasksThisWeek;
        }
    }
    if (tasksThisWeek > 0) {
        evaluateHigherRecord(QStringLiteral("most_tasks_week"), static_cast<double>(tasksThisWeek), weekStart);
    }

    // 6. Lowest distraction frequency (only when >= 5 focus/study sessions logged in week)
    q.prepare(QStringLiteral(
        "SELECT (SELECT COUNT(*) FROM focus_sessions WHERE mode = 'focus' AND local_date >= ? AND local_date <= ?) + "
        "(SELECT COUNT(*) FROM study_sessions WHERE local_date >= ? AND local_date <= ?)"));
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    int wkSessions = (q.exec() && q.next()) ? q.value(0).toInt() : 0;
    if (wkSessions >= 5) {
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM distractions WHERE local_date >= ? AND local_date <= ?"));
        q.addBindValue(weekStart);
        q.addBindValue(weekEnd);
        int wkDist = (q.exec() && q.next()) ? q.value(0).toInt() : 0;
        const double freq = std::round((static_cast<double>(wkDist) / static_cast<double>(wkSessions)) * 100.0) / 100.0;
        auto existing = m_progression.getPersonalRecord(QStringLiteral("lowest_distraction_freq"));
        if (existing && (existing->recordDate.isEmpty() || freq < existing->currentValue - 1e-6)) {
            if (m_progression.updatePersonalRecord(QStringLiteral("lowest_distraction_freq"), freq, weekStart)) {
                TimelineEvent tev;
                tev.eventKey = QStringLiteral("pr_lowest_distraction_freq_%1_%2").arg(weekStart).arg(QString::number(freq, 'f', 2));
                tev.category = QStringLiteral("Personal records");
                tev.title = QStringLiteral("New Personal Record: %1").arg(existing->title);
                tev.description = QStringLiteral("Reached %1 %2").arg(freq, 0, 'f', 2).arg(existing->unit);
                m_progression.insertTimelineEvent(tev);
                auto updated = m_progression.getPersonalRecord(QStringLiteral("lowest_distraction_freq"));
                if (updated) emit newPersonalRecord(*updated);
            }
        }
    }

    // 8. Best monthly consistency
    const QString monthPrefix = today.left(7); // yyyy-MM
    q.prepare(QStringLiteral("SELECT COUNT(*), COALESCE(SUM(qualified), 0) FROM streak_records WHERE substr(local_date, 1, 7) = ?"));
    q.addBindValue(monthPrefix);
    if (q.exec() && q.next() && q.value(0).toInt() > 0) {
        const double pct = (q.value(1).toDouble() * 100.0) / q.value(0).toDouble();
        evaluateHigherRecord(QStringLiteral("best_monthly_consistency"), pct, monthPrefix);
    }

    // 9. Most successful comeback week (qualifying days this week if previous week had a break)
    q.prepare(QStringLiteral("SELECT COUNT(*) FROM streak_records WHERE local_date >= ? AND local_date <= ? AND qualified = 1"));
    q.addBindValue(weekStart);
    q.addBindValue(weekEnd);
    int wkQual = (q.exec() && q.next()) ? q.value(0).toInt() : 0;
    if (wkQual > 0) {
        const QString prevWeekStart = QDate::fromString(weekStart, Qt::ISODate).addDays(-7).toString(Qt::ISODate);
        const QString prevWeekEnd = QDate::fromString(weekStart, Qt::ISODate).addDays(-1).toString(Qt::ISODate);
        q.prepare(QStringLiteral("SELECT COUNT(*) FROM streak_records WHERE local_date >= ? AND local_date <= ? AND qualified = 0 AND is_rest_day = 0 AND is_emergency_pause = 0"));
        q.addBindValue(prevWeekStart);
        q.addBindValue(prevWeekEnd);
        if (q.exec() && q.next() && q.value(0).toInt() > 0) {
            evaluateHigherRecord(QStringLiteral("most_comeback_week"), static_cast<double>(wkQual), weekStart);
        }
    }

    // 10. Most boss battles completed
    const int bossesDone = m_progression.countCompletedBosses();
    if (bossesDone > 0) {
        evaluateHigherRecord(QStringLiteral("most_bosses_completed"), static_cast<double>(bossesDone), today);
    }

    return m_progression.listPersonalRecords();
}

QList<PersonalRecord> PersonalRecordService::listRecords() const {
    return m_progression.listPersonalRecords();
}

} // namespace momentum

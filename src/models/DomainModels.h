#pragma once

#include <QDate>
#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>
#include <optional>

namespace momentum {

enum class TaskStatus {
    Todo,
    InProgress,
    Completed
};

inline QString taskStatusToString(TaskStatus s) {
    switch (s) {
    case TaskStatus::Todo: return QStringLiteral("todo");
    case TaskStatus::InProgress: return QStringLiteral("in_progress");
    case TaskStatus::Completed: return QStringLiteral("completed");
    }
    return QStringLiteral("todo");
}

inline TaskStatus taskStatusFromString(const QString& s) {
    if (s == QLatin1String("in_progress")) return TaskStatus::InProgress;
    if (s == QLatin1String("completed")) return TaskStatus::Completed;
    return TaskStatus::Todo;
}

struct Task {
    qint64 id = 0;
    QString title;
    QString description;
    TaskStatus status = TaskStatus::Todo;
    int priority = 2; // 1 = High, 2 = Medium, 3 = Low
    bool isDailyPriority = false;
    int estimatedMinutes = 30;
    qint64 actualSeconds = 0;
    QString createdAtUtc;
    QString completedAtUtc;
    QString updatedAtUtc;
};

enum class TimerMode {
    Pomodoro,
    Stopwatch
};

enum class PomodoroPhase {
    Focus,
    ShortBreak,
    LongBreak
};

enum class TimerRunStatus {
    Idle,
    Running,
    Paused
};

struct TimerPersistedState {
    TimerMode mode = TimerMode::Pomodoro;
    PomodoroPhase phase = PomodoroPhase::Focus;
    TimerRunStatus status = TimerRunStatus::Idle;
    qint64 activeTaskId = 0;
    int plannedSeconds = 40 * 60;
    qint64 accumulatedActiveMs = 0;
    qint64 accumulatedBreakMs = 0;
    qint64 currentBlockStudyMs = 0;
    QString blockKey;
    QString sessionNotes;
    QString startedUtc;
    QString lastTickUtc;
    int completedFocusCycles = 0;
};

struct FocusSession {
    qint64 id = 0;
    qint64 taskId = 0;
    QString taskTitle;
    QString mode; // "focus", "short_break", "long_break"
    int plannedSeconds = 0;
    int actualSeconds = 0;
    QString status; // "completed", "terminated_early", "emergency_override"
    QString notes;
    QString startedAtUtc;
    QString endedAtUtc;
    QString localDate;
    bool isEmergencyOverride = false;
};

struct StudySession {
    qint64 id = 0;
    qint64 taskId = 0;
    QString taskTitle;
    int actualSeconds = 0;
    int breakSeconds = 0;
    QString description;
    bool isManual = false;
    QString startedAtUtc;
    QString endedAtUtc;
    QString localDate;
};

struct Distraction {
    qint64 id = 0;
    QString sessionType; // "pomodoro", "stopwatch", "general"
    qint64 sessionId = 0;
    QString category;
    QString description;
    bool isReviewed = false;
    bool isDismissed = false;
    QString createdAtUtc;
    QString localDate;
};

struct DailyCommitment {
    qint64 id = 0;
    QString localDate;
    int slotIndex = 1;
    QString title;
    QString description;
    int estimatedMinutes = 45;
    qint64 taskId = 0;
    QString completionCriteria;
    QString status; // "pending", "completed", "missed", "modified"
    QString confirmedAtUtc;
    QString completedAtUtc;
    QString updatedAtUtc;
};

struct DailyCommitmentLog {
    qint64 id = 0;
    qint64 commitmentId = 0;
    QString action;
    QString details;
    QString createdAtUtc;
};

struct DailyReview {
    qint64 id = 0;
    QString localDate;
    QString completedSummary;
    QString missedSummary;
    QString blockers;
    QString improvementPlan;
    int completedCount = 0;
    int totalCount = 0;
    QString createdAtUtc;
};

struct WeeklyReview {
    qint64 id = 0;
    QString weekStartDate;
    QString summary;
    QString wins;
    QString adjustments;
    QString createdAtUtc;
};

struct StreakDayRecord {
    QString localDate;
    double commitmentPct = 0.0;
    qint64 studySeconds = 0;
    bool reviewCompleted = false;
    bool isRestDay = false;
    bool isEmergencyPause = false;
    bool qualified = false;
    int streakCount = 0;
    QString evaluatedAtUtc;
};

struct RestDay {
    QString localDate;
    QString kind; // "rest_day", "emergency_pause"
    QString reason;
    QString createdAtUtc;
};

struct PointsTransaction {
    qint64 id = 0;
    QString eventId;
    QString txType; // "earn", "spend", "deduct"
    int amount = 0; // positive for earn, negative for spend/deduct
    int balanceAfter = 0;
    QString description;
    QString relatedType;
    qint64 relatedId = 0;
    QString createdAtUtc;
    QString localDate;
};

struct XpTransaction {
    qint64 id = 0;
    QString eventId;
    int amount = 0;
    int totalXpAfter = 0;
    QString description;
    QString relatedType;
    qint64 relatedId = 0;
    QString createdAtUtc;
};

struct UserLevelDef {
    int level = 1;
    QString title;
    int minXp = 0;
};

struct UserProgression {
    int totalXp = 0;
    int level = 1;
    QString levelTitle = QStringLiteral("Beginner");
    int currentLevelMinXp = 0;
    int nextLevelMinXp = 200;
    int mpBalance = 0;
    int mpEarnedToday = 0;
};

struct Achievement {
    QString code;
    QString name;
    QString description;
    QString icon;
    QString category;
    QString criteriaText;
    int mpReward = 0;
    int xpReward = 0;
    bool unlocked = false;
    QString unlockedAtUtc;
};

struct RewardItem {
    qint64 id = 0;
    QString title;
    QString description;
    QString category;
    int costMp = 60;
    bool isActive = true;
    QString createdAtUtc;
};

struct RewardRedemption {
    qint64 id = 0;
    qint64 rewardId = 0;
    QString rewardTitle;
    int costMp = 0;
    QString voucherCode;
    QString status; // "active", "used"
    QString redeemedAtUtc;
};

struct ConsequenceRule {
    QString code;
    QString title;
    QString description;
    int mpDeduction = 5;
    bool isEnabled = true;
};

struct ConsequenceRecord {
    qint64 id = 0;
    QString consequenceCode;
    int escalationLevel = 0;
    int mpDeducted = 0;
    QString reason;
    QString correctiveAction;
    bool confirmedByUser = true;
    QString createdAtUtc;
    QString localDate;
};

struct DetoxContract {
    qint64 id = 0;
    QString title;
    QString platforms;
    int durationDays = 1;
    QString startAtUtc;
    QString endAtUtc;
    QString status; // "active", "completed", "overridden"
    int overrideCount = 0;
    QString lastOverrideReason;
    QString createdAtUtc;
};

struct PhysicalChallenge {
    qint64 id = 0;
    QString title;
    QString safeLimit;
    QString notes;
    bool isEnabled = true;
    int completedCount = 0;
    QString lastCompletedAtUtc;
};

struct BossObjective {
    qint64 id = 0;
    qint64 bossId = 0;
    QString title;
    qint64 linkedTaskId = 0;
    bool isCompleted = false;
    int sortOrder = 0;
};

struct BossBattle {
    qint64 id = 0;
    QString name;
    QString description;
    QString difficulty; // "Easy", "Medium", "Hard", "Expert"
    QString status; // "active", "paused", "abandoned", "completed"
    bool wasAbandoned = false;
    int mpReward = 50;
    int xpReward = 150;
    QString startDate;
    QString targetDate;
    QString completedAtUtc;
    QString createdAtUtc;
    QList<BossObjective> objectives;

    int progressPercent() const {
        if (objectives.isEmpty()) return status == QLatin1String("completed") ? 100 : 0;
        int done = 0;
        for (const auto& o : objectives) {
            if (o.isCompleted) ++done;
        }
        return (done * 100) / objectives.size();
    }
};

struct Quest {
    qint64 id = 0;
    QString code;
    QString scope; // "daily", "weekly"
    QString title;
    QString description;
    QString metricType; // "study_minutes", "priority_tasks", "daily_review", "distractions_reviewed", "boss_objective", "streak_days", "weekly_review"
    int targetValue = 1;
    int currentValue = 0;
    int mpReward = 15;
    int xpReward = 40;
    QString periodKey;
    bool isCompleted = false;
    bool rewardClaimed = false;
    bool isEnabled = true;
};

struct NorthStarQuestion {
    QString questionKey;
    QString questionText;
    QString answerText;
    int sortOrder = 0;
    QString updatedAtUtc;
};

struct PersonalReminder {
    qint64 id = 0;
    QString category;
    QString message;
    bool isBuiltin = false;
    bool isEnabled = true;
    QString createdAtUtc;
};

struct NegativeThoughtReframe {
    qint64 id = 0;
    QString negativeThought;
    QString constructiveAlternative;
    bool isBuiltin = false;
    QString createdAtUtc;
};

struct PersonalRecord {
    QString recordKey;
    QString title;
    QString unit;
    double currentValue = 0.0;
    double previousValue = 0.0;
    bool isNew = false;
    QString recordDate;
    QString updatedAtUtc;
};

struct TimelineEvent {
    qint64 id = 0;
    QString eventKey;
    QString category; // "Focus", "Achievements", "Streaks", "Boss battles", "Personal records"
    QString title;
    QString description;
    QString occurredAtUtc;
};

struct AnalyticsPoint {
    QString label;
    QString dateKey;
    double value = 0.0;
    QString tooltipDetail;
};

struct AnalyticsSummary {
    qint64 totalFocusedSeconds = 0;
    int pomodoroSessions = 0;
    int stopwatchSessions = 0;
    int tasksCompleted = 0;
    double averageSessionMinutes = 0.0;
    int distractionEntries = 0;
    double commitmentCompletionRate = 0.0;
    int currentStreak = 0;
    int longestStreak = 0;
    int mpEarned = 0;
    int xpEarned = 0;
};

} // namespace momentum

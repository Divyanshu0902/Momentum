#include "ApplicationController.h"
#include "../utils/TimeUtils.h"

namespace momentum {

ApplicationController::ApplicationController(const QString& dbPath, const QString& connName, QObject* parent)
    : QObject(parent),
      m_dbPath(dbPath),
      m_connName(connName) {}

ApplicationController::~ApplicationController() = default;

bool ApplicationController::initialize(QString* errorOut) {
    m_db = std::make_unique<DatabaseManager>(m_dbPath, m_connName);
    if (!m_db->initialize(errorOut)) {
        return false;
    }

    m_taskRepo = std::make_unique<TaskRepository>(*m_db);
    m_sessionRepo = std::make_unique<SessionRepository>(*m_db);
    m_commitmentRepo = std::make_unique<CommitmentRepository>(*m_db);
    m_gamRepo = std::make_unique<GamificationRepository>(*m_db);
    m_rewardsRepo = std::make_unique<RewardsConsequenceRepository>(*m_db);
    m_progRepo = std::make_unique<ProgressionRepository>(*m_db);
    m_northStarRepo = std::make_unique<NorthStarRepository>(*m_db);

    m_timer = std::make_unique<TimerEngine>(*m_sessionRepo, *m_taskRepo, *m_northStarRepo);
    m_gamification = std::make_unique<GamificationEngine>(*m_db, *m_gamRepo, *m_northStarRepo, *m_progRepo);
    m_streaks = std::make_unique<StreakEngine>(*m_commitmentRepo, *m_sessionRepo, *m_gamRepo, *m_northStarRepo, *m_gamification);
    m_achievements = std::make_unique<AchievementEngine>(*m_db, *m_gamRepo, *m_sessionRepo, *m_taskRepo, *m_commitmentRepo, *m_progRepo, *m_gamification);
    m_rewards = std::make_unique<RewardEngine>(*m_db, *m_rewardsRepo, *m_gamification);
    m_consequences = std::make_unique<ConsequenceEngine>(*m_rewardsRepo, *m_northStarRepo, *m_gamification);
    m_bosses = std::make_unique<BossBattleService>(*m_progRepo, *m_gamification, *m_achievements);
    m_quests = std::make_unique<QuestService>(*m_db, *m_progRepo, *m_sessionRepo, *m_commitmentRepo, *m_gamRepo, *m_gamification);
    m_records = std::make_unique<PersonalRecordService>(*m_db, *m_progRepo, *m_gamRepo);
    m_reminders = std::make_unique<ReminderEngine>(*m_northStarRepo);
    m_analytics = std::make_unique<AnalyticsEngine>(*m_db, *m_gamRepo);

    wireSignals();
    m_timer->initialize();
    m_quests->ensureActiveQuests();
    m_quests->refreshProgressAndClaim();
    return true;
}

void ApplicationController::wireSignals() {
    connect(m_timer.get(), &TimerEngine::studyMilestoneReached, this,
            [this](int minutes, const QString& blockKey) {
        m_gamification->onStudyMilestoneReached(minutes, blockKey);
        if (m_northStarRepo->getBoolSetting(QStringLiteral("reminders.milestone_notifications"), true)) {
            const bool deepWork = (m_timer->runStatus() == TimerRunStatus::Running);
            const QString msg = m_reminders->selectMessage(ReminderTrigger::StudyMilestone, minutes, deepWork);
            if (!msg.isEmpty()) {
                emit reminderTriggered(QStringLiteral("%1-Minute Study Milestone!").arg(minutes), msg);
            }
        }
        refreshEvaluations();
    });

    connect(m_timer.get(), &TimerEngine::focusSessionSaved, this, [this](const FocusSession& fs) {
        if (fs.mode == QLatin1String("focus")) {
            m_gamification->onSessionCompleted(QStringLiteral("pomodoro"), fs.id, fs.actualSeconds, fs.localDate);
            if (fs.status == QLatin1String("terminated_early") || fs.status == QLatin1String("emergency_override")) {
                const QString msg = m_reminders->selectMessage(ReminderTrigger::AbandonedReturn);
                if (!msg.isEmpty()) {
                    emit reminderTriggered(QStringLiteral("Return Gently"), msg);
                }
            }
            refreshEvaluations();
        }
        emit dataChanged();
    });

    connect(m_timer.get(), &TimerEngine::studySessionSaved, this, [this](const StudySession& ss) {
        m_gamification->onSessionCompleted(QStringLiteral("stopwatch"), ss.id, ss.actualSeconds, ss.localDate);
        refreshEvaluations();
        emit dataChanged();
    });

    connect(m_timer.get(), &TimerEngine::activeTaskChanged, this, [this](qint64) {
        emit dataChanged();
    });

    connect(m_timer.get(), &TimerEngine::distractionCaptured, this, [this](const Distraction&) {
        emit dataChanged();
    });

    connect(m_bosses.get(), &BossBattleService::bossUpdated, this, [this]() {
        emit dataChanged();
    });

    connect(m_rewards.get(), &RewardEngine::rewardRedeemed, this, [this](const RewardRedemption&) {
        emit dataChanged();
    });

    connect(m_consequences.get(), &ConsequenceEngine::consequenceRecorded, this, [this](const ConsequenceRecord&) {
        emit dataChanged();
    });

    connect(m_achievements.get(), &AchievementEngine::achievementUnlocked, this, [this](const Achievement& ach) {
        if (ach.category == QLatin1String("Comebacks")) {
            const QString msg = m_reminders->selectMessage(ReminderTrigger::ComebackUnlocked);
            emit reminderTriggered(QStringLiteral("Comeback: %1").arg(ach.name),
                                   msg.isEmpty() ? QStringLiteral("Your comeback starts today.") : msg);
        } else if (m_northStarRepo->getBoolSetting(QStringLiteral("reminders.milestone_notifications"), true)) {
            emit reminderTriggered(QStringLiteral("Achievement Unlocked: %1").arg(ach.name), ach.description);
        }
    });
}

bool ApplicationController::completeTaskAndReward(qint64 taskId) {
    auto t = m_taskRepo->findById(taskId);
    if (!t) return false;
    if (!m_taskRepo->setStatus(taskId, TaskStatus::Completed)) return false;
    m_gamification->onTaskCompleted(taskId, t->title);
    refreshEvaluations();
    emit dataChanged();
    return true;
}

bool ApplicationController::reopenTask(qint64 taskId) {
    const bool ok = m_taskRepo->setStatus(taskId, TaskStatus::Todo);
    if (ok) emit dataChanged();
    return ok;
}

bool ApplicationController::completeCommitmentAndEvaluate(qint64 commitmentId) {
    if (!m_commitmentRepo->setCommitmentStatus(commitmentId, QStringLiteral("completed"), QStringLiteral("Marked complete"))) {
        return false;
    }
    refreshEvaluations();
    emit dataChanged();
    return true;
}

bool ApplicationController::submitDailyReview(const DailyReview& review) {
    const QString dateStr = review.localDate.isEmpty() ? timeutil::todayLocalDateStr() : review.localDate;
    if (!m_commitmentRepo->saveDailyReview(review)) return false;
    m_gamification->onDailyReviewCompleted(dateStr);
    refreshEvaluations();
    emit dataChanged();
    return true;
}

bool ApplicationController::submitWeeklyReview(const WeeklyReview& review) {
    const QString wk = review.weekStartDate.isEmpty() ? timeutil::weekStartLocalDateStr() : review.weekStartDate;
    if (!m_commitmentRepo->saveWeeklyReview(review)) return false;
    m_gamification->onWeeklyReviewCompleted(wk);
    refreshEvaluations();
    emit dataChanged();
    return true;
}

void ApplicationController::refreshEvaluations() {
    m_streaks->evaluateToday();
    m_records->evaluateAllRecords();
    m_achievements->evaluateAll();
    m_quests->refreshProgressAndClaim();
    emit dataChanged();
}

} // namespace momentum

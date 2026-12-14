#pragma once

#include "../analytics/AnalyticsEngine.h"
#include "../database/DatabaseManager.h"
#include "../gamification/achievements/AchievementEngine.h"
#include "../gamification/boss_battles/BossBattleService.h"
#include "../gamification/consequences/ConsequenceEngine.h"
#include "../gamification/personal_records/PersonalRecordService.h"
#include "../gamification/points/GamificationEngine.h"
#include "../gamification/quests/QuestService.h"
#include "../gamification/reminders/ReminderEngine.h"
#include "../gamification/rewards/RewardEngine.h"
#include "../gamification/streaks/StreakEngine.h"
#include "../repositories/CommitmentRepository.h"
#include "../repositories/GamificationRepository.h"
#include "../repositories/NorthStarRepository.h"
#include "../repositories/ProgressionRepository.h"
#include "../repositories/RewardsConsequenceRepository.h"
#include "../repositories/SessionRepository.h"
#include "../repositories/TaskRepository.h"
#include "../timers/TimerEngine.h"

#include <QObject>
#include <memory>

namespace momentum {

class ApplicationController : public QObject {
    Q_OBJECT
public:
    explicit ApplicationController(const QString& dbPath = QString(),
                                   const QString& connName = QStringLiteral("momentum_main"),
                                   QObject* parent = nullptr);
    ~ApplicationController() override;

    bool initialize(QString* errorOut = nullptr);

    DatabaseManager& db() { return *m_db; }
    TaskRepository& tasks() { return *m_taskRepo; }
    SessionRepository& sessions() { return *m_sessionRepo; }
    CommitmentRepository& commitments() { return *m_commitmentRepo; }
    GamificationRepository& gamificationRepo() { return *m_gamRepo; }
    RewardsConsequenceRepository& rewardsRepo() { return *m_rewardsRepo; }
    ProgressionRepository& progressionRepo() { return *m_progRepo; }
    NorthStarRepository& northStarRepo() { return *m_northStarRepo; }

    TimerEngine& timer() { return *m_timer; }
    GamificationEngine& gamification() { return *m_gamification; }
    StreakEngine& streaks() { return *m_streaks; }
    AchievementEngine& achievements() { return *m_achievements; }
    RewardEngine& rewards() { return *m_rewards; }
    ConsequenceEngine& consequences() { return *m_consequences; }
    BossBattleService& bosses() { return *m_bosses; }
    QuestService& quests() { return *m_quests; }
    PersonalRecordService& records() { return *m_records; }
    ReminderEngine& reminders() { return *m_reminders; }
    AnalyticsEngine& analytics() { return *m_analytics; }

    // High-level coordinated domain actions
    bool completeTaskAndReward(qint64 taskId);
    bool reopenTask(qint64 taskId);
    bool completeCommitmentAndEvaluate(qint64 commitmentId);
    bool submitDailyReview(const DailyReview& review);
    bool submitWeeklyReview(const WeeklyReview& review);
    void refreshEvaluations();

signals:
    void dataChanged();
    void reminderTriggered(const QString& title, const QString& message);

private:
    void wireSignals();

    QString m_dbPath;
    QString m_connName;

    std::unique_ptr<DatabaseManager> m_db;
    std::unique_ptr<TaskRepository> m_taskRepo;
    std::unique_ptr<SessionRepository> m_sessionRepo;
    std::unique_ptr<CommitmentRepository> m_commitmentRepo;
    std::unique_ptr<GamificationRepository> m_gamRepo;
    std::unique_ptr<RewardsConsequenceRepository> m_rewardsRepo;
    std::unique_ptr<ProgressionRepository> m_progRepo;
    std::unique_ptr<NorthStarRepository> m_northStarRepo;

    std::unique_ptr<TimerEngine> m_timer;
    std::unique_ptr<GamificationEngine> m_gamification;
    std::unique_ptr<StreakEngine> m_streaks;
    std::unique_ptr<AchievementEngine> m_achievements;
    std::unique_ptr<RewardEngine> m_rewards;
    std::unique_ptr<ConsequenceEngine> m_consequences;
    std::unique_ptr<BossBattleService> m_bosses;
    std::unique_ptr<QuestService> m_quests;
    std::unique_ptr<PersonalRecordService> m_records;
    std::unique_ptr<ReminderEngine> m_reminders;
    std::unique_ptr<AnalyticsEngine> m_analytics;
};

} // namespace momentum

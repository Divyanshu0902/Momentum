#pragma once

#include "../../database/DatabaseManager.h"
#include "../../models/DomainModels.h"
#include "../../repositories/CommitmentRepository.h"
#include "../../repositories/GamificationRepository.h"
#include "../../repositories/ProgressionRepository.h"
#include "../../repositories/SessionRepository.h"
#include "../../repositories/TaskRepository.h"
#include "../points/GamificationEngine.h"

#include <QObject>

namespace momentum {

class AchievementEngine : public QObject {
    Q_OBJECT
public:
    AchievementEngine(DatabaseManager& db,
                      GamificationRepository& gamificationRepo,
                      SessionRepository& sessionRepo,
                      TaskRepository& taskRepo,
                      CommitmentRepository& commitmentRepo,
                      ProgressionRepository& progressionRepo,
                      GamificationEngine& gamification,
                      QObject* parent = nullptr);

    QList<Achievement> allAchievements() const;
    QList<Achievement> evaluateAll(const QDate& referenceDate = QDate::currentDate());
    bool triggerBossResumedAndCompleted(); // "Never Gave Up"

signals:
    void achievementUnlocked(const Achievement& achievement);

private:
    void tryUnlock(const QString& code, const QList<Achievement>& catalog, QList<Achievement>& newlyUnlocked);

    DatabaseManager& m_db;
    GamificationRepository& m_repo;
    SessionRepository& m_sessions;
    TaskRepository& m_tasks;
    CommitmentRepository& m_commitments;
    ProgressionRepository& m_progression;
    GamificationEngine& m_gamification;
};

} // namespace momentum

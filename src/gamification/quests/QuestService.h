#pragma once

#include "../../database/DatabaseManager.h"
#include "../../models/DomainModels.h"
#include "../../repositories/CommitmentRepository.h"
#include "../../repositories/GamificationRepository.h"
#include "../../repositories/ProgressionRepository.h"
#include "../../repositories/SessionRepository.h"
#include "../points/GamificationEngine.h"

#include <QObject>

namespace momentum {

class QuestService : public QObject {
    Q_OBJECT
public:
    QuestService(DatabaseManager& db,
                 ProgressionRepository& progression,
                 SessionRepository& sessions,
                 CommitmentRepository& commitments,
                 GamificationRepository& gamRepo,
                 GamificationEngine& gamification,
                 QObject* parent = nullptr);

    void ensureActiveQuests();
    QList<Quest> refreshProgressAndClaim();
    QList<Quest> listQuests() const;
    bool setQuestEnabled(const QString& code, bool enabled);

signals:
    void questsUpdated();

private:
    DatabaseManager& m_db;
    ProgressionRepository& m_progression;
    SessionRepository& m_sessions;
    CommitmentRepository& m_commitments;
    GamificationRepository& m_gamRepo;
    GamificationEngine& m_gamification;
};

} // namespace momentum

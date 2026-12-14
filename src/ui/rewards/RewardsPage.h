#pragma once

#include "../../core/ApplicationController.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QTableWidget;
class QVBoxLayout;

namespace momentum {

class RewardsPage : public QWidget {
    Q_OBJECT
public:
    explicit RewardsPage(ApplicationController& app, QWidget* parent = nullptr);

    void refresh();

private slots:
    void openCreateRewardDialog();
    void openLogConsequenceDialog();
    void openCreateDetoxDialog();
    void openAddPhysicalChallengeDialog();

private:
    void refreshShop();
    void refreshAchievementsAndQuests();
    void refreshAccountabilityAndDetox();
    void refreshLedger();

    ApplicationController& m_app;

    QLabel* m_mpHeaderLabel = nullptr;
    QLabel* m_xpHeaderLabel = nullptr;

    QVBoxLayout* m_shopLayout = nullptr;
    QVBoxLayout* m_vouchersLayout = nullptr;
    QComboBox* m_achCatCombo = nullptr;
    QVBoxLayout* m_achLayout = nullptr;
    QVBoxLayout* m_questLayout = nullptr;

    QLabel* m_escalationSummary = nullptr;
    QVBoxLayout* m_detoxLayout = nullptr;
    QVBoxLayout* m_physLayout = nullptr;
    QTableWidget* m_conseqTable = nullptr;

    QTableWidget* m_mpLedger = nullptr;
    QTableWidget* m_xpLedger = nullptr;
};

} // namespace momentum

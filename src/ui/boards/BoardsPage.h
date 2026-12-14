#pragma once

#include "../../core/ApplicationController.h"

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QTabWidget;
class QVBoxLayout;

namespace momentum {

class BoardsPage : public QWidget {
    Q_OBJECT
public:
    explicit BoardsPage(ApplicationController& app, QWidget* parent = nullptr);

    void refresh();
    void openNewTaskDialog();

private slots:
    void openEditTaskDialog(qint64 taskId);
    void openAddCommitmentDialog();
    void openDailyReviewDialog();
    void openWeeklyReviewDialog();
    void openScheduleRestDayDialog();
    void openCreateBossDialog();
    void quickCaptureDistraction();

private:
    void refreshTasks();
    void refreshCommitments();
    void refreshBosses();
    void refreshDistractions();

    ApplicationController& m_app;
    QTabWidget* m_tabs = nullptr;

    // Tasks columns
    QVBoxLayout* m_todoLayout = nullptr;
    QVBoxLayout* m_inProgressLayout = nullptr;
    QVBoxLayout* m_completedLayout = nullptr;
    QLabel* m_dailyPriorityCountLabel = nullptr;

    // Commitments tab
    QVBoxLayout* m_commitListLayout = nullptr;
    QLabel* m_contractStatusLabel = nullptr;
    QLabel* m_restDayStatusLabel = nullptr;

    // Boss Battles tab
    QVBoxLayout* m_bossListLayout = nullptr;

    // Distractions tab
    QComboBox* m_distCatCombo = nullptr;
    QLineEdit* m_distInput = nullptr;
    QVBoxLayout* m_distListLayout = nullptr;
};

} // namespace momentum

#pragma once

#include "../../core/ApplicationController.h"

#include <QWidget>

class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

namespace momentum {

class CircularTimerWidget;

class PomodoroPage : public QWidget {
    Q_OBJECT
public:
    explicit PomodoroPage(ApplicationController& app, QWidget* parent = nullptr);

    void refresh();

signals:
    void openDistractionDialogRequested();

private slots:
    void updateTimerVisuals();
    void openManualEntryDialog();

private:
    ApplicationController& m_app;

    QPushButton* m_pomoModeBtn = nullptr;
    QPushButton* m_swModeBtn = nullptr;
    QComboBox* m_phaseCombo = nullptr;
    QComboBox* m_taskCombo = nullptr;
    QLineEdit* m_notesEdit = nullptr;

    CircularTimerWidget* m_dial = nullptr;
    QPushButton* m_startBtn = nullptr;
    QPushButton* m_pauseBtn = nullptr;
    QPushButton* m_stopBtn = nullptr;
    QPushButton* m_resetBtn = nullptr;
    QPushButton* m_emergencyBtn = nullptr;
    QPushButton* m_skipBreakBtn = nullptr;

    QFrame* m_swStudyChip = nullptr;
    QLabel* m_swStudyClock = nullptr;
    QFrame* m_swBreakChip = nullptr;
    QLabel* m_swBreakClock = nullptr;

    QLabel* m_blockStudyLabel = nullptr;
    QLabel* m_milestonesLabel = nullptr;
    QLabel* m_reminderLabel = nullptr;
    QTableWidget* m_historyTable = nullptr;
};

} // namespace momentum

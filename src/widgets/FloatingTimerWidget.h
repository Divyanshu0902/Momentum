#pragma once

#include "../core/ApplicationController.h"

#include <QPixmap>
#include <QPoint>
#include <QWidget>

class QFrame;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QVBoxLayout;

namespace momentum {

enum class FloatingWidgetState {
    Full,
    Compact,
    Icon
};

class FloatingTimerWidget : public QWidget {
    Q_OBJECT
public:
    explicit FloatingTimerWidget(ApplicationController& app, QWidget* parent = nullptr);

    FloatingWidgetState widgetState() const { return m_state; }
    bool isCompact() const { return m_state == FloatingWidgetState::Compact; }
    bool isIconOnly() const { return m_state == FloatingWidgetState::Icon; }
    bool isAlwaysOnTop() const { return m_alwaysOnTop; }

    bool isSettingsExpanded() const;
    void setSettingsExpanded(bool expanded);
    bool isTaskDrawerExpanded() const;
    void setTaskDrawerExpanded(bool expanded);

    void setWidgetState(FloatingWidgetState state);
    void setCompactMode(bool compact);
    void setAlwaysOnTop(bool onTop);
    void applySavedPreferences();

public slots:
    void syncFromEngine();

signals:
    void openMainWindowRequested();
    void captureDistractionRequested();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void rebuildTaskMenu();
    void addQuickTaskFromWidget();
    void resizeToFitContent();

    ApplicationController& m_app;
    FloatingWidgetState m_state = FloatingWidgetState::Full;
    bool m_alwaysOnTop = true;
    bool m_pressing = false;
    bool m_dragMoved = false;
    QPoint m_pressGlobalPos;
    QPoint m_dragOffset;
    QPixmap m_iconPixmap;

    // State 0: Full widget window
    QWidget* m_fullContainer = nullptr;
    QLabel* m_modeLabel = nullptr;
    QLabel* m_clockLabel = nullptr;
    QLabel* m_taskLabel = nullptr;
    QPushButton* m_taskDropdownBtn = nullptr;
    QWidget* m_taskDrawer = nullptr;
    QVBoxLayout* m_taskListLayout = nullptr;
    QLineEdit* m_newTaskInput = nullptr;
    QLabel* m_statsLabel = nullptr;
    QLabel* m_milestoneLabel = nullptr;
    QPushButton* m_modeToggleBtn = nullptr;
    QPushButton* m_startPauseBtn = nullptr;
    QPushButton* m_stopResetBtn = nullptr;
    QHBoxLayout* m_ctrlRow = nullptr;
    QWidget* m_swSecondaryContainer = nullptr;
    QHBoxLayout* m_swSecondaryRow = nullptr;
    QFrame* m_fullSwStudyChip = nullptr;
    QLabel* m_fullSwStudyClock = nullptr;
    QFrame* m_fullSwBreakChip = nullptr;
    QLabel* m_fullSwBreakClock = nullptr;
    bool m_ctrlIsPomo = true;
    QPushButton* m_settingsToggleBtn = nullptr;
    QWidget* m_settingsDrawer = nullptr;
    QSpinBox* m_focusSpin = nullptr;
    QSpinBox* m_shortBreakSpin = nullptr;
    QSpinBox* m_longBreakSpin = nullptr;

    // State 1: First minimization (live timer + play/pause + [break clock in stopwatch] + distraction logger + expand-to-full + collapse-to-icon buttons)
    QWidget* m_compactContainer = nullptr;
    QLabel* m_compactClockLabel = nullptr;
    QPushButton* m_compactPlayPauseBtn = nullptr;
    QLabel* m_compactBreakClockLabel = nullptr;
    QPushButton* m_compactDistractionBtn = nullptr;
    QPushButton* m_compactToFullBtn = nullptr;
    QPushButton* m_compactToIconBtn = nullptr;
};

} // namespace momentum

#pragma once

#include "../../analytics/AnalyticsEngine.h"
#include "../../core/ApplicationController.h"

#include <QMap>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QStackedWidget;
class QTableWidget;
class QVBoxLayout;

namespace momentum {

class SmoothAreaChartWidget;
class StreakCalendarWidget;

class AnalyticsPage : public QWidget {
    Q_OBJECT
public:
    explicit AnalyticsPage(ApplicationController& app, QWidget* parent = nullptr);

    void refresh();

private:
    void switchSection(const QString& sectionKey);

    ApplicationController& m_app;
    AnalyticsRange m_range = AnalyticsRange::Week;
    AnalyticsMetric m_metric = AnalyticsMetric::HoursStudied;
    QString m_activeSection = QStringLiteral("graph");

    QMap<QString, QPushButton*> m_sectionBtns;
    QStackedWidget* m_sectionStack = nullptr;
    QWidget* m_rangeToolbar = nullptr;

    QPushButton* m_dayBtn = nullptr;
    QPushButton* m_weekBtn = nullptr;
    QPushButton* m_monthBtn = nullptr;
    QPushButton* m_yearBtn = nullptr;
    QPushButton* m_lifetimeBtn = nullptr;
    QComboBox* m_metricCombo = nullptr;

    SmoothAreaChartWidget* m_chart = nullptr;
    StreakCalendarWidget* m_calendar = nullptr;

    // Compact 4-card overview strip under Graph
    QLabel* m_ovTotalTimeLbl = nullptr;
    QLabel* m_ovSessionsLbl = nullptr;
    QLabel* m_ovTasksLbl = nullptr;
    QLabel* m_ovStreakLbl = nullptr;

    // Full 10 supporting metric labels inside Metrics view
    QLabel* m_totalTimeLbl = nullptr;
    QLabel* m_pomoCountLbl = nullptr;
    QLabel* m_swCountLbl = nullptr;
    QLabel* m_tasksDoneLbl = nullptr;
    QLabel* m_avgSessLbl = nullptr;
    QLabel* m_distractLbl = nullptr;
    QLabel* m_commitRateLbl = nullptr;
    QLabel* m_streakLbl = nullptr;
    QLabel* m_mpEarnedLbl = nullptr;
    QLabel* m_xpEarnedLbl = nullptr;

    QTableWidget* m_recordsTable = nullptr;
    QComboBox* m_timelineFilter = nullptr;
    QVBoxLayout* m_timelineLayout = nullptr;
};

} // namespace momentum

#pragma once

#include <QWidget>

namespace momentum {

class CircularTimerWidget : public QWidget {
    Q_OBJECT
public:
    explicit CircularTimerWidget(QWidget* parent = nullptr);

    void setDisplay(const QString& timeText,
                    const QString& phaseLabel,
                    const QString& taskLabel,
                    double progress01,
                    bool isRunning,
                    bool isBreak);

    QSize sizeHint() const override { return QSize(300, 300); }
    QSize minimumSizeHint() const override { return QSize(220, 220); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QString m_timeText = QStringLiteral("40:00");
    QString m_phaseLabel = QStringLiteral("FOCUS");
    QString m_taskLabel;
    double m_progress = 0.0;
    bool m_isRunning = false;
    bool m_isBreak = false;
};

} // namespace momentum

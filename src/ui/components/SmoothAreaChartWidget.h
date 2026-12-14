#pragma once

#include "../../models/DomainModels.h"

#include <QList>
#include <QWidget>

namespace momentum {

class SmoothAreaChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit SmoothAreaChartWidget(QWidget* parent = nullptr);

    void setData(const QList<AnalyticsPoint>& points, const QString& unitSuffix);
    QSize minimumSizeHint() const override { return QSize(320, 220); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QList<AnalyticsPoint> m_points;
    QString m_unitSuffix;
    int m_hoverIndex = -1;
};

} // namespace momentum

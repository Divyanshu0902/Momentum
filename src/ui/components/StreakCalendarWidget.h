#pragma once

#include "../../models/DomainModels.h"

#include <QList>
#include <QWidget>

namespace momentum {

class StreakCalendarWidget : public QWidget {
    Q_OBJECT
public:
    explicit StreakCalendarWidget(QWidget* parent = nullptr);

    void setRecords(const QList<StreakDayRecord>& records);
    QSize minimumSizeHint() const override { return QSize(260, 140); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    QList<StreakDayRecord> m_records;
    QList<QRectF> m_cellRects;
};

} // namespace momentum

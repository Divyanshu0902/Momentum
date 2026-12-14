#include "StreakCalendarWidget.h"
#include "../../core/Theme.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

namespace momentum {

StreakCalendarWidget::StreakCalendarWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(140);
}

void StreakCalendarWidget::setRecords(const QList<StreakDayRecord>& records) {
    m_records = records;
    update();
}

void StreakCalendarWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.setPen(QPen(theme::border(), 1.0));
    p.setBrush(theme::cardBackground());
    p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 12, 12);

    m_cellRects.clear();
    if (m_records.isEmpty()) return;

    const int cols = 7;
    const int rows = (m_records.size() + cols - 1) / cols;
    const qreal padX = 16.0;
    const qreal padY = 16.0;
    const qreal gap = 6.0;
    const qreal availW = width() - 2 * padX - (cols - 1) * gap;
    const qreal availH = height() - 2 * padY - (rows - 1) * gap;
    const qreal cellSize = qMax<qreal>(10.0, qMin(availW / cols, availH / qMax(1, rows)));
    const qreal totalW = cols * cellSize + (cols - 1) * gap;
    const qreal startX = (width() - totalW) / 2.0;

    for (int i = 0; i < m_records.size(); ++i) {
        const int r = i / cols;
        const int c = i % cols;
        const QRectF cr(startX + c * (cellSize + gap), padY + r * (cellSize + gap), cellSize, cellSize);
        m_cellRects.append(cr);

        const auto& rec = m_records[i];
        QColor fill("#1E1E1E");
        QColor stroke("#303030");
        if (rec.qualified) {
            fill = theme::accent();
            stroke = theme::accentHover();
        } else if (rec.isRestDay || rec.isEmergencyPause) {
            fill = QColor("#162B20");
            stroke = theme::success();
        } else if (rec.studySeconds > 0) {
            fill = QColor("#3A2716");
            stroke = QColor("#664422");
        }
        p.setPen(QPen(stroke, 1.0));
        p.setBrush(fill);
        p.drawRoundedRect(cr, 4, 4);
    }
}

void StreakCalendarWidget::mouseMoveEvent(QMouseEvent* event) {
    for (int i = 0; i < m_cellRects.size() && i < m_records.size(); ++i) {
        if (m_cellRects[i].contains(event->position())) {
            const auto& rec = m_records[i];
            QString status = QStringLiteral("Not qualified");
            if (rec.qualified) status = QStringLiteral("Qualified (Streak %1)").arg(rec.streakCount);
            else if (rec.isRestDay) status = QStringLiteral("Scheduled Rest Day");
            else if (rec.isEmergencyPause) status = QStringLiteral("Emergency Pause");

            QToolTip::showText(event->globalPosition().toPoint(),
                               QStringLiteral("%1 — %2\nStudy: %3 min | Commitments: %4%")
                                   .arg(rec.localDate, status)
                                   .arg(rec.studySeconds / 60)
                                   .arg(qRound(rec.commitmentPct)),
                               this);
            return;
        }
    }
}

} // namespace momentum

#include "CircularTimerWidget.h"
#include "../../core/Theme.h"

#include <QConicalGradient>
#include <QPainter>
#include <QRadialGradient>
#include <QtMath>

namespace momentum {

CircularTimerWidget::CircularTimerWidget(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CircularTimerWidget::setDisplay(const QString& timeText,
                                     const QString& phaseLabel,
                                     const QString& taskLabel,
                                     double progress01,
                                     bool isRunning,
                                     bool isBreak) {
    m_timeText = timeText;
    m_phaseLabel = phaseLabel;
    m_taskLabel = taskLabel;
    m_progress = qBound(0.0, progress01, 1.0);
    m_isRunning = isRunning;
    m_isBreak = isBreak;
    update();
}

void CircularTimerWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int side = qMin(width(), height()) - 20;
    if (side <= 40) return;

    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal radius = side / 2.0 - 12.0;
    const QRectF arcRect(center.x() - radius, center.y() - radius, radius * 2.0, radius * 2.0);

    const QColor ringColor = m_isBreak ? theme::success() : theme::accent();

    // Subtle restrained warm aura behind active timer ring
    if (m_isRunning) {
        QRadialGradient glow(center, radius + 14.0);
        QColor g1 = ringColor;
        g1.setAlpha(28);
        QColor g2 = ringColor;
        g2.setAlpha(0);
        glow.setColorAt(0.70, g1);
        glow.setColorAt(1.0, g2);
        p.setPen(Qt::NoPen);
        p.setBrush(glow);
        p.drawEllipse(center, radius + 14.0, radius + 14.0);
    }

    // Inner dark surface circle
    p.setPen(QPen(QColor("#262626"), 1.0));
    p.setBrush(QColor("#111111"));
    p.drawEllipse(center, radius - 10.0, radius - 10.0);

    // Background track ring
    const qreal ringWidth = qMax<qreal>(8.0, side * 0.042);
    QPen trackPen(QColor("#242424"), ringWidth, Qt::SolidLine, Qt::RoundCap);
    p.setPen(trackPen);
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(arcRect);

    // Active progress arc
    if (m_progress > 0.001) {
        QPen activePen(ringColor, ringWidth, Qt::SolidLine, Qt::RoundCap);
        p.setPen(activePen);
        const int startAngle = 90 * 16;
        const int spanAngle = -static_cast<int>(std::round(m_progress * 360.0 * 16.0));
        p.drawArc(arcRect, startAngle, spanAngle);
    }

    // Phase label
    QFont phaseFont = font();
    phaseFont.setPixelSize(qMax(10, static_cast<int>(side * 0.052)));
    phaseFont.setBold(true);
    phaseFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.8);
    p.setFont(phaseFont);
    p.setPen(ringColor);
    p.drawText(QRectF(center.x() - radius, center.y() - radius * 0.50, radius * 2.0, 22),
               Qt::AlignCenter, m_phaseLabel.toUpper());

    // Main clock text
    QFont clockFont = font();
    clockFont.setPixelSize(qMax(28, static_cast<int>(side * 0.20)));
    clockFont.setBold(true);
    p.setFont(clockFont);
    p.setPen(theme::textPrimary());
    p.drawText(QRectF(center.x() - radius, center.y() - side * 0.14, radius * 2.0, side * 0.28),
               Qt::AlignCenter, m_timeText);

    // Active task subtitle
    QFont taskFont = font();
    taskFont.setPixelSize(qMax(11, static_cast<int>(side * 0.045)));
    p.setFont(taskFont);
    p.setPen(theme::textSecondary());
    const QString subtitle = m_taskLabel.isEmpty() ? QStringLiteral("Free Focus") : m_taskLabel;
    const QString elided = p.fontMetrics().elidedText(subtitle, Qt::ElideRight, static_cast<int>(radius * 1.45));
    p.drawText(QRectF(center.x() - radius * 0.78, center.y() + radius * 0.25, radius * 1.56, 26),
               Qt::AlignCenter, elided);
}

} // namespace momentum

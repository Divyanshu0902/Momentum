#include "SmoothAreaChartWidget.h"
#include "../../core/Theme.h"

#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace momentum {

SmoothAreaChartWidget::SmoothAreaChartWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumHeight(230);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void SmoothAreaChartWidget::setData(const QList<AnalyticsPoint>& points, const QString& unitSuffix) {
    m_points = points;
    m_unitSuffix = unitSuffix;
    m_hoverIndex = -1;
    update();
}

void SmoothAreaChartWidget::mouseMoveEvent(QMouseEvent* event) {
    if (m_points.isEmpty()) return;
    const QRectF plot(48.0, 20.0, qMax(10.0, width() - 68.0), qMax(10.0, height() - 54.0));
    const qreal x = event->position().x();
    int best = -1;
    qreal bestDist = 1e9;
    const int n = m_points.size();
    for (int i = 0; i < n; ++i) {
        const qreal px = (n == 1) ? plot.center().x() : plot.left() + (plot.width() * i) / (n - 1);
        const qreal dist = qAbs(x - px);
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    if (best != m_hoverIndex) {
        m_hoverIndex = best;
        update();
    }
}

void SmoothAreaChartWidget::leaveEvent(QEvent*) {
    if (m_hoverIndex != -1) {
        m_hoverIndex = -1;
        update();
    }
}

void SmoothAreaChartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    p.setPen(QPen(theme::border(), 1.0));
    p.setBrush(theme::cardBackground());
    p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 14, 14);

    const QRectF plot(52.0, 24.0, qMax(20.0, width() - 76.0), qMax(20.0, height() - 62.0));

    bool hasAnyValue = false;
    double maxVal = 0.0;
    for (const auto& pt : m_points) {
        if (pt.value > 0.0001) hasAnyValue = true;
        if (pt.value > maxVal) maxVal = pt.value;
    }

    if (m_points.isEmpty() || !hasAnyValue) {
        p.setPen(theme::textMuted());
        QFont f = font();
        f.setPixelSize(13);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter,
                   QStringLiteral("No recorded activity in this range yet.\nComplete a focus or study session to see real analytics."));
        return;
    }

    if (m_unitSuffix == QLatin1String("hrs")) {
        if (maxVal < 0.25) maxVal = 0.25;
    } else if (maxVal < 1.0) {
        maxVal = 1.0;
    }
    const double yMax = maxVal * 1.15;

    // Horizontal grid lines & Y axis labels
    QFont axisFont = font();
    axisFont.setPixelSize(11);
    p.setFont(axisFont);

    const int gridRows = 4;
    for (int i = 0; i <= gridRows; ++i) {
        const qreal frac = static_cast<qreal>(i) / gridRows;
        const qreal y = plot.bottom() - frac * plot.height();
        p.setPen(QPen(QColor("#242424"), 1.0, Qt::DashLine));
        p.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

        const double val = frac * yMax;
        p.setPen(theme::textMuted());
        const int yDecimals = (m_unitSuffix == QLatin1String("hrs")) ? (val >= 10.0 ? 1 : 2) : (val >= 10.0 ? 0 : 1);
        p.drawText(QRectF(4, y - 9, 42, 18), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(val, 'f', yDecimals));
    }

    // Build screen coordinates
    const int n = m_points.size();
    QList<QPointF> coords;
    coords.reserve(n);
    for (int i = 0; i < n; ++i) {
        const qreal x = (n == 1) ? plot.center().x() : plot.left() + (plot.width() * i) / (n - 1);
        const qreal y = plot.bottom() - (m_points[i].value / yMax) * plot.height();
        coords.append(QPointF(x, y));
    }

    // Smooth cubic Bezier path
    QPainterPath strokePath;
    strokePath.moveTo(coords[0]);
    for (int i = 0; i < n - 1; ++i) {
        const QPointF& p0 = coords[i];
        const QPointF& p1 = coords[i + 1];
        const qreal dx = (p1.x() - p0.x()) * 0.45;
        strokePath.cubicTo(QPointF(p0.x() + dx, p0.y()),
                           QPointF(p1.x() - dx, p1.y()),
                           p1);
    }

    // Translucent orange gradient fill beneath curve
    QPainterPath fillPath = strokePath;
    fillPath.lineTo(coords.last().x(), plot.bottom());
    fillPath.lineTo(coords.first().x(), plot.bottom());
    fillPath.closeSubpath();

    QLinearGradient areaGrad(0, plot.top(), 0, plot.bottom());
    QColor topCol = theme::accent();
    topCol.setAlpha(105);
    QColor botCol = theme::accent();
    botCol.setAlpha(4);
    areaGrad.setColorAt(0.0, topCol);
    areaGrad.setColorAt(1.0, botCol);
    p.setPen(Qt::NoPen);
    p.setBrush(areaGrad);
    p.drawPath(fillPath);

    // Orange curve stroke
    p.setPen(QPen(theme::accent(), 2.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    p.drawPath(strokePath);

    // X-axis labels (avoid overlap for 30-day charts)
    const int step = (n > 14) ? 5 : (n > 8 ? 2 : 1);
    p.setPen(theme::textMuted());
    for (int i = 0; i < n; ++i) {
        if (i % step == 0 || i == n - 1) {
            p.drawText(QRectF(coords[i].x() - 26, plot.bottom() + 6, 52, 18),
                       Qt::AlignCenter, m_points[i].label);
        }
    }

    // Hover indicator & tooltip
    if (m_hoverIndex >= 0 && m_hoverIndex < n) {
        const QPointF hp = coords[m_hoverIndex];
        p.setPen(QPen(QColor(244, 154, 69, 120), 1.0, Qt::DashLine));
        p.drawLine(QPointF(hp.x(), plot.top()), QPointF(hp.x(), plot.bottom()));

        p.setPen(QPen(theme::mainBackground(), 2.0));
        p.setBrush(theme::accentHover());
        p.drawEllipse(hp, 5.5, 5.5);

        const auto& pt = m_points[m_hoverIndex];
        int tipDecimals = (pt.value >= 10 || pt.value == static_cast<int>(pt.value)) ? 0 : 1;
        if (m_unitSuffix == QLatin1String("hrs")) {
            tipDecimals = (pt.value >= 10.0) ? 1 : 2;
        }
        const QString tip = QStringLiteral("%1: %2 %3")
            .arg(pt.tooltipDetail.isEmpty() ? pt.label : pt.tooltipDetail)
            .arg(pt.value, 0, 'f', tipDecimals)
            .arg(m_unitSuffix);

        QFont tipFont = font();
        tipFont.setPixelSize(11);
        tipFont.setBold(true);
        p.setFont(tipFont);
        const QRect textRect = p.fontMetrics().boundingRect(tip).adjusted(-10, -6, 10, 6);
        qreal tx = hp.x() - textRect.width() / 2.0;
        tx = qBound<qreal>(plot.left(), tx, plot.right() - textRect.width());
        qreal ty = qMax<qreal>(6.0, hp.y() - textRect.height() - 12.0);

        const QRectF box(tx, ty, textRect.width(), textRect.height());
        p.setPen(QPen(theme::accent(), 1.0));
        p.setBrush(theme::elevatedSurface());
        p.drawRoundedRect(box, 6, 6);
        p.setPen(theme::textPrimary());
        p.drawText(box, Qt::AlignCenter, tip);
    }
}

} // namespace momentum

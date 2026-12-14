#include "Theme.h"

#include <cmath>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QWidget>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dwmapi.h>
#endif

namespace momentum::theme {

QString buildAppStylesheet() {
    return QStringLiteral(R"(
        QWidget {
            background-color: #080808;
            color: #F4F4F4;
            font-family: "Segoe UI Variable", "Segoe UI", "Inter", sans-serif;
            font-size: 13px;
        }
        QMainWindow, QDialog {
            background-color: #080808;
        }
        QFrame#Card, QWidget#Card {
            background-color: #171717;
            border: 1px solid #303030;
            border-radius: 14px;
        }
        QFrame#HeroCard {
            background-color: #171717;
            border: 1px solid #303030;
            border-radius: 16px;
        }
        QFrame#SubtleCard {
            background-color: #131313;
            border: 1px solid #282828;
            border-radius: 12px;
        }
        QFrame#NorthStarCard {
            background-color: #151515;
            border: 1px solid #2B2B2B;
            border-left: 3px solid #F49A45;
            border-radius: 12px;
        }
        QFrame#ElevatedCard {
            background-color: #222222;
            border: 1px solid #303030;
            border-radius: 12px;
        }
        QFrame#WidgetDrawer {
            background-color: #1B1B1B;
            border: 1px solid #2E2E2E;
            border-radius: 10px;
        }
        QFrame#NavContainer {
            background-color: #191919;
            border: 1px solid #303030;
            border-radius: 20px;
        }
        QLabel {
            background: transparent;
            color: #F4F4F4;
        }
        QLabel#SecondaryText {
            color: #A5A5A5;
        }
        QLabel#MutedText {
            color: #777777;
        }
        QLabel#AccentText {
            color: #F49A45;
            font-weight: 600;
        }
        QLabel#HeroTitle {
            font-size: 22px;
            font-weight: 700;
            color: #F4F4F4;
        }
        QLabel#SectionTitle {
            font-size: 18px;
            font-weight: 700;
            color: #F4F4F4;
        }
        QLabel#CardTitle {
            font-size: 14px;
            font-weight: 600;
            color: #F4F4F4;
        }
        QLabel#MetricValue {
            font-size: 24px;
            font-weight: 700;
            color: #F4F4F4;
        }
        QPushButton {
            background-color: #222222;
            color: #F4F4F4;
            border: 1px solid #303030;
            border-radius: 10px;
            padding: 7px 14px;
            font-weight: 600;
        }
        QPushButton:hover {
            background-color: #2A2A2A;
            border-color: #F49A45;
        }
        QPushButton:pressed {
            background-color: #1A1A1A;
        }
        QPushButton:disabled {
            color: #777777;
            background-color: #141414;
            border-color: #242424;
        }
        QPushButton#IconButton {
            background-color: #222222;
            color: #F4F4F4;
            border: 1px solid #303030;
            border-radius: 8px;
            padding: 0px;
        }
        QPushButton#IconButton:hover {
            background-color: #2C2C2C;
            border-color: #F49A45;
        }
        QPushButton#PrimaryIconButton {
            background-color: #F49A45;
            color: #080808;
            border: none;
            border-radius: 8px;
            padding: 0px;
            font-weight: 700;
        }
        QPushButton#PrimaryIconButton:hover {
            background-color: #FFAE62;
        }
        QPushButton#GhostButton {
            background-color: transparent;
            color: #A5A5A5;
            border: none;
            border-radius: 8px;
            padding: 4px 8px;
            font-weight: 600;
        }
        QPushButton#GhostButton:hover {
            color: #F4F4F4;
            background-color: #222222;
        }
        QPushButton#SegmentPill {
            background-color: transparent;
            color: #A5A5A5;
            border: none;
            border-radius: 8px;
            padding: 5px 12px;
            font-weight: 600;
            font-size: 12px;
        }
        QPushButton#SegmentPill:hover {
            color: #F4F4F4;
        }
        QPushButton#SegmentPill[active="true"] {
            background-color: #222222;
            color: #F49A45;
            border: 1px solid #383838;
        }
        QPushButton#PrimaryButton {
            background-color: #F49A45;
            color: #080808;
            border: none;
            font-weight: 700;
        }
        QPushButton#PrimaryButton:hover {
            background-color: #FFAE62;
        }
        QPushButton#PrimaryButton:disabled {
            background-color: #4D351E;
            color: #888888;
        }
        QPushButton#DangerButton {
            background-color: #2B1616;
            color: #DB6666;
            border: 1px solid #592C2C;
        }
        QPushButton#DangerButton:hover {
            background-color: #3D1D1D;
            border-color: #DB6666;
        }
        QPushButton#SuccessButton {
            background-color: #162B20;
            color: #65B98A;
            border: 1px solid #2A5740;
        }
        QPushButton#SuccessButton:hover {
            background-color: #1E3A2B;
            border-color: #65B98A;
        }
        QPushButton#NavPill {
            background-color: transparent;
            color: #A5A5A5;
            border: none;
            border-radius: 15px;
            padding: 6px 14px;
            font-weight: 600;
            font-size: 12.5px;
        }
        QPushButton#NavPill:hover {
            color: #F4F4F4;
            background-color: #222222;
        }
        QPushButton#NavPill[active="true"] {
            background-color: #F49A45;
            color: #080808;
            font-weight: 700;
        }
        QLineEdit, QTextEdit, QPlainTextEdit, QComboBox, QDateEdit, QTimeEdit {
            background-color: #111111;
            color: #F4F4F4;
            border: 1px solid #303030;
            border-radius: 8px;
            padding: 6px 10px;
            selection-background-color: #F49A45;
            selection-color: #080808;
        }
        QSpinBox, QDoubleSpinBox {
            background-color: #111111;
            color: #F4F4F4;
            border: 1px solid #303030;
            border-radius: 8px;
            padding: 3px 10px;
            min-height: 22px;
            selection-background-color: #F49A45;
            selection-color: #080808;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QComboBox:focus {
            border-color: #F49A45;
        }
        QComboBox QAbstractItemView {
            background-color: #171717;
            color: #F4F4F4;
            border: 1px solid #303030;
            selection-background-color: #F49A45;
            selection-color: #080808;
        }
        QTabWidget::pane {
            border: 1px solid #303030;
            border-radius: 12px;
            background-color: #111111;
            top: -1px;
        }
        QTabBar::tab {
            background-color: #171717;
            color: #A5A5A5;
            border: 1px solid #303030;
            border-bottom: none;
            border-top-left-radius: 10px;
            border-top-right-radius: 10px;
            padding: 8px 16px;
            margin-right: 4px;
            font-weight: 600;
        }
        QTabBar::tab:selected {
            background-color: #222222;
            color: #F49A45;
            border-color: #F49A45;
        }
        QScrollArea {
            border: none;
            background: transparent;
        }
        QScrollBar:vertical {
            background: #111111;
            width: 8px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical {
            background: #303030;
            border-radius: 4px;
            min-height: 24px;
        }
        QScrollBar::handle:vertical:hover {
            background: #F49A45;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            background: #111111;
            height: 8px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal {
            background: #303030;
            border-radius: 4px;
        }
        QProgressBar {
            background-color: #222222;
            border: 1px solid #303030;
            border-radius: 6px;
            text-align: center;
            color: #F4F4F4;
            height: 12px;
            font-size: 10px;
        }
        QProgressBar::chunk {
            background-color: #F49A45;
            border-radius: 5px;
        }
        QCheckBox {
            spacing: 8px;
            color: #F4F4F4;
            background: transparent;
        }
        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border-radius: 5px;
            border: 1px solid #303030;
            background-color: #111111;
        }
        QCheckBox::indicator:checked {
            background-color: #F49A45;
            border-color: #F49A45;
        }
        QTableWidget, QListWidget {
            background-color: #111111;
            border: 1px solid #303030;
            border-radius: 10px;
            gridline-color: #242424;
            alternate-background-color: #151515;
        }
        QHeaderView::section {
            background-color: #191919;
            color: #A5A5A5;
            border: none;
            border-bottom: 1px solid #303030;
            padding: 6px 10px;
            font-weight: 600;
        }
        QMenu {
            background-color: #171717;
            color: #F4F4F4;
            border: 1px solid #303030;
            border-radius: 8px;
            padding: 4px;
        }
        QMenu::item:selected {
            background-color: #F49A45;
            color: #080808;
            border-radius: 4px;
        }
        QToolTip {
            background-color: #222222;
            color: #F4F4F4;
            border: 1px solid #F49A45;
            border-radius: 6px;
            padding: 4px 8px;
        }
    )");
}

QIcon makeVectorIcon(VectorIconKind kind, const QColor& color, int logicalSize) {
    const int scale = 2;
    const int sz = logicalSize * scale;
    QPixmap pm(sz, sz);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(scale, scale);
    const qreal s = logicalSize;

    switch (kind) {
    case VectorIconKind::Play: {
        QPainterPath path;
        path.moveTo(s * 0.28, s * 0.18);
        path.lineTo(s * 0.80, s * 0.50);
        path.lineTo(s * 0.28, s * 0.82);
        path.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawPath(path);
        break;
    }
    case VectorIconKind::Pause: {
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawRoundedRect(QRectF(s * 0.24, s * 0.20, s * 0.19, s * 0.60), 1.5, 1.5);
        p.drawRoundedRect(QRectF(s * 0.57, s * 0.20, s * 0.19, s * 0.60), 1.5, 1.5);
        break;
    }
    case VectorIconKind::Distraction: {
        // Alert circle with crisp exclamation / lightning mark
        p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QRectF(s * 0.14, s * 0.14, s * 0.72, s * 0.72));
        p.drawLine(QPointF(s * 0.50, s * 0.29), QPointF(s * 0.50, s * 0.54));
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPointF(s * 0.50, s * 0.69), s * 0.065, s * 0.065);
        break;
    }
    case VectorIconKind::MinimizeBar: {
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(s * 0.22, s * 0.54), QPointF(s * 0.78, s * 0.54));
        break;
    }
    case VectorIconKind::CollapseToIcon: {
        // Concentric dot inside subtle ring (collapse to mini icon)
        p.setPen(QPen(color, 1.5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(QRectF(s * 0.18, s * 0.18, s * 0.64, s * 0.64));
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawEllipse(QPointF(s * 0.50, s * 0.50), s * 0.16, s * 0.16);
        break;
    }
    case VectorIconKind::ExpandWindow: {
        p.setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(s * 0.25, s * 0.75), QPointF(s * 0.75, s * 0.25));
        p.drawLine(QPointF(s * 0.42, s * 0.25), QPointF(s * 0.75, s * 0.25));
        p.drawLine(QPointF(s * 0.75, s * 0.25), QPointF(s * 0.75, s * 0.58));
        break;
    }
    case VectorIconKind::Refresh: {
        p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(s * 0.22, s * 0.22, s * 0.56, s * 0.56), 45 * 16, 265 * 16);
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        QPainterPath arrow;
        arrow.moveTo(s * 0.72, s * 0.14);
        arrow.lineTo(s * 0.84, s * 0.36);
        arrow.lineTo(s * 0.58, s * 0.34);
        arrow.closeSubpath();
        p.drawPath(arrow);
        break;
    }
    case VectorIconKind::Settings: {
        const QPointF c(s * 0.5, s * 0.5);
        p.setPen(QPen(color, 1.5, Qt::SolidLine, Qt::RoundCap));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(c, s * 0.16, s * 0.16);
        p.drawEllipse(c, s * 0.28, s * 0.28);
        for (int i = 0; i < 8; ++i) {
            const qreal ang = i * 3.14159265 / 4.0;
            const QPointF p1(c.x() + std::cos(ang) * s * 0.28, c.y() + std::sin(ang) * s * 0.28);
            const QPointF p2(c.x() + std::cos(ang) * s * 0.40, c.y() + std::sin(ang) * s * 0.40);
            p.drawLine(p1, p2);
        }
        break;
    }
    case VectorIconKind::ChevronDown: {
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        QPainterPath path;
        path.moveTo(s * 0.22, s * 0.36);
        path.lineTo(s * 0.50, s * 0.66);
        path.lineTo(s * 0.78, s * 0.36);
        p.drawPath(path);
        break;
    }
    case VectorIconKind::ChevronUp: {
        p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        QPainterPath path;
        path.moveTo(s * 0.22, s * 0.64);
        path.lineTo(s * 0.50, s * 0.34);
        path.lineTo(s * 0.78, s * 0.64);
        p.drawPath(path);
        break;
    }
    }

    pm.setDevicePixelRatio(scale);
    return QIcon(pm);
}

void applyDarkTitleBar(QWidget* window) {
#ifdef Q_OS_WIN
    if (!window) return;
    HWND hwnd = reinterpret_cast<HWND>(window->winId());
    if (!hwnd) return;
    BOOL useDark = TRUE;
    // DWMWA_USE_IMMUTABLE_DARK_MODE = 20
    DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark));
    // DWMWA_CAPTION_COLOR = 35
    COLORREF captionColor = RGB(8, 8, 8);
    DwmSetWindowAttribute(hwnd, 35, &captionColor, sizeof(captionColor));
#else
    Q_UNUSED(window);
#endif
}

} // namespace momentum::theme

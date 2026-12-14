#pragma once

#include <QColor>
#include <QIcon>
#include <QString>

class QWidget;

namespace momentum::theme {

inline constexpr const char* kBgMain         = "#080808";
inline constexpr const char* kBgSecondary    = "#111111";
inline constexpr const char* kBgNav          = "#191919";
inline constexpr const char* kBgCard         = "#171717";
inline constexpr const char* kBgElevated     = "#222222";
inline constexpr const char* kAccent         = "#F49A45";
inline constexpr const char* kAccentHover    = "#FFAE62";
inline constexpr const char* kTextPrimary    = "#F4F4F4";
inline constexpr const char* kTextSecondary  = "#A5A5A5";
inline constexpr const char* kTextMuted      = "#777777";
inline constexpr const char* kBorder         = "#303030";
inline constexpr const char* kSuccess        = "#65B98A";
inline constexpr const char* kWarning        = "#E6B45F";
inline constexpr const char* kError          = "#DB6666";

inline QColor mainBackground()   { return QColor(kBgMain); }
inline QColor secondaryBg()      { return QColor(kBgSecondary); }
inline QColor navBackground()    { return QColor(kBgNav); }
inline QColor cardBackground()   { return QColor(kBgCard); }
inline QColor elevatedSurface()  { return QColor(kBgElevated); }
inline QColor accent()           { return QColor(kAccent); }
inline QColor accentHover()      { return QColor(kAccentHover); }
inline QColor textPrimary()      { return QColor(kTextPrimary); }
inline QColor textSecondary()    { return QColor(kTextSecondary); }
inline QColor textMuted()        { return QColor(kTextMuted); }
inline QColor border()           { return QColor(kBorder); }
inline QColor success()          { return QColor(kSuccess); }
inline QColor warning()          { return QColor(kWarning); }
inline QColor error()            { return QColor(kError); }

enum class VectorIconKind {
    Play,
    Pause,
    Distraction,
    MinimizeBar,
    CollapseToIcon,
    ExpandWindow,
    Refresh,
    Settings,
    ChevronDown,
    ChevronUp
};

QIcon makeVectorIcon(VectorIconKind kind, const QColor& color = QColor(kTextPrimary), int logicalSize = 16);
QString buildAppStylesheet();
void applyDarkTitleBar(QWidget* window);

} // namespace momentum::theme

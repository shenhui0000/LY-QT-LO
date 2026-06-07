#pragma once
#include <QString>
#include <QLinearGradient>
#include <QColor>

// LY-Tauri 设计系统 1:1 复刻
namespace LyStyle {

// ======================== 颜色 ========================
inline constexpr const char* kTextTitle     = "#21324b";
inline constexpr const char* kTextPrimary   = "#35506c";
inline constexpr const char* kTextSecondary = "#6f85a0";
inline constexpr const char* kTextMuted     = "#97aac0";

inline constexpr const char* kAccent        = "#3951e3";
inline constexpr const char* kAccentStrong  = "#2c42c8";
inline constexpr const char* kAccentSoft    = "rgba(57,81,227,0.14)";

inline constexpr const char* kSuccess       = "#198f61";
inline constexpr const char* kSuccessSoft   = "rgba(25,143,97,0.14)";
inline constexpr const char* kWarning       = "#b57714";
inline constexpr const char* kWarningSoft   = "rgba(234,179,8,0.16)";
inline constexpr const char* kDanger        = "#cf4b73";
inline constexpr const char* kDangerSoft    = "rgba(239,68,68,0.14)";

inline constexpr const char* kBorderSoft    = "rgba(176,198,224,0.42)";
inline constexpr const char* kBorderStrong  = "rgba(167,191,221,0.74)";
inline constexpr const char* kGlassBorder   = "rgba(255,255,255,0.72)";

// ======================== 渐变背景 ========================
// 注意：Qt 的 linear-gradient 语法与 CSS 不同，需要用 QLinearGradient
// 这里用近似纯色作为回退，QSS 只能用 qlineargradient
inline constexpr const char* kWindowSurface = "qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #d4e1f8, stop:0.24 #e2eaf6, stop:0.58 #f3f3f0, stop:1 #ffffff)";

inline constexpr const char* kWindowSurfaceStrong = "qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #dbe6f9, stop:0.30 #e9eff8, stop:0.64 #f6f5f2, stop:1 #ffffff)";

inline constexpr const char* kPanelSurface = "qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #dde8f7, stop:0.24 #edf1f7, stop:0.58 #f6f5f2, stop:1 #ffffff)";

inline constexpr const char* kPanelSurfaceStrong = "qlineargradient(x1:0,y1:0,x2:1,y2:0,"
    "stop:0 #e0e9f8, stop:0.28 #edf2f8, stop:0.64 #f7f6f3, stop:1 #ffffff)";

inline constexpr const char* kSidebarSurface = "qlineargradient(x1:0,y1:0,x2:0,y2:1,"
    "stop:0 #e4ecf8, stop:0.38 #eef3f8, stop:0.72 #f7f6f2, stop:1 #ffffff)";

inline constexpr const char* kAccentGradient = "qlineargradient(x1:0,y1:0,x2:1,y2:1,"
    "stop:0 #465aea, stop:1 #2c42c8)";

// ======================== 字体 ========================
inline constexpr const char* kFontFamily = "-apple-system,BlinkMacSystemFont,Segoe UI,PingFang SC,Microsoft YaHei,sans-serif";
inline constexpr int kBaseFontSize = 14;

// ======================== 尺寸 ========================
inline constexpr int kFloatBallSize   = 50;
inline constexpr int kBallIconSize    = 48;
inline constexpr int kMainPanelWidth  = 460;
inline constexpr int kMainPanelHeight = 700;
inline constexpr int kWorkspaceRadius = 14;
inline constexpr int kCardRadius      = 10;
inline constexpr int kInputRadius     = 10;
inline constexpr int kPillRadius      = 999;
inline constexpr int kMessageRadius   = 14;
inline constexpr int kRailWidth       = 84;
inline constexpr int kHeaderHeight    = 52;

// ======================== QSS 基础样式表 ========================
inline QString globalStyleSheet() {
    return QStringLiteral(R"(
        * {
            font-family: %1;
            font-size: 14px;
        }
        /* 滚动条 */
        QScrollBar:vertical {
            width: 4px;
            background: transparent;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: rgba(105,132,165,0.26);
            border-radius: 2px;
            min-height: 20px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0;
        }
        QScrollBar:horizontal {
            height: 0;
        }
    )").arg(kFontFamily);
}

// ======================== 全局面板样式 ========================
inline QString workspacePanelStyle() {
    return QStringLiteral(R"(
        LyWorkspacePanel {
            background: %1;
            border-radius: 14px;
            border: 1px solid %2;
        }
    )").arg(kWindowSurface, kGlassBorder);
}

// ======================== QLinearGradient 辅助 ========================
inline QLinearGradient windowGradient(const QRectF &rect) {
    QLinearGradient g(rect.topLeft(), rect.topRight());
    g.setColorAt(0.0,  QColor("#d4e1f8"));
    g.setColorAt(0.24, QColor("#e2eaf6"));
    g.setColorAt(0.58, QColor("#f3f3f0"));
    g.setColorAt(1.0,  QColor("#ffffff"));
    return g;
}

inline QLinearGradient headerGradient(const QRectF &rect) {
    QLinearGradient g(rect.topLeft(), rect.topRight());
    g.setColorAt(0.0,  QColor("#dbe6f9"));
    g.setColorAt(0.30, QColor("#e9eff8"));
    g.setColorAt(0.64, QColor("#f6f5f2"));
    g.setColorAt(1.0,  QColor("#ffffff"));
    return g;
}

inline QLinearGradient accentGradient(const QRectF &rect) {
    QLinearGradient g(rect.topLeft(), rect.bottomRight());
    g.setColorAt(0.0, QColor("#465aea"));
    g.setColorAt(1.0, QColor("#2c42c8"));
    return g;
}

inline QLinearGradient sidebarGradient(const QRectF &rect) {
    QLinearGradient g(rect.topLeft(), rect.bottomLeft());
    g.setColorAt(0.0,  QColor("#e4ecf8"));
    g.setColorAt(0.38, QColor("#eef3f8"));
    g.setColorAt(0.72, QColor("#f7f6f2"));
    g.setColorAt(1.0,  QColor("#ffffff"));
    return g;
}

} // namespace LyStyle

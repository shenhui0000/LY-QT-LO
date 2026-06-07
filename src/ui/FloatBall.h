#pragma once
#include <QWidget>
#include <QPoint>
#include <QPixmap>
#include <QJsonObject>

class QLabel;
class QTimer;

// ── Mini 气泡态（对应 LY-Tauri FloatPanel mini 模式）──────────────
// 整体是一个 Tool 窗口：左边 50×50 悬浮球 + 右边气泡卡片（可选）
class FloatBall : public QWidget {
    Q_OBJECT
public:
    explicit FloatBall(QWidget *parent = nullptr);

    void setAlert(bool alert);
    void setBusy(bool busy);

    // 气泡内容（与 LY-Tauri bubbleCompactTitle/Subtitle/Level 对应）
    void showBubble(const QString &title, const QString &subtitle,
                    const QString &level = "info",   // "info"|"success"|"warning"|"error"
                    const QString &patientLabel = {});
    void hideBubble();

signals:
    void clicked();          // 展开主面板
    void moved(QPoint pos);

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    bool eventFilter(QObject *obj, QEvent *ev) override;

private:
    void rebuildLayout();
    void updateBubbleStyle();

    static constexpr int kBallSize   = 50;
    static constexpr int kBubbleW    = 220;
    static constexpr int kBubbleH    = 50;

    QPixmap m_icon;
    bool    m_alert    = false;
    bool    m_busy     = false;
    bool    m_dragging = false;
    QPoint  m_dragOffset;
    float   m_busyAngle = 0;
    QTimer *m_spinTimer = nullptr;

    // Bubble state
    bool    m_bubbleVisible = false;
    QString m_bubbleTitle;
    QString m_bubbleSubtitle;
    QString m_bubbleLevel;    // info | success | warning | error
    QString m_patientLabel;

    // Bubble sub-widgets (owned by layout)
    QWidget *m_bubbleCard   = nullptr;
    QLabel  *m_patientLbl   = nullptr;
    QLabel  *m_titleLbl     = nullptr;
    QLabel  *m_subtitleLbl  = nullptr;
    QLabel  *m_levelBar     = nullptr;
};

#pragma once
#include <QWidget>
#include <QLabel>
#include <QPropertyAnimation>

// 轻量气泡通知：右下角淡入淡出，2秒后自动消失
// 纯 Qt 自绘，Win7 兼容，不依赖系统通知
class BubbleNotify : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal opacity READ windowOpacity WRITE setWindowOpacity)
public:
    explicit BubbleNotify(QWidget *parent = nullptr);

    void show(const QString &title, const QString &body,
              const QString &level = "info");  // level: info/warning/error

protected:
    void paintEvent(QPaintEvent *) override;

private slots:
    void onFadeOutFinished();

private:
    QLabel             *m_title  = nullptr;
    QLabel             *m_body   = nullptr;
    QPropertyAnimation *m_anim   = nullptr;
    QTimer             *m_timer  = nullptr;
    QString             m_level;
};

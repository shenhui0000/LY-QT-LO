#include "BubbleNotify.h"
#include <QPainter>
#include <QVBoxLayout>
#include <QTimer>
#include <QScreen>
#include <QGuiApplication>

BubbleNotify::BubbleNotify(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setMinimumWidth(260);
    setMaximumWidth(340);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 10, 14, 10);
    layout->setSpacing(4);

    m_title = new QLabel(this);
    m_title->setStyleSheet("font-weight:bold; font-size:13px; color:#1a2a3a;");
    m_body  = new QLabel(this);
    m_body->setWordWrap(true);
    m_body->setStyleSheet("font-size:12px; color:#334455;");
    layout->addWidget(m_title);
    layout->addWidget(m_body);

    m_anim  = new QPropertyAnimation(this, "opacity", this);
    m_anim->setDuration(350);
    connect(m_anim, &QPropertyAnimation::finished, this, &BubbleNotify::onFadeOutFinished);

    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this]{
        m_anim->setStartValue(1.0);
        m_anim->setEndValue(0.0);
        m_anim->start();
    });
}

void BubbleNotify::show(const QString &title, const QString &body, const QString &level) {
    m_level = level;
    m_title->setText(title);
    m_body->setText(body);
    adjustSize();

    // 定位到屏幕右下角
    QRect screen = QGuiApplication::primaryScreen()->availableGeometry();
    move(screen.right() - width() - 16, screen.bottom() - height() - 16);

    setWindowOpacity(0.0);
    QWidget::show();
    m_anim->stop();
    m_anim->setStartValue(0.0);
    m_anim->setEndValue(1.0);
    m_anim->start();
    m_timer->start(2500);
}

void BubbleNotify::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QColor accent = (m_level == "error")   ? QColor(200, 50, 50)
                  : (m_level == "warning") ? QColor(230, 150, 30)
                                           : QColor(30, 120, 255);

    p.setPen(Qt::NoPen);
    p.setBrush(QColor(250, 252, 255, 240));
    p.drawRoundedRect(rect(), 10, 10);

    // 左侧色条
    p.setBrush(accent);
    p.drawRoundedRect(0, 0, 4, height(), 2, 2);
}

void BubbleNotify::onFadeOutFinished() {
    if (windowOpacity() < 0.1) hide();
}

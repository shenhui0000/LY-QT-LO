#include "FloatBall.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTimer>
#include <QVBoxLayout>

FloatBall::FloatBall(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(kBallSize, kBallSize);

    m_icon = QPixmap(QStringLiteral(":/icons/ball_icon.png"));

    m_spinTimer = new QTimer(this);
    m_spinTimer->setInterval(16);
    connect(m_spinTimer, &QTimer::timeout, this, [this]{
        m_busyAngle += 6.0f;
        if (m_busyAngle >= 360.0f) m_busyAngle -= 360.0f;
        // Only repaint the ball region
        update(0, 0, kBallSize, kBallSize);
    });
}

void FloatBall::setAlert(bool alert) {
    if (m_alert == alert) return;
    m_alert = alert;
    update(0, 0, kBallSize, kBallSize);
}

void FloatBall::setBusy(bool busy) {
    if (m_busy == busy) return;
    m_busy = busy;
    busy ? m_spinTimer->start() : m_spinTimer->stop();
    update(0, 0, kBallSize, kBallSize);
}

// ── Bubble ────────────────────────────────────────────────────────

void FloatBall::showBubble(const QString &title, const QString &subtitle,
                            const QString &level, const QString &patientLabel)
{
    m_bubbleTitle    = title;
    m_bubbleSubtitle = subtitle;
    m_bubbleLevel    = level;
    m_patientLabel   = patientLabel;
    m_bubbleVisible  = true;
    rebuildLayout();
}

void FloatBall::hideBubble() {
    if (!m_bubbleVisible) return;
    m_bubbleVisible = false;
    rebuildLayout();
}

void FloatBall::rebuildLayout() {
    // Remove existing bubble card
    if (m_bubbleCard) { m_bubbleCard->deleteLater(); m_bubbleCard = nullptr; }

    if (!m_bubbleVisible) {
        setFixedSize(kBallSize, kBallSize);
        return;
    }

    // Expand window to ball + bubble
    setFixedSize(kBallSize + kBubbleW, kBallSize);

    // Build bubble card
    m_bubbleCard = new QWidget(this);
    m_bubbleCard->setGeometry(kBallSize, 0, kBubbleW, kBallSize);
    m_bubbleCard->setCursor(Qt::PointingHandCursor);
    m_bubbleCard->show();

    // Level bar (4px left edge)
    m_levelBar = new QLabel(m_bubbleCard);
    m_levelBar->setGeometry(0, 0, 4, kBallSize);
    updateBubbleStyle();

    // Content area
    auto *content = new QWidget(m_bubbleCard);
    content->setGeometry(4, 0, kBubbleW - 4 - 24, kBallSize);
    auto *lay = new QVBoxLayout(content);
    lay->setContentsMargins(8, 7, 4, 7);
    lay->setSpacing(2);

    if (!m_patientLabel.isEmpty()) {
        m_patientLbl = new QLabel(m_patientLabel);
        m_patientLbl->setStyleSheet(
            QStringLiteral("font-size:10px;color:#64748b;font-weight:600;"));
        lay->addWidget(m_patientLbl);
    }

    m_titleLbl = new QLabel(m_bubbleTitle);
    m_titleLbl->setStyleSheet(QStringLiteral("font-size:12px;font-weight:700;color:#0f172a;"));
    m_titleLbl->setWordWrap(false);
    m_titleLbl->setMaximumWidth(kBubbleW - 40);
    lay->addWidget(m_titleLbl);

    if (!m_bubbleSubtitle.isEmpty()) {
        m_subtitleLbl = new QLabel(m_bubbleSubtitle);
        m_subtitleLbl->setStyleSheet(
            QStringLiteral("font-size:11px;color:#64748b;line-height:1.4;"));
        m_subtitleLbl->setWordWrap(true);
        m_subtitleLbl->setMaximumWidth(kBubbleW - 40);
        lay->addWidget(m_subtitleLbl);
    }

    // Dismiss button
    auto *dismiss = new QLabel(QStringLiteral("×"), m_bubbleCard);
    dismiss->setGeometry(kBubbleW - 22, (kBallSize - 18) / 2, 18, 18);
    dismiss->setAlignment(Qt::AlignCenter);
    dismiss->setStyleSheet(
        QStringLiteral("background:rgba(0,0,0,0.06);border-radius:9px;"
                       "font-size:13px;color:#94a3b8;"));
    dismiss->setCursor(Qt::PointingHandCursor);
    // Make it clickable via mouse events on FloatBall
    dismiss->setObjectName("dismissBtn");

    m_bubbleCard->installEventFilter(this);
}

void FloatBall::updateBubbleStyle() {
    if (!m_levelBar) return;
    const QString color =
        m_bubbleLevel == "error"   ? "#e53935" :
        m_bubbleLevel == "warning" ? "#f59e0b" :
        m_bubbleLevel == "success" ? "#18a058" : "#3951e3";
    m_levelBar->setStyleSheet(QStringLiteral(
        "background:%1;border-radius:0;").arg(color));
    // Bubble card bg
    if (m_bubbleCard)
        m_bubbleCard->setStyleSheet(QStringLiteral(
            "QWidget{background:#ffffff;border-radius:0 16px 16px 0;"
            "border:1px solid rgba(0,0,0,0.06);}"));
}

// ── Paint ─────────────────────────────────────────────────────────

void FloatBall::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    // White circular background for ball
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffffff"));
    p.drawEllipse(QRectF(0, 0, kBallSize, kBallSize));

    // Status ring
    if (m_busy) {
        QConicalGradient cg(25, 25, m_busyAngle);
        cg.setColorAt(0.0, QColor(57, 81, 227, 210));
        cg.setColorAt(0.4, QColor(57, 81, 227, 80));
        cg.setColorAt(1.0, QColor(57, 81, 227, 0));
        p.setPen(QPen(cg, 2.0));
    } else if (m_alert) {
        p.setPen(QPen(QColor("#f59e0b"), 2.0));
    } else {
        p.setPen(QPen(QColor(176, 198, 224, 130), 2.0));
    }
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(QRectF(1, 1, kBallSize - 2, kBallSize - 2));

    // Icon (clipped to circle)
    if (!m_icon.isNull()) {
        QPainterPath clip;
        clip.addEllipse(QRectF(2, 2, kBallSize - 4, kBallSize - 4));
        p.setClipPath(clip);
        p.drawPixmap(QRect(2, 2, kBallSize - 4, kBallSize - 4),
                     m_icon.scaled(kBallSize - 4, kBallSize - 4,
                                   Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
}

// ── Mouse ─────────────────────────────────────────────────────────

void FloatBall::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    m_dragging   = false;
    m_dragOffset = e->pos();
}

void FloatBall::mouseMoveEvent(QMouseEvent *e) {
    if (!(e->buttons() & Qt::LeftButton)) return;
    if (!m_dragging && (e->pos() - m_dragOffset).manhattanLength() > 4)
        m_dragging = true;
    if (m_dragging)
        move(frameGeometry().topLeft() + e->pos() - m_dragOffset);
}

void FloatBall::mouseReleaseEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    if (m_dragging) {
        emit moved(pos());
    } else {
        // Click on ball area → toggle main panel
        if (e->pos().x() < kBallSize) {
            m_alert = false;
            update(0, 0, kBallSize, kBallSize);
            hideBubble();
            emit clicked();
        }
    }
    m_dragging = false;
}

bool FloatBall::eventFilter(QObject *obj, QEvent *ev) {
    if (obj == m_bubbleCard && ev->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent*>(ev);
        // Check dismiss button area
        if (m_bubbleCard) {
            QLabel *dismiss = m_bubbleCard->findChild<QLabel*>("dismissBtn");
            if (dismiss && dismiss->geometry().contains(me->pos())) {
                hideBubble();
                return true;
            }
        }
        hideBubble();
        emit clicked();
        return true;
    }
    return QWidget::eventFilter(obj, ev);
}

#include "DiagnosisView.h"
#include "ui/LyStyle.h"
#include <QHBoxLayout>
#include <QJsonArray>
#include <QLabel>
#include <QPixmap>
#include <QScrollArea>
#include <QVBoxLayout>

using namespace LyStyle;

DiagnosisView::DiagnosisView(QWidget *parent) : QWidget(parent) {
    buildUi();
    showEmpty();
}

void DiagnosisView::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(6);

    m_scroll = new QScrollArea;
    m_scroll->setWidgetResizable(true);
    m_scroll->setFrameShape(QFrame::NoFrame);
    m_scroll->setStyleSheet(QStringLiteral(R"(
        QScrollArea { border:none; background:transparent; }
        QScrollBar:vertical { width:4px; background:transparent; margin:4px 0; }
        QScrollBar::handle:vertical {
            background:rgba(176,198,224,0.4); border-radius:2px; min-height:20px;
        }
    )"));

    m_container = new QWidget;
    auto *containerLayout = new QVBoxLayout(m_container);
    containerLayout->setContentsMargins(6, 8, 6, 8);
    containerLayout->setSpacing(12);
    containerLayout->addStretch();
    m_scroll->setWidget(m_container);
    root->addWidget(m_scroll, 1);

    auto *footer = new QLabel(QStringLiteral("内容由 AI 生成，仅供参考"));
    footer->setAlignment(Qt::AlignCenter);
    footer->setStyleSheet(QStringLiteral("color:%1; font-size:11px; padding:4px;").arg(kTextMuted));
    root->addWidget(footer);
}

void DiagnosisView::showResult(const QJsonObject &aiResult, const QJsonObject & /*extracted*/) {
    clearCards();

    const auto messages = aiResult.value(QStringLiteral("messages")).toArray();
    for (const auto &messageValue : messages) {
        const auto message = messageValue.toObject();
        addCard(
            message.value(QStringLiteral("name")).toString(),
            message.value(QStringLiteral("message")).toString().isEmpty()
                ? message.value(QStringLiteral("content")).toString()
                : message.value(QStringLiteral("message")).toString(),
            message.value(QStringLiteral("level")).toString(QStringLiteral("info")),
            message.value(QStringLiteral("color")).toString());
    }

    QString summary = aiResult.value(QStringLiteral("raw_text")).toString();
    if (summary.isEmpty()) summary = aiResult.value(QStringLiteral("summary")).toString();
    if (!summary.isEmpty()) {
        addCard(QStringLiteral("综合分析"), summary, QStringLiteral("info"), QString());
    }

    if (messages.isEmpty() && summary.isEmpty()) {
        showEmpty();
    }
}

void DiagnosisView::showBusy() {
    showPlaceholder(QStringLiteral("等待分析结果"), QStringLiteral("数据分析中..."), QStringLiteral("#3951e3"));
}

void DiagnosisView::showEmpty() {
    showPlaceholder(QStringLiteral("等待识别结果"), QStringLiteral("数据识别中..."), QStringLiteral("#97aac0"));
}

void DiagnosisView::showError(const QString &msg) {
    clearCards();
    addCard(QStringLiteral("分析失败"), msg, QStringLiteral("error"), QStringLiteral("#cf4b73"));
}

void DiagnosisView::clearCards() {
    auto *layout = m_container->layout();
    while (layout->count() > 1) {
        auto *item = layout->takeAt(0);
        if (auto *widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }
}

void DiagnosisView::addCard(const QString &title, const QString &body, const QString &level, const QString &color) {
    if (title.isEmpty() && body.isEmpty()) return;

    QString accentColor = color;
    QString bgColor;
    QString badgeBg;
    QString badgeTextColor;
    if (level == QStringLiteral("error")) {
        accentColor = accentColor.isEmpty() ? QStringLiteral("#cf4b73") : accentColor;
        bgColor = QStringLiteral("rgba(255,241,243,0.86)");
        badgeBg = QStringLiteral("rgba(207,75,115,0.12)");
        badgeTextColor = kDanger;
    } else if (level == QStringLiteral("warning")) {
        accentColor = accentColor.isEmpty() ? QStringLiteral("#b57714") : accentColor;
        bgColor = QStringLiteral("rgba(255,247,237,0.88)");
        badgeBg = QStringLiteral("rgba(234,179,8,0.14)");
        badgeTextColor = kWarning;
    } else {
        accentColor = accentColor.isEmpty() ? QStringLiteral("#3951e3") : accentColor;
        bgColor = QStringLiteral("rgba(239,246,255,0.88)");
        badgeBg = QStringLiteral("rgba(57,81,227,0.08)");
        badgeTextColor = kAccent;
    }

    auto *card = new QWidget;
    card->setObjectName(QStringLiteral("diagnosisCard"));
    card->setStyleSheet(QStringLiteral(R"(
        QWidget#diagnosisCard {
            background:%1;
            border:1px solid %2;
            border-left:4px solid %3;
            border-radius:10px;
        }
    )").arg(bgColor, kBorderSoft, accentColor));

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(14, 12, 14, 12);
    cardLayout->setSpacing(8);

    if (!title.isEmpty()) {
        auto *header = new QWidget;
        auto *headerLayout = new QHBoxLayout(header);
        headerLayout->setContentsMargins(0, 0, 0, 0);
        headerLayout->setSpacing(8);

        if (level != QStringLiteral("info")) {
            auto *badge = new QLabel(level == QStringLiteral("error")
                    ? QStringLiteral("高风险")
                    : QStringLiteral("警告"));
            badge->setStyleSheet(QStringLiteral(R"(
                background:%1;
                color:%2;
                border-radius:10px;
                padding:3px 8px;
                font-size:11px;
                font-weight:700;
            )").arg(badgeBg, badgeTextColor));
            headerLayout->addWidget(badge);
        }

        auto *titleLabel = new QLabel(title);
        titleLabel->setStyleSheet(QStringLiteral(
            "font-weight:800;font-size:13px;color:%1;").arg(kTextTitle));
        headerLayout->addWidget(titleLabel);
        headerLayout->addStretch();
        cardLayout->addWidget(header);
    }

    if (!body.isEmpty()) {
        auto *bodyLabel = new QLabel(body);
        bodyLabel->setWordWrap(true);
        bodyLabel->setStyleSheet(QStringLiteral(
            "font-size:13px;color:%1;line-height:1.6;").arg(kTextPrimary));
        cardLayout->addWidget(bodyLabel);
    }

    auto *layout = qobject_cast<QVBoxLayout *>(m_container->layout());
    layout->insertWidget(layout->count() - 1, card);
}

void DiagnosisView::showPlaceholder(const QString &title, const QString &body, const QString &accentColor) {
    clearCards();

    auto *panel = new QWidget;
    auto *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 32, 16, 32);
    panelLayout->setSpacing(16);
    panelLayout->addStretch();

    auto *avatarWrap = new QWidget;
    auto *avatarLayout = new QHBoxLayout(avatarWrap);
    avatarLayout->setContentsMargins(0, 0, 0, 0);
    avatarLayout->setSpacing(0);
    avatarLayout->addStretch();

    auto *avatar = new QLabel;
    avatar->setFixedSize(112, 112);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(QStringLiteral(
        "background:rgba(255,255,255,0.18);border-radius:18px;"));
    QPixmap mascot(":/icons/app.png");
    if (!mascot.isNull()) {
        avatar->setPixmap(mascot.scaled(112, 112, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        avatar->setText(QStringLiteral("AI"));
        avatar->setStyleSheet(QStringLiteral(
            "background:rgba(255,255,255,0.18);border-radius:18px;color:%1;font-size:24px;font-weight:700;")
            .arg(kTextTitle));
    }
    avatarLayout->addWidget(avatar);
    avatarLayout->addStretch();
    panelLayout->addWidget(avatarWrap);

    auto *titleLabel = new QLabel(title);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(QStringLiteral(
        "color:%1;font-size:22px;font-weight:800;").arg(kTextTitle));
    panelLayout->addWidget(titleLabel);

    auto *descLabel = new QLabel(body);
    descLabel->setAlignment(Qt::AlignCenter);
    descLabel->setWordWrap(true);
    descLabel->setMaximumWidth(280);
    descLabel->setStyleSheet(QStringLiteral(
        "color:%1;font-size:13px;line-height:170%%;").arg(accentColor));
    panelLayout->addWidget(descLabel, 0, Qt::AlignHCenter);
    panelLayout->addStretch();

    auto *layout = qobject_cast<QVBoxLayout *>(m_container->layout());
    layout->insertWidget(0, panel);
}

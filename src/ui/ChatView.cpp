#include "ChatView.h"
#include "app/Application.h"
#include "core/AiClient.h"
#include "ui/LyStyle.h"
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScrollBar>
#include <QStackedWidget>
#include <QTextCursor>
#include <QVBoxLayout>

using namespace LyStyle;

namespace {

QString bubbleHtml(const QString &role, const QString &content) {
    const bool isUser = (role == "user");
    const QString bubbleStyle = isUser
        ? QStringLiteral(
            "background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #4960f0,stop:1 #3951e3);"
            "color:#ffffff;border:none;")
        : QStringLiteral(
            "background:rgba(255,255,255,0.82);"
            "border:1px solid rgba(176,198,224,0.42);"
            "color:#35506c;");
    const QString align = isUser ? QStringLiteral("right") : QStringLiteral("left");

    return QString(
        "<div style='text-align:%1;margin:6px 8px;'>"
        "<span style='%2border-radius:14px;padding:10px 12px;"
        "display:inline-block;max-width:78%%;font-size:13px;"
        "line-height:1.6;white-space:pre-wrap;word-break:break-word;'>%3</span>"
        "</div>")
        .arg(align, bubbleStyle, content.toHtmlEscaped());
}

} // namespace

ChatView::ChatView(QWidget *parent) : QWidget(parent) {
    buildUi();
    syncViewState();
}

void ChatView::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *toolbar = new QWidget;
    toolbar->setFixedHeight(48);
    auto *toolbarLayout = new QHBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(6, 8, 6, 8);
    toolbarLayout->setSpacing(8);

    auto iconButtonStyle = QStringLiteral(R"(
        QPushButton {
            min-width: 36px;
            max-width: 36px;
            min-height: 36px;
            max-height: 36px;
            border:1px solid %1;
            border-radius:8px;
            background:rgba(255,255,255,0.74);
            color:%2;
            font-size:20px;
            font-weight:500;
        }
        QPushButton:hover {
            background:rgba(248,251,255,0.96);
            border-color:%3;
            color:%3;
        }
    )").arg(kBorderSoft, kTextSecondary, kAccent);

    auto *newChatBtn = new QPushButton(QStringLiteral("+"));
    newChatBtn->setStyleSheet(iconButtonStyle);
    connect(newChatBtn, &QPushButton::clicked, this, &ChatView::clearChat);
    toolbarLayout->addWidget(newChatBtn);

    auto *historyBtn = new QPushButton(QStringLiteral("◷"));
    historyBtn->setStyleSheet(iconButtonStyle);
    historyBtn->setEnabled(false);
    toolbarLayout->addWidget(historyBtn);
    toolbarLayout->addStretch();
    root->addWidget(toolbar);

    m_contentStack = new QStackedWidget;

    m_emptyState = new QWidget;
    auto *emptyLayout = new QVBoxLayout(m_emptyState);
    emptyLayout->setContentsMargins(24, 18, 24, 18);
    emptyLayout->setSpacing(18);
    emptyLayout->addStretch();

    auto *avatarWrap = new QWidget;
    auto *avatarLayout = new QHBoxLayout(avatarWrap);
    avatarLayout->setContentsMargins(0, 0, 0, 0);
    avatarLayout->setSpacing(0);
    avatarLayout->addStretch();

    auto *avatar = new QLabel;
    avatar->setFixedSize(136, 136);
    avatar->setAlignment(Qt::AlignCenter);
    avatar->setStyleSheet(QStringLiteral(
        "background:rgba(255,255,255,0.18);border-radius:68px;"));

    QPixmap mascot(":/icons/ball_icon.png");
    if (!mascot.isNull()) {
        avatar->setPixmap(mascot.scaled(136, 136, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        avatar->setText(QStringLiteral("AI"));
        avatar->setStyleSheet(QStringLiteral(
            "background:rgba(255,255,255,0.18);border-radius:68px;"
            "color:%1;font-size:24px;font-weight:700;").arg(kTextTitle));
    }
    avatarLayout->addWidget(avatar);
    avatarLayout->addStretch();
    emptyLayout->addWidget(avatarWrap);

    auto *title = new QLabel(QStringLiteral("有什么可以帮您"));
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral(
        "color:%1;font-size:23px;font-weight:800;").arg(kTextTitle));
    emptyLayout->addWidget(title);

    auto *desc = new QLabel(QStringLiteral("我是小灵助手，您的智能助手，可以随时向我提问。"));
    desc->setAlignment(Qt::AlignCenter);
    desc->setWordWrap(true);
    desc->setMaximumWidth(320);
    desc->setStyleSheet(QStringLiteral(
        "color:%1;font-size:13px;line-height:170%%;").arg(kTextMuted));
    emptyLayout->addWidget(desc, 0, Qt::AlignHCenter);
    emptyLayout->addStretch();
    m_contentStack->addWidget(m_emptyState);

    m_chatArea = new QTextEdit;
    m_chatArea->setReadOnly(true);
    m_chatArea->setFrameShape(QFrame::NoFrame);
    m_chatArea->viewport()->setAutoFillBackground(false);
    m_chatArea->document()->setDocumentMargin(0);
    m_chatArea->setStyleSheet(QStringLiteral(R"(
        QTextEdit {
            border:none;
            background:transparent;
            padding:4px;
            font-size:13px;
        }
        QScrollBar:vertical { width:4px; background:transparent; margin:4px 0; }
        QScrollBar::handle:vertical {
            background:rgba(176,198,224,0.4); border-radius:2px; min-height:20px;
        }
    )"));
    m_contentStack->addWidget(m_chatArea);
    root->addWidget(m_contentStack, 1);

    auto *disclaimer = new QLabel(QStringLiteral("内容由 AI 生成，仅供参考"));
    disclaimer->setAlignment(Qt::AlignCenter);
    disclaimer->setStyleSheet(QStringLiteral(
        "color:%1;font-size:11px;padding:4px 0 2px 0;").arg(kTextMuted));
    root->addWidget(disclaimer);

    auto *inputRow = new QWidget;
    inputRow->setFixedHeight(62);
    auto *inputLayout = new QHBoxLayout(inputRow);
    inputLayout->setContentsMargins(10, 8, 10, 8);
    inputLayout->setSpacing(10);

    auto *attachBtn = new QPushButton(QStringLiteral("📎"));
    attachBtn->setEnabled(false);
    attachBtn->setFixedSize(40, 40);
    attachBtn->setStyleSheet(QStringLiteral(R"(
        QPushButton {
            border:1px solid %1;
            border-radius:12px;
            background:rgba(255,255,255,0.84);
            color:%2;
            font-size:18px;
        }
    )").arg(kBorderSoft, kTextSecondary));
    inputLayout->addWidget(attachBtn);

    m_input = new QLineEdit;
    m_input->setPlaceholderText(QStringLiteral("请输入您的问题..."));
    m_input->setStyleSheet(QStringLiteral(R"(
        QLineEdit {
            border:1px solid %1;
            border-radius:14px;
            padding:10px 14px;
            background:rgba(255,255,255,0.90);
            color:%2;
            font-size:13px;
        }
        QLineEdit:focus { border-color:%3; }
    )").arg(kBorderSoft, kTextPrimary, kAccent));
    connect(m_input, &QLineEdit::returnPressed, this, &ChatView::onSendClicked);
    inputLayout->addWidget(m_input, 1);

    auto *sendBtn = new QPushButton(QStringLiteral("发送"));
    sendBtn->setMinimumWidth(74);
    sendBtn->setStyleSheet(QStringLiteral(R"(
        QPushButton {
            border:none;
            border-radius:14px;
            padding:10px 18px;
            background:%1;
            color:#ffffff;
            font-size:12px;
            font-weight:700;
        }
        QPushButton:hover {
            background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #5368ee,stop:1 #3248d4);
        }
    )").arg(kAccentGradient));
    connect(sendBtn, &QPushButton::clicked, this, &ChatView::onSendClicked);
    inputLayout->addWidget(sendBtn);

    root->addWidget(inputRow);
}

void ChatView::onSendClicked() {
    const QString text = m_input->text().trimmed();
    if (text.isEmpty()) return;
    m_input->clear();

    appendMessage(QStringLiteral("user"), text);
    emit messageSent(text);
    m_history.append(QJsonObject{{"role", "user"}, {"content", text}});

    m_streamBuf.clear();
    m_streaming = true;
    m_streamingIndex = -1;

    Application::instance()->ai()->streamChat(
        m_history,
        [this](QString delta, bool done, QString err) {
            if (!err.isEmpty()) {
                endStream();
                appendMessage(QStringLiteral("error"), err);
                return;
            }
            if (!delta.isEmpty()) appendStreamDelta(delta);
            if (done) {
                endStream();
                if (!m_streamBuf.isEmpty()) {
                    m_history.append(QJsonObject{{"role", "assistant"}, {"content", m_streamBuf}});
                }
            }
        });
}

void ChatView::appendMessage(const QString &role, const QString &content) {
    m_messages.push_back({role, content});
    renderMessages();
    syncViewState();
}

void ChatView::appendStreamDelta(const QString &delta) {
    m_streamBuf += delta;
    if (m_streamingIndex < 0) {
        m_messages.push_back({QStringLiteral("assistant"), m_streamBuf});
        m_streamingIndex = m_messages.size() - 1;
    } else if (m_streamingIndex < m_messages.size()) {
        m_messages[m_streamingIndex].content = m_streamBuf;
    }
    renderMessages();
    syncViewState();
}

void ChatView::endStream() {
    m_streaming = false;
    m_streamingIndex = -1;
}

void ChatView::clearChat() {
    m_chatArea->clear();
    m_messages.clear();
    m_history = QJsonArray{};
    m_streamBuf.clear();
    m_streaming = false;
    m_streamingIndex = -1;
    syncViewState();
}

void ChatView::renderMessages() {
    QString html;
    html.reserve(m_messages.size() * 160);
    for (const auto &message : m_messages) {
        html += bubbleHtml(message.role, message.content);
    }

    m_chatArea->setHtml(html);
    auto *scrollBar = m_chatArea->verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
}

void ChatView::syncViewState() {
    const bool hasMessages = !m_messages.isEmpty();
    m_contentStack->setCurrentWidget(hasMessages ? static_cast<QWidget *>(m_chatArea) : m_emptyState);
}

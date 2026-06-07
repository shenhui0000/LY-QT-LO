#pragma once
#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QJsonArray>
#include <QVector>

class ChatView : public QWidget {
    Q_OBJECT
public:
    explicit ChatView(QWidget *parent = nullptr);

    void appendMessage(const QString &role, const QString &content);
    void appendStreamDelta(const QString &delta);
    void endStream();
    void clearChat();

signals:
    void messageSent(QString text);

private slots:
    void onSendClicked();

private:
    struct ChatBubble {
        QString role;
        QString content;
    };

    void buildUi();
    void renderMessages();
    void syncViewState();

    class QStackedWidget *m_contentStack = nullptr;
    QWidget    *m_emptyState  = nullptr;
    QTextEdit  *m_chatArea    = nullptr;
    QLineEdit  *m_input       = nullptr;
    QVector<ChatBubble> m_messages;
    QString     m_streamBuf;
    bool        m_streaming   = false;
    int         m_streamingIndex = -1;
    QJsonArray  m_history;
};

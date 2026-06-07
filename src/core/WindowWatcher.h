#pragma once
#include <QObject>
#include <QTimer>
#include <QString>

struct WindowInfo {
    QString processName;
    QString windowTitle;
    QString windowClass;
    quintptr hwnd = 0;
};

class WindowWatcher : public QObject {
    Q_OBJECT
public:
    explicit WindowWatcher(QObject *parent = nullptr);

    void start(int intervalMs = 500);
    void stop();

    static WindowInfo foregroundWindow();

signals:
    void windowChanged(WindowInfo info);

private slots:
    void onTimer();

private:
    QTimer      m_timer;
    QString     m_lastFingerprint;
};

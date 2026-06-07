#pragma once
#include <QObject>
#include <QTimer>
#include <QDateTime>
#include <atomic>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

// 输入空闲检测：键盘/鼠标点击停止 N ms 后发出 idleTriggered 信号
// 鼠标移动不计入活动（与 LY-Tauri 不同，直接在平台层过滤）
class IdleWatcher : public QObject {
    Q_OBJECT
public:
    explicit IdleWatcher(QObject *parent = nullptr);
    ~IdleWatcher();

    void start(int thresholdMs = 2500, int checkIntervalMs = 500);
    void stop();
    void resetActivity();      // 有新输入时调用

signals:
    void idleTriggered();      // 空闲阈值到达，可截屏分析
    void activityDetected();   // 有新输入（识别中时需取消当前请求）

private slots:
    void onTimer();

private:
    void installHooks();
    void removeHooks();

    QTimer      m_timer;
    QDateTime   m_lastActivity;
    int         m_thresholdMs = 2500;
    bool        m_running     = false;

#ifdef Q_OS_WIN
    static LRESULT CALLBACK keyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK mouseProc(int nCode, WPARAM wParam, LPARAM lParam);
    static IdleWatcher *s_instance;
    HHOOK m_kbHook  = nullptr;
    HHOOK m_msHook  = nullptr;
#endif
};

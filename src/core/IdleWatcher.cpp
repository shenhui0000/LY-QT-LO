#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "IdleWatcher.h"
#include <QDateTime>

#ifdef Q_OS_WIN
IdleWatcher *IdleWatcher::s_instance = nullptr;

LRESULT CALLBACK IdleWatcher::keyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && s_instance)
        s_instance->resetActivity();
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

LRESULT CALLBACK IdleWatcher::mouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && s_instance) {
        // 只响应点击，不响应鼠标移动
        if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN)
            s_instance->resetActivity();
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}
#endif

IdleWatcher::IdleWatcher(QObject *parent) : QObject(parent) {
    connect(&m_timer, &QTimer::timeout, this, &IdleWatcher::onTimer);
}

IdleWatcher::~IdleWatcher() {
    stop();
}

void IdleWatcher::start(int thresholdMs, int checkIntervalMs) {
    m_thresholdMs = thresholdMs;
    m_lastActivity = QDateTime::currentDateTime();
    m_running = true;
    installHooks();
    m_timer.start(checkIntervalMs);
}

void IdleWatcher::stop() {
    m_running = false;
    m_timer.stop();
    removeHooks();
}

void IdleWatcher::resetActivity() {
    bool wasIdle = m_running &&
        m_lastActivity.msecsTo(QDateTime::currentDateTime()) >= m_thresholdMs;
    m_lastActivity = QDateTime::currentDateTime();
    if (wasIdle)
        emit activityDetected();
}

void IdleWatcher::onTimer() {
    if (!m_running) return;
    qint64 elapsed = m_lastActivity.msecsTo(QDateTime::currentDateTime());
    if (elapsed >= m_thresholdMs)
        emit idleTriggered();
}

void IdleWatcher::installHooks() {
#ifdef Q_OS_WIN
    s_instance = this;
    m_kbHook = SetWindowsHookEx(WH_KEYBOARD_LL, keyboardProc, nullptr, 0);
    m_msHook = SetWindowsHookEx(WH_MOUSE_LL,    mouseProc,    nullptr, 0);
#endif
}

void IdleWatcher::removeHooks() {
#ifdef Q_OS_WIN
    if (m_kbHook) { UnhookWindowsHookEx(m_kbHook); m_kbHook = nullptr; }
    if (m_msHook) { UnhookWindowsHookEx(m_msHook); m_msHook = nullptr; }
    s_instance = nullptr;
#endif
}

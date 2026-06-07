#include "WindowWatcher.h"
#include <QFileInfo>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif
#ifdef Q_OS_MAC
#include <ApplicationServices/ApplicationServices.h>
#endif

WindowWatcher::WindowWatcher(QObject *parent) : QObject(parent) {
    connect(&m_timer, &QTimer::timeout, this, &WindowWatcher::onTimer);
}

void WindowWatcher::start(int intervalMs) {
    m_lastFingerprint.clear();
    m_timer.start(intervalMs);
}

void WindowWatcher::stop() {
    m_timer.stop();
}

WindowInfo WindowWatcher::foregroundWindow() {
    WindowInfo info;
#ifdef Q_OS_WIN
    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return info;

    wchar_t title[512] = {};
    GetWindowTextW(hwnd, title, 512);
    info.windowTitle = QString::fromWCharArray(title);

    wchar_t cls[256] = {};
    GetClassNameW(hwnd, cls, 256);
    info.windowClass = QString::fromWCharArray(cls);

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (proc) {
        wchar_t exe[MAX_PATH] = {};
        DWORD sz = MAX_PATH;
        QueryFullProcessImageNameW(proc, 0, exe, &sz);
        CloseHandle(proc);
        info.processName = QFileInfo(QString::fromWCharArray(exe)).fileName();
    }
    info.hwnd = reinterpret_cast<quintptr>(hwnd);
#endif
#ifdef Q_OS_MAC
    // macOS: 使用 NSWorkspace (Obj-C bridge 或 CGWindow API)
    // 简化实现：通过 CGWindowListCopyWindowInfo 获取前台窗口
    CFArrayRef list = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly
                                               | kCGWindowListExcludeDesktopElements, kCGNullWindowID);
    if (list) {
        CFIndex count = CFArrayGetCount(list);
        for (CFIndex i = 0; i < count; i++) {
            CFDictionaryRef w = (CFDictionaryRef)CFArrayGetValueAtIndex(list, i);
            CFNumberRef layer;
            int layerVal = 0;
            if ((layer = (CFNumberRef)CFDictionaryGetValue(w, kCGWindowLayer)))
                CFNumberGetValue(layer, kCFNumberIntType, &layerVal);
            if (layerVal != 0) continue;

            CFStringRef name = (CFStringRef)CFDictionaryGetValue(w, kCGWindowOwnerName);
            CFStringRef title = (CFStringRef)CFDictionaryGetValue(w, kCGWindowName);
            if (name) {
                char buf[256] = {};
                CFStringGetCString(name, buf, sizeof(buf), kCFStringEncodingUTF8);
                info.processName = QString::fromUtf8(buf);
            }
            if (title) {
                char buf[512] = {};
                CFStringGetCString(title, buf, sizeof(buf), kCFStringEncodingUTF8);
                info.windowTitle = QString::fromUtf8(buf);
            }
            break;
        }
        CFRelease(list);
    }
#endif
    return info;
}

void WindowWatcher::onTimer() {
    WindowInfo info = foregroundWindow();
    if (info.processName.isEmpty()) return;

    QString fp = info.processName + "|" + info.windowClass + "|" + info.windowTitle;
    if (fp != m_lastFingerprint) {
        m_lastFingerprint = fp;
        emit windowChanged(info);
    }
}

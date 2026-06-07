#include "ScreenCapture.h"
#include <QScreen>
#include <QGuiApplication>
#include <QPixmap>
#include <QBuffer>
#include <QCryptographicHash>

ScreenCapture::ScreenCapture(QObject *parent) : QObject(parent) {}

#ifdef Q_OS_WIN
#include <windows.h>
#endif

CaptureResult ScreenCapture::capture(const QString &mode) {
    CaptureResult result;

    if (mode == "fullscreen") {
        QScreen *screen = QGuiApplication::primaryScreen();
        result.image = screen ? screen->grabWindow(0).toImage() : QImage{};
    } else if (mode.startsWith("region:")) {
        // region:x,y,w,h
        auto parts = mode.mid(7).split(',');
        if (parts.size() == 4) {
            int x = parts[0].toInt(), y = parts[1].toInt();
            int w = parts[2].toInt(), h = parts[3].toInt();
            QScreen *screen = QGuiApplication::primaryScreen();
            result.image = screen ? screen->grabWindow(0, x, y, w, h).toImage() : QImage{};
        }
    } else {
        // active_window（默认）
#ifdef Q_OS_WIN
        HWND hwnd = GetForegroundWindow();
        if (hwnd) {
            RECT r{};
            GetWindowRect(hwnd, &r);
            int x = r.left, y = r.top, w = r.right - r.left, h = r.bottom - r.top;
            if (w > 0 && h > 0) {
                QScreen *screen = QGuiApplication::primaryScreen();
                result.image = screen ? screen->grabWindow(0, x, y, w, h).toImage() : QImage{};
            }
        }
#else
        QScreen *screen = QGuiApplication::primaryScreen();
        result.image = screen ? screen->grabWindow(0).toImage() : QImage{};
#endif
    }

    if (result.image.isNull()) return result;

    result.base64Png = toBase64Png(result.image);
    result.phash     = computePhash(result.image);
    result.ok        = true;
    return result;
}

QString ScreenCapture::toBase64Png(const QImage &img) {
    QByteArray bytes;
    QBuffer buf(&bytes);
    buf.open(QIODevice::WriteOnly);
    img.save(&buf, "PNG");
    return bytes.toBase64();
}

// 简化 pHash：将图像缩小到 8x8 灰度，计算均值，生成 64 位哈希
QString ScreenCapture::computePhash(const QImage &img) {
    QImage small = img.scaled(8, 8, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                      .convertToFormat(QImage::Format_Grayscale8);
    int sum = 0;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            sum += qGray(small.pixel(x, y));
    int avg = sum / 64;

    quint64 hash = 0;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            if (qGray(small.pixel(x, y)) >= avg)
                hash |= (quint64(1) << (y * 8 + x));

    return QString::number(hash, 16).rightJustified(16, '0');
}

bool ScreenCapture::phashChanged(const QString &a, const QString &b, int threshold) {
    if (a.isEmpty() || b.isEmpty()) return true;
    quint64 ha = a.toULongLong(nullptr, 16);
    quint64 hb = b.toULongLong(nullptr, 16);
    quint64 diff = ha ^ hb;
    int bits = 0;
    while (diff) { bits += (diff & 1); diff >>= 1; }
    return bits > threshold;
}

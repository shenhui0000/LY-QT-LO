#pragma once
#include <QObject>
#include <QImage>
#include <QString>

struct CaptureResult {
    QImage  image;
    QString base64Png;   // 已编码，供上传 AI
    QString phash;       // 感知哈希，供防抖比对
    bool    ok = false;
};

class ScreenCapture : public QObject {
    Q_OBJECT
public:
    explicit ScreenCapture(QObject *parent = nullptr);

    // mode: "active_window" | "fullscreen" | "region:x,y,w,h"
    CaptureResult capture(const QString &mode);

    static QString computePhash(const QImage &img);
    static bool    phashChanged(const QString &a, const QString &b, int threshold = 8);
    static QString toBase64Png(const QImage &img);
};

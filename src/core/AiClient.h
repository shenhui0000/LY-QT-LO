#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QJsonArray>
#include <functional>
#include "app/SettingsManager.h"

struct AiResult {
    bool       success = false;
    QJsonObject data;           // 解析后的 JSON（analysis 用）
    QString    rawText;         // 对话流式内容
    QString    errorMessage;
    qint64     durationMs = 0;
};

class AiClient : public QObject {
    Q_OBJECT
public:
    explicit AiClient(const AiServiceConfig &cfg, QObject *parent = nullptr);

    void updateConfig(const AiServiceConfig &cfg);

    // 截屏分析（同 LY-Tauri analyze_data）
    // imageBase64 为空时不走多模态
    void analyzeData(const QJsonObject &extractedData,
                     const QString     &systemPrompt,
                     const QJsonArray  &messageConfigs,
                     const QString     &imageBase64,
                     std::function<void(AiResult)> callback);

    // 流式对话（同 LY-Tauri chat streaming）
    void streamChat(const QJsonArray &messages,
                    std::function<void(QString delta, bool done, QString err)> callback);

signals:
    void configChanged();

private:
    QString chatCompletionsUrl() const;
    QNetworkRequest buildRequest() const;

    AiServiceConfig        m_cfg;
    QNetworkAccessManager *m_nam;
};

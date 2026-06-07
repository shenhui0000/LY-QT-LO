#include "AiClient.h"
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QElapsedTimer>
#include <QStringList>
#include <QUrl>

AiClient::AiClient(const AiServiceConfig &cfg, QObject *parent)
    : QObject(parent), m_cfg(cfg)
{
    m_nam = new QNetworkAccessManager(this);
}

void AiClient::updateConfig(const AiServiceConfig &cfg) {
    m_cfg = cfg;
    emit configChanged();
}

QString AiClient::chatCompletionsUrl() const {
    QString base = m_cfg.apiUrl.trimmed();
    while (base.endsWith('/'))
        base.chop(1);
    if (base.endsWith("/chat/completions") || base.endsWith("/v1/chat/completions"))
        return base;
    if (base.endsWith("/v1"))
        return base + "/chat/completions";
    return base + "/v1/chat/completions";
}

QNetworkRequest AiClient::buildRequest() const {
    QUrl url(chatCompletionsUrl());
    QNetworkRequest req{url};
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    req.setRawHeader("Authorization", ("Bearer " + m_cfg.apiKey).toUtf8());
    return req;
}

void AiClient::analyzeData(const QJsonObject &extractedData,
                            const QString &systemPrompt,
                            const QJsonArray &messageConfigs,
                            const QString &imageBase64,
                            std::function<void(AiResult)> callback)
{
    if (m_cfg.apiUrl.isEmpty() || m_cfg.apiKey.isEmpty()) {
        callback({false, {}, {}, "AI 服务未配置"});
        return;
    }

    // 构建 schema 指令
    QString schema;
    if (!messageConfigs.isEmpty()) {
        QStringList items;
        for (const auto &v : messageConfigs) {
            auto mc = v.toObject();
            if (mc.value("type").toString() == "normal" && mc.value("enabled").toBool(true))
                items << QString("- id:%1 name:%2 desc:%3")
                         .arg(mc.value("id").toString())
                         .arg(mc.value("name").toString())
                         .arg(mc.value("description").toString());
        }
        if (!items.isEmpty())
            schema = "\n\n你需要在 messages 数组中返回以下消息配置的判断结果：\n" + items.join("\n");
    }

    QJsonArray userContent;
    if (m_cfg.multimodal && !imageBase64.isEmpty()) {
        // VL 多模态
        userContent.append(QJsonObject{{"type","text"},{"text","请分析以下屏幕截图中的医疗信息" + schema}});
        userContent.append(QJsonObject{{"type","image_url"},{"image_url",QJsonObject{
            {"url", "data:image/png;base64," + imageBase64}
        }}});
    } else {
        QString userText = "已提取数据：\n" + QJsonDocument(extractedData).toJson(QJsonDocument::Compact);
        userText += schema;
        userContent.append(QJsonObject{{"type","text"},{"text",userText}});
    }

    QJsonArray messages;
    if (!systemPrompt.isEmpty())
        messages.append(QJsonObject{{"role","system"},{"content",systemPrompt}});
    messages.append(QJsonObject{{"role","user"},{"content",userContent}});

    QJsonObject body{
        {"model",       m_cfg.modelName},
        {"messages",    messages},
        {"temperature", m_cfg.temperature},
        {"max_tokens",  m_cfg.maxTokens},
    };

    auto *timer = new QElapsedTimer;
    timer->start();
    auto *reply = m_nam->post(buildRequest(), QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(reply, &QNetworkReply::finished, this, [reply, timer, callback]{
        qint64 ms = timer->elapsed();
        delete timer;
        AiResult res;
        res.durationMs = ms;
        if (reply->error() != QNetworkReply::NoError) {
            res.errorMessage = reply->errorString();
        } else {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            QString content = doc.object()
                .value("choices").toArray().first().toObject()
                .value("message").toObject()
                .value("content").toString();
            auto parsed = QJsonDocument::fromJson(content.toUtf8());
            if (!parsed.isNull()) {
                res.data    = parsed.object();
                res.success = true;
            } else {
                res.rawText  = content;
                res.success  = true;
            }
        }
        reply->deleteLater();
        callback(res);
    });
}

void AiClient::streamChat(const QJsonArray &messages,
                           std::function<void(QString, bool, QString)> callback)
{
    if (m_cfg.apiUrl.isEmpty() || m_cfg.apiKey.isEmpty()) {
        callback({}, true, "AI 服务未配置");
        return;
    }

    QJsonObject body{
        {"model",       m_cfg.modelName},
        {"messages",    messages},
        {"temperature", m_cfg.temperature},
        {"max_tokens",  m_cfg.maxTokens},
        {"stream",      true},
    };

    auto *reply = m_nam->post(buildRequest(), QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(reply, &QNetworkReply::readyRead, this, [reply, callback]{
        while (reply->canReadLine()) {
            QString line = reply->readLine().trimmed();
            if (!line.startsWith("data:")) continue;
            QString data = line.mid(5).trimmed();
            if (data == "[DONE]") { callback({}, true, {}); return; }
            auto doc = QJsonDocument::fromJson(data.toUtf8());
            QString delta = doc.object()
                .value("choices").toArray().first().toObject()
                .value("delta").toObject()
                .value("content").toString();
            if (!delta.isEmpty()) callback(delta, false, {});
        }
    });
    connect(reply, &QNetworkReply::finished, this, [reply, callback]{
        if (reply->error() != QNetworkReply::NoError)
            callback({}, true, reply->errorString());
        reply->deleteLater();
    });
}

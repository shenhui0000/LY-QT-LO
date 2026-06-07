#pragma once
#include <QObject>
#include <QJsonObject>
#include <QString>

struct AnalysisResult {
    bool        success = false;
    QString     templateId;
    QString     templateName;
    QJsonObject extractedData;
    QJsonObject aiResult;
    QString     rawText;
    QString     errorMessage;
    qint64      durationMs = 0;
};

// 串联：空闲触发 → 截屏 → 模板匹配 → AI分析 → 通知 UI
class Pipeline : public QObject {
    Q_OBJECT
public:
    explicit Pipeline(QObject *parent = nullptr);

    void setEnabled(bool enabled);
    bool isEnabled() const { return m_enabled; }

    // 手动触发（快捷键 / 悬浮球点击）
    void triggerManual();

signals:
    void analysisStarted();
    void analysisCompleted(AnalysisResult result);
    void analysisFailed(QString reason);

private slots:
    void onIdle();
    void onWindowChanged();

private:
    void runAnalysis(const QString &captureMode);
    void cancelCurrent();

    bool    m_enabled   = true;
    bool    m_analyzing = false;
    QString m_lastPhash;
    QString m_currentTemplateId;
};

#include "Pipeline.h"
#include "app/Application.h"
#include "app/SettingsManager.h"
#include "core/AiClient.h"
#include "core/IdleWatcher.h"
#include "core/ScreenCapture.h"
#include "core/WindowWatcher.h"
#include "storage/TemplateStore.h"
#include <QElapsedTimer>

Pipeline::Pipeline(QObject *parent) : QObject(parent) {
    auto *app = Application::instance();

    // 空闲触发
    auto *idle = new IdleWatcher(this);
    connect(idle, &IdleWatcher::idleTriggered, this, &Pipeline::onIdle);
    connect(idle, &IdleWatcher::activityDetected, this, [this]{
        if (m_analyzing) cancelCurrent();
    });
    idle->start(app->settings()->idleThresholdMs());

    // 窗口切换（窗口切换后重置 phash，确保新窗口触发分析）
    auto *ww = new WindowWatcher(this);
    connect(ww, &WindowWatcher::windowChanged, this, &Pipeline::onWindowChanged);
    ww->start();
}

void Pipeline::setEnabled(bool enabled) {
    m_enabled = enabled;
}

void Pipeline::triggerManual() {
    if (!m_enabled) return;
    runAnalysis(Application::instance()->settings()->captureMode());
}

void Pipeline::onIdle() {
    if (!m_enabled || m_analyzing) return;
    runAnalysis(Application::instance()->settings()->captureMode());
}

void Pipeline::onWindowChanged() {
    m_lastPhash.clear();        // 新窗口强制下次截屏触发
    m_currentTemplateId.clear();
}

void Pipeline::runAnalysis(const QString &captureMode) {
    auto *app = Application::instance();

    // 截屏
    ScreenCapture sc;
    auto cap = sc.capture(captureMode);
    if (!cap.ok) return;

    // pHash 防抖：与上次相同则跳过
    if (!m_lastPhash.isEmpty() && !ScreenCapture::phashChanged(m_lastPhash, cap.phash))
        return;

    // 模板匹配
    WindowInfo win = WindowWatcher::foregroundWindow();
    const Template *tpl = app->templates()->match(win.processName, win.windowClass, win.windowTitle);
    if (!tpl) return;

    m_lastPhash        = cap.phash;
    m_currentTemplateId = tpl->id;
    m_analyzing        = true;
    emit analysisStarted();

    // 构建 message configs JSON
    QJsonArray msgCfgs;
    for (const auto &mc : tpl->messageConfigs) {
        if (!mc.enabled) continue;
        msgCfgs.append(QJsonObject{
            {"id", mc.id}, {"name", mc.name},
            {"description", mc.description}, {"level", mc.level},
            {"type", mc.type}, {"enabled", true},
        });
    }

    QString imageB64 = (app->settings()->aiConfig().multimodal) ? cap.base64Png : QString{};

    app->ai()->analyzeData(
        QJsonObject{}, tpl->aiContext.systemPrompt, msgCfgs, imageB64,
        [this, tplId = tpl->id, tplName = tpl->name](AiResult res) {
            m_analyzing = false;
            if (tplId != m_currentTemplateId) return; // 已切换窗口，丢弃
            if (res.success) {
                AnalysisResult ar;
                ar.success      = true;
                ar.templateId   = tplId;
                ar.templateName = tplName;
                ar.aiResult     = res.data;
                ar.rawText      = res.rawText;
                ar.durationMs   = res.durationMs;
                emit analysisCompleted(ar);
            } else {
                emit analysisFailed(res.errorMessage);
            }
        });
}

void Pipeline::cancelCurrent() {
    m_analyzing = false;
    // QNetworkReply 取消通过 AiClient 重建或 reply->abort()
    // 此处重置状态即可，正在进行的网络请求会被后续覆盖
}

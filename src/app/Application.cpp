#include "Application.h"
#include "SettingsManager.h"
#include "core/AiClient.h"
#include "core/IdleWatcher.h"
#include "core/Pipeline.h"
#include "core/ScreenCapture.h"
#include "core/WindowWatcher.h"
#include "storage/LocalDb.h"
#include "storage/TemplateStore.h"
#include "ui/BubbleNotify.h"
#include "ui/FloatBall.h"
#include "ui/MainPanel.h"
#include <QDir>
#include <QStandardPaths>

Application::Application(int &argc, char **argv) : QApplication(argc, argv) {
    setApplicationName("LingYiLO");
    setOrganizationName("LingYi");
    init();
}

Application::~Application() = default;

Application *Application::instance() {
    return static_cast<Application *>(QApplication::instance());
}

void Application::init() {
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);

    m_settings = std::make_unique<SettingsManager>();
    m_db = std::make_unique<LocalDb>(dataDir + "/lingyi.db");
    m_templates = std::make_unique<TemplateStore>(dataDir + "/templates");
    m_templates->reload();

    rebuildAiClient();

    m_pipeline = std::make_unique<Pipeline>();
    m_floatBall = std::make_unique<FloatBall>();
    m_mainPanel = std::make_unique<MainPanel>();
    m_bubble = std::make_unique<BubbleNotify>();

    m_floatBall->move(m_settings->floatBallPos());
    m_floatBall->show();

    connect(m_floatBall.get(), &FloatBall::clicked, m_mainPanel.get(), &MainPanel::toggleVisible);
    connect(m_floatBall.get(), &FloatBall::moved, this, [this](QPoint point) {
        m_settings->setFloatBallPos(point);
    });

    connect(m_pipeline.get(), &Pipeline::analysisStarted, this, [this] {
        m_floatBall->setBusy(true);
        m_mainPanel->showBusy(true);
    });

    connect(m_pipeline.get(), &Pipeline::analysisCompleted, this, [this](AnalysisResult result) {
        m_floatBall->setBusy(false);
        m_floatBall->setAlert(true);
        m_mainPanel->showDiagnosis(result.aiResult, result.extractedData);

        // Determine bubble level from AI result messages
        QString level = QStringLiteral("success");
        QString title = result.templateName.isEmpty()
            ? QStringLiteral("识别完成") : result.templateName;
        QString body;

        const auto messages = result.aiResult.value(QStringLiteral("messages")).toArray();
        for (const auto &mv : messages) {
            const auto m = mv.toObject();
            const QString lv = m.value(QStringLiteral("level")).toString();
            if (lv == QStringLiteral("error"))   { level = "error";   break; }
            if (lv == QStringLiteral("warning"))   level = "warning";
        }
        body = result.aiResult.value(QStringLiteral("raw_text")).toString();
        if (body.isEmpty() && !messages.isEmpty()) {
            body = messages.first().toObject()
                .value(QStringLiteral("message")).toString();
            if (body.isEmpty())
                body = messages.first().toObject()
                    .value(QStringLiteral("content")).toString();
        }
        if (body.isEmpty()) body = QStringLiteral("分析完成，点击查看详情");

        // Show inline mini-bubble on FloatBall
        m_floatBall->showBubble(title, body.left(60), level);
        // Also show corner toast
        m_bubble->show(title, body.left(80), level);
    });

    connect(m_pipeline.get(), &Pipeline::analysisFailed, this, [this](QString reason) {
        m_floatBall->setBusy(false);
        m_floatBall->showBubble(QStringLiteral("分析失败"), reason.left(60), QStringLiteral("error"));
        m_mainPanel->showBusy(false);
        m_bubble->show(QStringLiteral("分析失败"), reason, QStringLiteral("error"));
    });

    connect(m_mainPanel.get(), &MainPanel::settingsRequested, this, [this] {
        rebuildAiClient();
    });
}

void Application::rebuildAiClient() {
    const auto cfg = m_settings->aiConfig();
    m_ai = std::make_unique<AiClient>(cfg);
}

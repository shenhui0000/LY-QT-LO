#pragma once
#include <QApplication>
#include <memory>

class SettingsManager;
class LocalDb;
class TemplateStore;
class AiClient;
class Pipeline;
class FloatBall;
class MainPanel;
class BubbleNotify;

class Application : public QApplication {
    Q_OBJECT
public:
    Application(int &argc, char **argv);
    ~Application();

    static Application *instance();

    SettingsManager *settings() const { return m_settings.get(); }
    LocalDb        *db()       const { return m_db.get(); }
    TemplateStore  *templates()const { return m_templates.get(); }
    AiClient       *ai()       const { return m_ai.get(); }
    Pipeline       *pipeline() const { return m_pipeline.get(); }

private:
    void init();
    void rebuildAiClient();

    std::unique_ptr<SettingsManager> m_settings;
    std::unique_ptr<LocalDb>         m_db;
    std::unique_ptr<TemplateStore>   m_templates;
    std::unique_ptr<AiClient>        m_ai;
    std::unique_ptr<Pipeline>        m_pipeline;
    std::unique_ptr<FloatBall>       m_floatBall;
    std::unique_ptr<MainPanel>       m_mainPanel;
    std::unique_ptr<BubbleNotify>    m_bubble;
};

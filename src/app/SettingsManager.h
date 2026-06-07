#pragma once
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QJsonArray>
#include <QJsonObject>
#include <QPoint>

// ── AI 配置 ────────────────────────────────────────────────────
struct AiServiceConfig {
    QString apiUrl;
    QString apiKey;
    QString modelName;
    float   temperature        = 0.3f;
    int     maxTokens          = 2048;
    int     vlMaxTokens        = 4096;
    bool    vlImageCompression = true;
    int     timeoutSecs        = 30;
    bool    multimodal         = false;
};

// ── 助手配置（对应 LY-Tauri AssistantConfig）─────────────────
struct AssistantConfig {
    QString     id;
    QString     name;
    QString     description;
    bool        enabled                = true;
    QStringList skillIds;
    QString     systemPrompt;
    bool        systemPromptVisible    = true;
    QString     rolePrompt;
    bool        rolePromptVisible      = true;
    QString     constraintPrompt;
    bool        constraintPromptVisible= true;
};

// ── 功能模块（对应 LY-Tauri FeatureModuleSetting）─────────────
struct FeatureModule {
    QString key;          // "ai" | "diagnosis" | "lab" | "medication" | "history"
    QString label;
    QString description;
    bool    enabled = true;
};

// ── 识别设置 ──────────────────────────────────────────────────
struct RecognitionSettings {
    int         delayMs              = 2500;
    bool        showUnrecognized     = true;
    int         historyRetentionDays = 30;
    QStringList excludedProcesses;
};

class SettingsManager {
public:
    SettingsManager();

    // AI
    AiServiceConfig aiConfig();
    void setAiConfig(const AiServiceConfig &cfg);

    // AI 模式: "generic" | "wuai"
    QString aiMode() const;
    void    setAiMode(const QString &mode);

    // 悬浮球位置
    QPoint floatBallPos();
    void   setFloatBallPos(const QPoint &pos);

    // 截屏模式
    QString captureMode() const;
    void    setCaptureMode(const QString &mode);

    // 空闲触发阈值（ms）
    int  idleThresholdMs() const;
    void setIdleThresholdMs(int ms);

    // mini 气泡模式: "simple" | "detailed"
    QString miniBubbleMode() const;
    void    setMiniBubbleMode(const QString &mode);

    // 识别设置
    RecognitionSettings recognitionSettings();
    void setRecognitionSettings(const RecognitionSettings &s);

    // 识别热键
    QString recognitionHotkey() const;
    void    setRecognitionHotkey(const QString &hotkey);

    // 功能模块列表
    QList<FeatureModule> featureModules();
    void setFeatureModules(const QList<FeatureModule> &modules);

    // 助手列表
    QList<AssistantConfig> assistants();
    void setAssistants(const QList<AssistantConfig> &list);
    QString addAssistant();           // returns new id
    void updateAssistant(const AssistantConfig &cfg);
    void removeAssistant(const QString &id);

    // 开发者模式验证
    bool verifyDevPassword(const QString &password) const;

    // 是否开机自启
    bool showOnStart() const;
    void setShowOnStart(bool v);

    // 静默模式
    bool silentMode() const;
    void setSilentMode(bool v);

private:
    static QList<FeatureModule>  defaultModules();
    static AssistantConfig       defaultAssistant();

    QSettings m_s;
};

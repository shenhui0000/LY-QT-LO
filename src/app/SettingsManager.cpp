#include "SettingsManager.h"
#include <QUuid>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>

SettingsManager::SettingsManager()
    : m_s(QSettings::IniFormat, QSettings::UserScope, "LingYi", "LingYiLO") {}

// ── AI ───────────────────────────────────────────────────────────

AiServiceConfig SettingsManager::aiConfig() {
    AiServiceConfig cfg;
    m_s.beginGroup("AI");
    cfg.apiUrl              = m_s.value("api_url").toString();
    cfg.apiKey              = m_s.value("api_key").toString();
    cfg.modelName           = m_s.value("model_name").toString();
    cfg.temperature         = m_s.value("temperature", 0.3).toFloat();
    cfg.maxTokens           = m_s.value("max_tokens", 2048).toInt();
    cfg.vlMaxTokens         = m_s.value("vl_max_tokens", 4096).toInt();
    cfg.vlImageCompression  = m_s.value("vl_image_compression", true).toBool();
    cfg.timeoutSecs         = m_s.value("timeout_secs", 30).toInt();
    cfg.multimodal          = m_s.value("multimodal", false).toBool();
    m_s.endGroup();
    return cfg;
}

void SettingsManager::setAiConfig(const AiServiceConfig &cfg) {
    m_s.beginGroup("AI");
    m_s.setValue("api_url",               cfg.apiUrl);
    m_s.setValue("api_key",               cfg.apiKey);
    m_s.setValue("model_name",            cfg.modelName);
    m_s.setValue("temperature",           cfg.temperature);
    m_s.setValue("max_tokens",            cfg.maxTokens);
    m_s.setValue("vl_max_tokens",         cfg.vlMaxTokens);
    m_s.setValue("vl_image_compression",  cfg.vlImageCompression);
    m_s.setValue("timeout_secs",          cfg.timeoutSecs);
    m_s.setValue("multimodal",            cfg.multimodal);
    m_s.endGroup();
}

QString SettingsManager::aiMode() const {
    return m_s.value("AI/mode", "generic").toString();
}
void SettingsManager::setAiMode(const QString &mode) {
    m_s.setValue("AI/mode", mode);
}

// ── UI 位置 ──────────────────────────────────────────────────────

QPoint SettingsManager::floatBallPos() {
    return { m_s.value("UI/float_ball_x", 100).toInt(),
             m_s.value("UI/float_ball_y", 200).toInt() };
}
void SettingsManager::setFloatBallPos(const QPoint &pos) {
    m_s.setValue("UI/float_ball_x", pos.x());
    m_s.setValue("UI/float_ball_y", pos.y());
}

QString SettingsManager::miniBubbleMode() const {
    return m_s.value("UI/mini_bubble_mode", "simple").toString();
}
void SettingsManager::setMiniBubbleMode(const QString &mode) {
    m_s.setValue("UI/mini_bubble_mode", mode);
}

// ── 截屏 / 空闲 ──────────────────────────────────────────────────

QString SettingsManager::captureMode() const {
    return m_s.value("Capture/mode", "active_window").toString();
}
void SettingsManager::setCaptureMode(const QString &mode) {
    m_s.setValue("Capture/mode", mode);
}
int SettingsManager::idleThresholdMs() const {
    return m_s.value("Capture/idle_threshold_ms", 2500).toInt();
}
void SettingsManager::setIdleThresholdMs(int ms) {
    m_s.setValue("Capture/idle_threshold_ms", ms);
}

// ── 识别设置 ─────────────────────────────────────────────────────

RecognitionSettings SettingsManager::recognitionSettings() {
    RecognitionSettings s;
    m_s.beginGroup("Recognition");
    s.delayMs              = m_s.value("delay_ms", 2500).toInt();
    s.showUnrecognized     = m_s.value("show_unrecognized", true).toBool();
    s.historyRetentionDays = m_s.value("history_retention_days", 30).toInt();
    const QString raw      = m_s.value("excluded_processes").toString();
    if (!raw.isEmpty()) s.excludedProcesses = raw.split(',', Qt::SkipEmptyParts);
    m_s.endGroup();
    return s;
}
void SettingsManager::setRecognitionSettings(const RecognitionSettings &s) {
    m_s.beginGroup("Recognition");
    m_s.setValue("delay_ms",               s.delayMs);
    m_s.setValue("show_unrecognized",      s.showUnrecognized);
    m_s.setValue("history_retention_days", s.historyRetentionDays);
    m_s.setValue("excluded_processes",     s.excludedProcesses.join(','));
    m_s.endGroup();
}

QString SettingsManager::recognitionHotkey() const {
    return m_s.value("Recognition/hotkey", "Alt+Shift+A").toString();
}
void SettingsManager::setRecognitionHotkey(const QString &h) {
    m_s.setValue("Recognition/hotkey", h);
}

// ── 功能模块 ─────────────────────────────────────────────────────

QList<FeatureModule> SettingsManager::defaultModules() {
    return {
        {"ai",        "小灵助手",  "智能问答助手，支持医生自由提问与 AI 对话咨询。",        true},
        {"diagnosis", "智能分析",  "基于模板匹配的智能分析，展示提示、预警与结构化结果。",   true},
    };
}

QList<FeatureModule> SettingsManager::featureModules() {
    const QString raw = m_s.value("Modules/list").toString();
    if (raw.isEmpty()) return defaultModules();
    QJsonArray arr = QJsonDocument::fromJson(raw.toUtf8()).array();
    if (arr.isEmpty()) return defaultModules();
    QList<FeatureModule> list;
    for (const QJsonValue &v : arr) {
        QJsonObject o = v.toObject();
        list.append({o["key"].toString(), o["label"].toString(),
                     o["description"].toString(), o["enabled"].toBool(true)});
    }
    return list;
}
void SettingsManager::setFeatureModules(const QList<FeatureModule> &modules) {
    QJsonArray arr;
    for (const FeatureModule &m : modules)
        arr.append(QJsonObject{{"key", m.key}, {"label", m.label},
                               {"description", m.description}, {"enabled", m.enabled}});
    m_s.setValue("Modules/list",
                 QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}

// ── 助手 ─────────────────────────────────────────────────────────

AssistantConfig SettingsManager::defaultAssistant() {
    return {"default", "小灵助手",
            "智能问答助手，支持医生自由提问与 AI 对话咨询。",
            true, {},
            "你是一个专业的医疗助手，专注于为医生提供临床决策支持。", true,
            "作为医生的智能助手，你需要准确、专业地回答医疗相关问题，提供循证医学依据。", true,
            "请注意：1. 不要提供明确的诊断结论，仅提供参考建议；2. 用药建议需提示医生核对。", true};
}

static AssistantConfig assistantFromJson(const QJsonObject &o) {
    AssistantConfig a;
    a.id                      = o["id"].toString();
    a.name                    = o["name"].toString();
    a.description             = o["description"].toString();
    a.enabled                 = o["enabled"].toBool(true);
    const QJsonArray ids      = o["skill_ids"].toArray();
    for (const QJsonValue &v : ids) a.skillIds << v.toString();
    a.systemPrompt            = o["system_prompt"].toString();
    a.systemPromptVisible     = o["system_prompt_visible"].toBool(true);
    a.rolePrompt              = o["role_prompt"].toString();
    a.rolePromptVisible       = o["role_prompt_visible"].toBool(true);
    a.constraintPrompt        = o["constraint_prompt"].toString();
    a.constraintPromptVisible = o["constraint_prompt_visible"].toBool(true);
    return a;
}

static QJsonObject assistantToJson(const AssistantConfig &a) {
    QJsonArray ids;
    for (const QString &s : a.skillIds) ids.append(s);
    return {{"id", a.id}, {"name", a.name}, {"description", a.description},
            {"enabled", a.enabled}, {"skill_ids", ids},
            {"system_prompt", a.systemPrompt}, {"system_prompt_visible", a.systemPromptVisible},
            {"role_prompt", a.rolePrompt}, {"role_prompt_visible", a.rolePromptVisible},
            {"constraint_prompt", a.constraintPrompt},
            {"constraint_prompt_visible", a.constraintPromptVisible}};
}

QList<AssistantConfig> SettingsManager::assistants() {
    const QString raw = m_s.value("Assistants/list").toString();
    if (raw.isEmpty()) return {defaultAssistant()};
    QJsonArray arr = QJsonDocument::fromJson(raw.toUtf8()).array();
    if (arr.isEmpty()) return {defaultAssistant()};
    QList<AssistantConfig> list;
    for (const QJsonValue &v : arr) list.append(assistantFromJson(v.toObject()));
    return list;
}
void SettingsManager::setAssistants(const QList<AssistantConfig> &list) {
    QJsonArray arr;
    for (const AssistantConfig &a : list) arr.append(assistantToJson(a));
    m_s.setValue("Assistants/list",
                 QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
}
QString SettingsManager::addAssistant() {
    auto list = assistants();
    AssistantConfig a;
    a.id      = QUuid::createUuid().toString(QUuid::WithoutBraces);
    a.name    = "新建助手";
    a.enabled = false;
    list.append(a);
    setAssistants(list);
    return a.id;
}
void SettingsManager::updateAssistant(const AssistantConfig &cfg) {
    auto list = assistants();
    for (auto &a : list) { if (a.id == cfg.id) { a = cfg; break; } }
    setAssistants(list);
}
void SettingsManager::removeAssistant(const QString &id) {
    auto list = assistants();
    for (int i = list.size() - 1; i >= 0; --i)
        if (list[i].id == id) list.removeAt(i);
    setAssistants(list);
}

// ── 杂项 ─────────────────────────────────────────────────────────

bool SettingsManager::verifyDevPassword(const QString &password) const {
    return password == QStringLiteral("ly2024");
}
bool SettingsManager::showOnStart() const {
    return m_s.value("App/show_on_start", true).toBool();
}
void SettingsManager::setShowOnStart(bool v) {
    m_s.setValue("App/show_on_start", v);
}
bool SettingsManager::silentMode() const {
    return m_s.value("App/silent_mode", false).toBool();
}
void SettingsManager::setSilentMode(bool v) {
    m_s.setValue("App/silent_mode", v);
}

#pragma once
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QList>
#include <memory>

// 模板数据结构（与 LY-Tauri models/template.rs 对应）
struct TemplateField {
    QString id;
    QString label;
    QString locateMethod;   // "uia" | "ocr" | "coordinate"
    QJsonObject locateParams;
    QString dataType;
    bool    required = true;
    QString aiHint;
};

struct MessageConfig {
    QString id;
    QString name;
    QString description;
    QString level;          // "info" | "warning" | "error"
    QString color;
    bool    enabled = true;
    QString type;           // "normal" | "header_display" | "default_message"
    QStringList selectedFields;
};

struct AiContext {
    QString     scene;
    QString     systemPrompt;
    QJsonObject outputSchema;
};

struct Template {
    QString  id;
    QString  name;
    QString  systemType;
    QString  processName;
    QString  windowClass;
    QString  titlePattern;
    QList<TemplateField>  fields;
    QList<MessageConfig>  messageConfigs;
    AiContext             aiContext;
    bool     enabled = true;
};

// 本地模板仓库：从 <appDir>/templates/*.json 加载
class TemplateStore {
public:
    explicit TemplateStore(const QString &templateDir);

    void reload();

    // 根据窗口信息匹配模板（返回空指针表示无匹配）
    const Template *match(const QString &processName,
                          const QString &windowClass,
                          const QString &windowTitle) const;

    QList<Template> all() const { return m_templates; }

private:
    Template parseJson(const QJsonObject &obj) const;
    bool     titleMatches(const QString &pattern, const QString &title) const;

    QString         m_dir;
    QList<Template> m_templates;
};

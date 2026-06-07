#include "TemplateStore.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QRegularExpression>

TemplateStore::TemplateStore(const QString &templateDir) : m_dir(templateDir) {
    QDir().mkpath(templateDir);
}

void TemplateStore::reload() {
    m_templates.clear();
    QDir dir(m_dir);
    for (const QString &f : dir.entryList({"*.json"}, QDir::Files)) {
        QFile file(dir.filePath(f));
        if (!file.open(QIODevice::ReadOnly)) continue;
        auto doc = QJsonDocument::fromJson(file.readAll());
        if (doc.isObject())
            m_templates.append(parseJson(doc.object()));
        else if (doc.isArray())
            for (const auto &v : doc.array())
                if (v.isObject()) m_templates.append(parseJson(v.toObject()));
    }
}

const Template *TemplateStore::match(const QString &processName,
                                     const QString &windowClass,
                                     const QString &windowTitle) const
{
    for (const auto &tpl : m_templates) {
        if (!tpl.enabled) continue;
        bool procOk  = tpl.processName.isEmpty() ||
                       processName.toLower().contains(tpl.processName.toLower());
        bool classOk = tpl.windowClass.isEmpty() ||
                       windowClass.toLower().contains(tpl.windowClass.toLower());
        bool titleOk = titleMatches(tpl.titlePattern, windowTitle);
        if (procOk && classOk && titleOk) return &tpl;
    }
    return nullptr;
}

bool TemplateStore::titleMatches(const QString &pattern, const QString &title) const {
    if (pattern.isEmpty()) return true;
    QRegularExpression re(pattern, QRegularExpression::CaseInsensitiveOption);
    return re.isValid() ? re.match(title).hasMatch()
                        : title.contains(pattern, Qt::CaseInsensitive);
}

Template TemplateStore::parseJson(const QJsonObject &o) const {
    Template t;
    t.id          = o.value("id").toString();
    t.name        = o.value("name").toString();
    t.systemType  = o.value("system_type").toString();
    t.processName = o.value("process_name").toString();
    t.windowClass = o.value("window_class").toString();
    t.titlePattern= o.value("title_pattern").toString();
    t.enabled     = o.value("is_enabled").toBool(true);

    auto ctx = o.value("ai_context").toObject();
    t.aiContext.scene        = ctx.value("scene").toString();
    t.aiContext.systemPrompt = ctx.value("system_prompt").toString();
    t.aiContext.outputSchema = ctx.value("output_schema").toObject();

    for (const auto &fv : o.value("fields").toArray()) {
        auto fobj = fv.toObject();
        TemplateField f;
        f.id      = fobj.value("id").toString();
        f.label   = fobj.value("label").toString();
        f.aiHint  = fobj.value("ai_hint").toString();
        f.required= fobj.value("required").toBool(true);
        auto loc  = fobj.value("locate").toObject();
        f.locateMethod = loc.value("method").toString();
        f.locateParams = loc.value("params").toObject();
        t.fields.append(f);
    }

    for (const auto &mv : o.value("message_configs").toArray()) {
        auto mc = mv.toObject();
        MessageConfig m;
        m.id          = mc.value("id").toString();
        m.name        = mc.value("name").toString();
        m.description = mc.value("description").toString();
        m.level       = mc.value("level").toString("info");
        m.color       = mc.value("color").toString();
        m.enabled     = mc.value("enabled").toBool(true);
        m.type        = mc.value("type").toString("normal");
        for (const auto &sv : mc.value("selected_fields").toArray())
            m.selectedFields.append(sv.toString());
        t.messageConfigs.append(m);
    }
    return t;
}

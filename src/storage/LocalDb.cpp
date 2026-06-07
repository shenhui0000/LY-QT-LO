#include "LocalDb.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDateTime>
#include <QUuid>
#include <QDebug>

static QString newId() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }
static QString toJson(const QJsonObject &o) {
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}
static QString toJson(const QJsonArray &a) {
    return QString::fromUtf8(QJsonDocument(a).toJson(QJsonDocument::Compact));
}

LocalDb::LocalDb(const QString &path) {
    m_db = QSqlDatabase::addDatabase("QSQLITE", "lingyi_main");
    m_db.setDatabaseName(path);
    if (!m_db.open())
        qWarning() << "LocalDb open failed:" << m_db.lastError().text();
    else
        migrate();
}

LocalDb::~LocalDb() { m_db.close(); }

bool LocalDb::isOpen() const { return m_db.isOpen(); }

void LocalDb::migrate() {
    QSqlQuery q(m_db);
    q.exec(R"(CREATE TABLE IF NOT EXISTS recognition_history (
        id              TEXT PRIMARY KEY,
        template_id     TEXT,
        template_name   TEXT,
        extracted_json  TEXT,
        ai_result_json  TEXT,
        rule_results_json TEXT,
        status          TEXT,
        duration_ms     INTEGER,
        created_at      TEXT
    ))");
    // 兼容旧表（无 rule_results_json 列）
    q.exec("ALTER TABLE recognition_history ADD COLUMN rule_results_json TEXT");

    q.exec(R"(CREATE TABLE IF NOT EXISTS templates (
        id           TEXT PRIMARY KEY,
        name         TEXT,
        system_type  TEXT,
        vendor       TEXT,
        version      TEXT,
        is_enabled   INTEGER DEFAULT 1,
        data_json    TEXT,
        created_at   TEXT,
        updated_at   TEXT
    ))");

    q.exec(R"(CREATE TABLE IF NOT EXISTS assistant_sessions (
        id           TEXT PRIMARY KEY,
        assistant_id TEXT,
        created_at   TEXT
    ))");

    q.exec(R"(CREATE TABLE IF NOT EXISTS session_messages (
        id           TEXT PRIMARY KEY,
        session_id   TEXT,
        role         TEXT,
        content      TEXT,
        created_at   TEXT
    ))");
}

// ── 识别历史 ─────────────────────────────────────────────────────

bool LocalDb::saveHistory(const QString &templateId, const QString &templateName,
                           const QJsonObject &extracted, const QJsonObject &aiResult,
                           const QJsonArray &ruleResults,
                           const QString &status, qint64 durationMs)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO recognition_history VALUES (?,?,?,?,?,?,?,?,?)");
    q.addBindValue(newId());
    q.addBindValue(templateId);
    q.addBindValue(templateName);
    q.addBindValue(toJson(extracted));
    q.addBindValue(toJson(aiResult));
    q.addBindValue(toJson(ruleResults));
    q.addBindValue(status);
    q.addBindValue(durationMs);
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    return q.exec();
}

QJsonArray LocalDb::queryHistory(int limit, int offset) {
    QSqlQuery q(m_db);
    q.prepare("SELECT id,template_name,status,duration_ms,created_at "
              "FROM recognition_history ORDER BY created_at DESC LIMIT ? OFFSET ?");
    q.addBindValue(limit);
    q.addBindValue(offset);
    q.exec();
    QJsonArray arr;
    while (q.next()) {
        arr.append(QJsonObject{
            {"id",            q.value(0).toString()},
            {"template_name", q.value(1).toString()},
            {"status",        q.value(2).toString()},
            {"duration_ms",   q.value(3).toInt()},
            {"created_at",    q.value(4).toString()},
        });
    }
    return arr;
}

QJsonObject LocalDb::queryHistoryDetail(const QString &id) {
    QSqlQuery q(m_db);
    q.prepare("SELECT * FROM recognition_history WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    return {
        {"id",              q.value(0).toString()},
        {"template_id",     q.value(1).toString()},
        {"template_name",   q.value(2).toString()},
        {"extracted_data",  q.value(3).toString()},
        {"ai_result",       q.value(4).toString()},
        {"message_results", q.value(5).toString()},
        {"status",          q.value(6).toString()},
        {"duration_ms",     q.value(7).toInt()},
        {"created_at",      q.value(8).toString()},
        {"error_message",   QString()},
    };
}

bool LocalDb::clearHistory() {
    return QSqlQuery(m_db).exec("DELETE FROM recognition_history");
}

// ── 模板 CRUD ─────────────────────────────────────────────────────

QJsonArray LocalDb::queryTemplates(const QString &keyword, const QString &systemType) {
    QString sql = "SELECT id,name,system_type,vendor,version,is_enabled,data_json "
                  "FROM templates WHERE 1=1";
    if (!keyword.isEmpty())    sql += " AND name LIKE :kw";
    if (!systemType.isEmpty()) sql += " AND system_type=:st";
    sql += " ORDER BY updated_at DESC";

    QSqlQuery q(m_db);
    q.prepare(sql);
    if (!keyword.isEmpty())    q.bindValue(":kw", "%" + keyword + "%");
    if (!systemType.isEmpty()) q.bindValue(":st", systemType);
    q.exec();

    QJsonArray arr;
    while (q.next()) {
        // Merge top-level fields from data_json with summary columns
        QJsonObject obj = QJsonDocument::fromJson(
            q.value(6).toByteArray()).object();
        obj["id"]         = q.value(0).toString();
        obj["name"]       = q.value(1).toString();
        obj["system_type"]= q.value(2).toString();
        obj["vendor"]     = q.value(3).toString();
        obj["version"]    = q.value(4).toString();
        obj["is_enabled"] = q.value(5).toBool();
        arr.append(obj);
    }
    return arr;
}

QJsonObject LocalDb::queryTemplate(const QString &id) {
    QSqlQuery q(m_db);
    q.prepare("SELECT data_json FROM templates WHERE id=?");
    q.addBindValue(id);
    if (!q.exec() || !q.next()) return {};
    return QJsonDocument::fromJson(q.value(0).toByteArray()).object();
}

bool LocalDb::saveTemplate(const QJsonObject &tmpl) {
    const QString id   = tmpl["id"].toString();
    const QString now  = QDateTime::currentDateTime().toString(Qt::ISODate);
    const QString data = QString::fromUtf8(QJsonDocument(tmpl).toJson(QJsonDocument::Compact));

    QSqlQuery q(m_db);
    q.prepare("INSERT OR REPLACE INTO templates "
              "(id,name,system_type,vendor,version,is_enabled,data_json,created_at,updated_at) "
              "VALUES (?,?,?,?,?,?,?,"
              "COALESCE((SELECT created_at FROM templates WHERE id=?),?),?)");
    q.addBindValue(id);
    q.addBindValue(tmpl["name"].toString());
    q.addBindValue(tmpl["system_type"].toString());
    q.addBindValue(tmpl["vendor"].toString());
    q.addBindValue(tmpl["version"].toString());
    q.addBindValue(tmpl["is_enabled"].toBool(true) ? 1 : 0);
    q.addBindValue(data);
    q.addBindValue(id);   // for COALESCE
    q.addBindValue(now);  // created_at fallback
    q.addBindValue(now);  // updated_at
    return q.exec();
}

bool LocalDb::deleteTemplate(const QString &id) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM templates WHERE id=?");
    q.addBindValue(id);
    return q.exec();
}

bool LocalDb::duplicateTemplate(const QString &id) {
    QJsonObject tmpl = queryTemplate(id);
    if (tmpl.isEmpty()) return false;
    const QString newName = tmpl["name"].toString() + " (副本)";
    tmpl["id"]         = newId();
    tmpl["name"]       = newName;
    tmpl["created_at"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    tmpl["updated_at"] = tmpl["created_at"];
    return saveTemplate(tmpl);
}

QString LocalDb::exportTemplates(const QStringList &ids) {
    QJsonArray arr;
    for (const QString &id : ids) {
        QJsonObject t = queryTemplate(id);
        if (!t.isEmpty()) arr.append(t);
    }
    return QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Indented));
}

int LocalDb::importTemplates(const QString &jsonStr,
                              int &skipped, int &failed, QStringList &errors)
{
    skipped = failed = 0;
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        errors << QStringLiteral("JSON解析失败: ") + err.errorString();
        failed = 1;
        return 0;
    }
    QJsonArray arr = doc.isArray() ? doc.array() : QJsonArray{doc.object()};
    int imported = 0;
    for (const QJsonValue &v : arr) {
        QJsonObject t = v.toObject();
        if (t["id"].toString().isEmpty()) {
            t["id"] = newId();
        }
        // Skip if already exists (same id)
        QJsonObject existing = queryTemplate(t["id"].toString());
        if (!existing.isEmpty()) { ++skipped; continue; }
        if (saveTemplate(t)) ++imported;
        else { ++failed; errors << QStringLiteral("保存失败: ") + t["name"].toString(); }
    }
    return imported;
}

// ── 助手会话 ──────────────────────────────────────────────────────

QString LocalDb::createSession(const QString &assistantId) {
    const QString id  = newId();
    const QString now = QDateTime::currentDateTime().toString(Qt::ISODate);
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO assistant_sessions VALUES (?,?,?)");
    q.addBindValue(id);
    q.addBindValue(assistantId);
    q.addBindValue(now);
    return q.exec() ? id : QString();
}

bool LocalDb::appendMessage(const QString &sessionId, const QString &role, const QString &content) {
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO session_messages VALUES (?,?,?,?,?)");
    q.addBindValue(newId());
    q.addBindValue(sessionId);
    q.addBindValue(role);
    q.addBindValue(content);
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    return q.exec();
}

QJsonArray LocalDb::querySessionMessages(const QString &sessionId) {
    QSqlQuery q(m_db);
    q.prepare("SELECT role,content FROM session_messages WHERE session_id=? ORDER BY created_at");
    q.addBindValue(sessionId);
    q.exec();
    QJsonArray arr;
    while (q.next())
        arr.append(QJsonObject{{"role", q.value(0).toString()}, {"content", q.value(1).toString()}});
    return arr;
}

QJsonArray LocalDb::querySessions(const QString &assistantId, int limit) {
    QSqlQuery q(m_db);
    q.prepare("SELECT id,created_at FROM assistant_sessions "
              "WHERE assistant_id=? ORDER BY created_at DESC LIMIT ?");
    q.addBindValue(assistantId);
    q.addBindValue(limit);
    q.exec();
    QJsonArray arr;
    while (q.next())
        arr.append(QJsonObject{{"id", q.value(0).toString()}, {"created_at", q.value(1).toString()}});
    return arr;
}

bool LocalDb::deleteSession(const QString &sessionId) {
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM session_messages WHERE session_id=?");
    q.addBindValue(sessionId);
    q.exec();
    q.prepare("DELETE FROM assistant_sessions WHERE id=?");
    q.addBindValue(sessionId);
    return q.exec();
}

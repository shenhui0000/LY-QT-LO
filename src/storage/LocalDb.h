#pragma once
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QSqlDatabase>

class LocalDb {
public:
    explicit LocalDb(const QString &path);
    ~LocalDb();

    bool isOpen() const;

    // ── 识别历史 ──────────────────────────────────────────────
    bool        saveHistory(const QString &templateId, const QString &templateName,
                            const QJsonObject &extracted, const QJsonObject &aiResult,
                            const QJsonArray &ruleResults,
                            const QString &status, qint64 durationMs);
    QJsonArray  queryHistory(int limit = 50, int offset = 0);
    QJsonObject queryHistoryDetail(const QString &id);
    bool        clearHistory();

    // ── 模板 CRUD ────────────────────────────────────────────
    QJsonArray  queryTemplates(const QString &keyword = {}, const QString &systemType = {});
    QJsonObject queryTemplate(const QString &id);
    bool        saveTemplate(const QJsonObject &tmpl);   // insert or replace
    bool        deleteTemplate(const QString &id);
    bool        duplicateTemplate(const QString &id);
    QString     exportTemplates(const QStringList &ids);
    int         importTemplates(const QString &jsonStr,
                                int &skipped, int &failed, QStringList &errors);

    // ── 助手会话 ─────────────────────────────────────────────
    QString    createSession(const QString &assistantId);
    bool       appendMessage(const QString &sessionId, const QString &role, const QString &content);
    QJsonArray querySessionMessages(const QString &sessionId);
    QJsonArray querySessions(const QString &assistantId, int limit = 20);
    bool       deleteSession(const QString &sessionId);

private:
    void migrate();
    QSqlDatabase m_db;
};

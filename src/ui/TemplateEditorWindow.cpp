#include "TemplateEditorWindow.h"
#include "app/Application.h"
#include "storage/LocalDb.h"
#include "ui/LyStyle.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QTabWidget>
#include <QTextEdit>
#include <QUuid>
#include <QVBoxLayout>

using namespace LyStyle;

TemplateEditorWindow::TemplateEditorWindow(const QString &templateId, QWidget *parent)
    : QWidget(parent), m_templateId(templateId)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(QStringLiteral("模板编辑"));
    setFixedSize(720, 640);
    buildUi();
    if (!templateId.isEmpty()) loadTemplate(templateId);
}

void TemplateEditorWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffffff"));
    p.drawRoundedRect(rect(), kWorkspaceRadius, kWorkspaceRadius);
}

void TemplateEditorWindow::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Header
    auto *header = new QWidget;
    header->setFixedHeight(56);
    header->setStyleSheet("background:linear-gradient(180deg,#fff,#f8fafc);"
                          "border-bottom:1px solid rgba(148,163,184,0.14);");
    auto *hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(18, 0, 12, 0);
    auto *title = new QLabel(m_templateId.isEmpty()
                             ? QStringLiteral("新建智能体") : QStringLiteral("编辑模板"));
    title->setStyleSheet("font-size:18px;font-weight:700;color:#0f172a;");
    hLay->addWidget(title);
    hLay->addStretch();

    auto *saveBtn = new QPushButton(QStringLiteral("保存"));
    saveBtn->setStyleSheet(
        "QPushButton{height:34px;padding:0 18px;border-radius:12px;font-size:13px;"
        "font-weight:700;border:none;background:linear-gradient(180deg,#2563eb,#1d4ed8);color:#fff;}"
        "QPushButton:hover{background:#2563eb;}");
    saveBtn->setCursor(Qt::PointingHandCursor);
    connect(saveBtn, &QPushButton::clicked, this, &TemplateEditorWindow::onSave);
    hLay->addWidget(saveBtn);

    auto *closeBtn = new QPushButton(QStringLiteral("✕"));
    closeBtn->setFixedSize(34, 34);
    closeBtn->setStyleSheet(
        "QPushButton{border:none;background:transparent;font-size:14px;color:#64748b;border-radius:6px;}"
        "QPushButton:hover{background:rgba(0,0,0,0.06);}");
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::hide);
    hLay->addWidget(closeBtn);
    root->addWidget(header);

    // Tabs
    m_tabs = new QTabWidget;
    m_tabs->setStyleSheet(QStringLiteral(R"(
        QTabWidget::pane{border:none;background:#fff;}
        QTabBar::tab{padding:10px 18px;font-size:13px;color:#64748b;border:none;background:transparent;}
        QTabBar::tab:selected{color:#2563eb;border-bottom:2px solid #2563eb;font-weight:600;}
        QTabBar::tab:hover{color:#334155;}
    )"));

    // Tab 1: 基本信息
    auto *basicTab = new QWidget;
    auto *bLay = new QFormLayout(basicTab);
    bLay->setContentsMargins(24, 20, 24, 20);
    bLay->setSpacing(14);
    bLay->setLabelAlignment(Qt::AlignRight);

    auto inputStyle = QStringLiteral(
        "QLineEdit,QComboBox,QTextEdit{border:1px solid rgba(148,163,184,0.2);"
        "border-radius:10px;padding:8px 12px;font-size:13px;background:#fff;}"
        "QLineEdit:focus,QComboBox:focus,QTextEdit:focus{border-color:#2563eb;}");
    auto labelStyle = QStringLiteral("font-size:13px;color:#64748b;");

    m_name = new QLineEdit;
    m_name->setPlaceholderText(QStringLiteral("例如：急诊 HIS 门诊病历"));
    m_name->setStyleSheet(inputStyle);
    auto *nLbl = new QLabel(QStringLiteral("名称"));
    nLbl->setStyleSheet(labelStyle);
    bLay->addRow(nLbl, m_name);

    m_systemType = new QComboBox;
    m_systemType->addItems({"HIS", "LIS", "PACS", "EMC", "其他"});
    m_systemType->setStyleSheet(inputStyle);
    auto *stLbl = new QLabel(QStringLiteral("系统类型"));
    stLbl->setStyleSheet(labelStyle);
    bLay->addRow(stLbl, m_systemType);

    m_vendor = new QLineEdit;
    m_vendor->setPlaceholderText(QStringLiteral("厂商名称（可选）"));
    m_vendor->setStyleSheet(inputStyle);
    auto *vLbl = new QLabel(QStringLiteral("厂商"));
    vLbl->setStyleSheet(labelStyle);
    bLay->addRow(vLbl, m_vendor);

    m_version = new QLineEdit;
    m_version->setText("1.0.0");
    m_version->setStyleSheet(inputStyle);
    auto *verLbl = new QLabel(QStringLiteral("版本"));
    verLbl->setStyleSheet(labelStyle);
    bLay->addRow(verLbl, m_version);

    m_enabled = new QCheckBox(QStringLiteral("启用此模板"));
    m_enabled->setChecked(true);
    m_enabled->setStyleSheet("font-size:13px;");
    bLay->addRow(new QLabel, m_enabled);

    m_tabs->addTab(basicTab, QStringLiteral("基本信息"));

    // Tab 2: AI 上下文
    auto *aiTab = new QWidget;
    auto *aLay = new QVBoxLayout(aiTab);
    aLay->setContentsMargins(24, 20, 24, 20);
    aLay->setSpacing(12);

    auto addField = [&](QLayout *lay, const QString &label, QWidget *w) {
        auto *lbl = new QLabel(label);
        lbl->setStyleSheet("font-size:12px;color:#64748b;font-weight:600;margin-bottom:4px;");
        lay->addWidget(lbl);
        lay->addWidget(w);
    };

    m_scene = new QLineEdit;
    m_scene->setPlaceholderText(QStringLiteral("例如：门诊病历"));
    m_scene->setStyleSheet(inputStyle);
    addField(aLay, QStringLiteral("场景名称"), m_scene);

    m_systemPrompt = new QTextEdit;
    m_systemPrompt->setPlaceholderText(QStringLiteral("AI 系统提示词，描述分析任务和期望的输出格式..."));
    m_systemPrompt->setStyleSheet(inputStyle);
    m_systemPrompt->setMinimumHeight(140);
    addField(aLay, QStringLiteral("系统提示词"), m_systemPrompt);

    m_outputSchema = new QTextEdit;
    m_outputSchema->setPlaceholderText(QStringLiteral("JSON Schema（可选），用于约束 AI 输出结构"));
    m_outputSchema->setStyleSheet(inputStyle);
    m_outputSchema->setMinimumHeight(100);
    addField(aLay, QStringLiteral("输出 Schema（JSON）"), m_outputSchema);

    m_tabs->addTab(aiTab, QStringLiteral("AI 上下文"));

    root->addWidget(m_tabs, 1);
}

void TemplateEditorWindow::loadTemplate(const QString &id) {
    m_templateId = id;
    const QJsonObject tmpl = Application::instance()->db()->queryTemplate(id);
    if (tmpl.isEmpty()) return;
    populateFromJson(tmpl);
}

void TemplateEditorWindow::populateFromJson(const QJsonObject &tmpl) {
    m_name->setText(tmpl["name"].toString());
    const QString st = tmpl["system_type"].toString();
    const int idx = m_systemType->findText(st);
    if (idx >= 0) m_systemType->setCurrentIndex(idx);
    m_vendor->setText(tmpl["vendor"].toString());
    m_version->setText(tmpl["version"].toString("1.0.0"));
    m_enabled->setChecked(tmpl["is_enabled"].toBool(true));

    const QJsonObject ai = tmpl["ai_context"].toObject();
    m_scene->setText(ai["scene"].toString());
    m_systemPrompt->setPlainText(ai["system_prompt"].toString());
    const QJsonValue schema = ai["output_schema"];
    if (!schema.isNull() && !schema.isUndefined()) {
        m_outputSchema->setPlainText(
            QString::fromUtf8(QJsonDocument(schema.toObject()).toJson(QJsonDocument::Indented)));
    }
}

QJsonObject TemplateEditorWindow::collectToJson() const {
    QJsonObject tmpl;
    if (!m_templateId.isEmpty()) tmpl["id"] = m_templateId;
    tmpl["name"]        = m_name->text().trimmed();
    tmpl["system_type"] = m_systemType->currentText();
    tmpl["vendor"]      = m_vendor->text().trimmed();
    tmpl["version"]     = m_version->text().trimmed();
    tmpl["is_enabled"]  = m_enabled->isChecked();

    QJsonObject ai;
    ai["scene"]          = m_scene->text().trimmed();
    ai["system_prompt"]  = m_systemPrompt->toPlainText().trimmed();
    ai["pipeline_mode"]  = QStringLiteral("legacy");
    const QString schemaText = m_outputSchema->toPlainText().trimmed();
    if (!schemaText.isEmpty()) {
        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(schemaText.toUtf8(), &err);
        if (err.error == QJsonParseError::NoError)
            ai["output_schema"] = doc.object();
    }
    tmpl["ai_context"] = ai;

    if (!tmpl.contains("fields"))         tmpl["fields"]          = QJsonArray{};
    if (!tmpl.contains("message_configs"))tmpl["message_configs"] = QJsonArray{};
    return tmpl;
}

void TemplateEditorWindow::onSave() {
    QJsonObject tmpl = collectToJson();
    if (tmpl["name"].toString().isEmpty()) {
        // highlight name field
        m_name->setStyleSheet(m_name->styleSheet() + "border-color:#dc2626;");
        m_name->setFocus();
        return;
    }
    if (m_templateId.isEmpty()) {
        tmpl["id"] = QUuid::createUuid().toString(QUuid::WithoutBraces);
        m_templateId = tmpl["id"].toString();
    }
    Application::instance()->db()->saveTemplate(tmpl);
    emit saved();
    hide();
}

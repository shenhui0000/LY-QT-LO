#include "SettingsDialog.h"
#include "core/AiClient.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTextEdit>
#include <QVBoxLayout>

static QString sectionStyle() {
    return QStringLiteral(
        "QGroupBox{font-size:13px;font-weight:600;color:#334155;"
        "border:1px solid rgba(148,163,184,0.18);border-radius:10px;margin-top:8px;"
        "padding:14px 14px 12px 14px;}"
        "QGroupBox::title{subcontrol-origin:margin;left:12px;padding:0 4px;}");
}
static QString inputStyle() {
    return QStringLiteral(
        "QLineEdit,QComboBox,QSpinBox,QTextEdit{"
        "border:1px solid rgba(148,163,184,0.2);border-radius:8px;"
        "padding:7px 10px;font-size:13px;background:#fff;}"
        "QLineEdit:focus,QComboBox:focus,QSpinBox:focus,QTextEdit:focus{"
        "border-color:#2563eb;}");
}
static QString labelStyle() { return QStringLiteral("font-size:13px;color:#64748b;"); }

SettingsDialog::SettingsDialog(SettingsManager *settings, QWidget *parent)
    : QDialog(parent), m_settings(settings)
{
    setWindowTitle(QStringLiteral("设置中心"));
    setMinimumSize(740, 580);
    setStyleSheet(QStringLiteral("QDialog{background:#f8fafc;}") + inputStyle() + sectionStyle());
    buildUi();
    loadValues();
}

void SettingsDialog::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Header
    auto *header = new QWidget;
    header->setFixedHeight(52);
    header->setStyleSheet("background:#fff;border-bottom:1px solid rgba(148,163,184,0.14);");
    auto *hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(20, 0, 16, 0);
    auto *htitle = new QLabel(QStringLiteral("设置中心"));
    htitle->setStyleSheet("font-size:16px;font-weight:700;color:#0f172a;");
    hLay->addWidget(htitle);
    hLay->addStretch();
    auto *closeBtn = new QPushButton(QStringLiteral("✕"));
    closeBtn->setFixedSize(28, 28);
    closeBtn->setStyleSheet(
        "QPushButton{border:none;background:transparent;font-size:13px;color:#64748b;border-radius:6px;}"
        "QPushButton:hover{background:rgba(0,0,0,0.07);}");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    hLay->addWidget(closeBtn);
    root->addWidget(header);

    // Tabs
    auto *tabs = new QTabWidget;
    tabs->setStyleSheet(QStringLiteral(R"(
        QTabWidget::pane{border:none;background:#f8fafc;}
        QTabBar{background:#fff;border-bottom:1px solid rgba(148,163,184,0.14);}
        QTabBar::tab{padding:12px 22px;font-size:13px;color:#64748b;border:none;background:transparent;}
        QTabBar::tab:selected{color:#2563eb;border-bottom:2px solid #2563eb;font-weight:600;}
        QTabBar::tab:hover{color:#334155;}
    )"));

    auto *sysTab = new QWidget;
    buildSystemTab(sysTab);
    tabs->addTab(sysTab, QStringLiteral("系统"));

    auto *featTab = new QWidget;
    buildFeaturesTab(featTab);
    tabs->addTab(featTab, QStringLiteral("功能"));

    root->addWidget(tabs, 1);

    // Footer
    auto *footer = new QWidget;
    footer->setFixedHeight(52);
    footer->setStyleSheet("background:#fff;border-top:1px solid rgba(148,163,184,0.12);");
    auto *fLay = new QHBoxLayout(footer);
    fLay->setContentsMargins(20, 0, 20, 0);
    fLay->addStretch();
    auto *cancelBtn = new QPushButton(QStringLiteral("取消"));
    cancelBtn->setStyleSheet(
        "QPushButton{height:34px;padding:0 18px;border-radius:8px;font-size:13px;"
        "border:1px solid rgba(148,163,184,0.2);background:#fff;color:#334155;}"
        "QPushButton:hover{background:#f1f5f9;}");
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    fLay->addWidget(cancelBtn);
    auto *saveBtn = new QPushButton(QStringLiteral("保存"));
    saveBtn->setStyleSheet(
        "QPushButton{height:34px;padding:0 18px;border-radius:8px;font-size:13px;"
        "font-weight:700;border:none;background:#2563eb;color:#fff;}"
        "QPushButton:hover{background:#1d4ed8;}");
    connect(saveBtn, &QPushButton::clicked, this, &SettingsDialog::onSaveSystem);
    fLay->addWidget(saveBtn);
    root->addWidget(footer);
}

void SettingsDialog::buildSystemTab(QWidget *tab) {
    auto *scroll = new QScrollArea(tab);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea{border:none;background:#f8fafc;}");
    auto *content = new QWidget;
    content->setStyleSheet("background:#f8fafc;");
    auto *lay = new QVBoxLayout(content);
    lay->setContentsMargins(20, 16, 20, 20);
    lay->setSpacing(16);

    // AI Mode
    {
        auto *grp = new QGroupBox(QStringLiteral("AI 接入模式"));
        auto *f = new QFormLayout(grp);
        f->setLabelAlignment(Qt::AlignRight);
        m_aiMode = new QComboBox;
        m_aiMode->addItem(QStringLiteral("通用 OpenAI 兼容接口"), "generic");
        m_aiMode->addItem(QStringLiteral("吾爱 AI（wuai）"),     "wuai");
        auto *al = new QLabel(QStringLiteral("接入模式")); al->setStyleSheet(labelStyle());
        f->addRow(al, m_aiMode);
        lay->addWidget(grp);
    }

    // AI Config
    {
        auto *grp = new QGroupBox(QStringLiteral("AI 服务配置"));
        auto *f = new QFormLayout(grp);
        f->setLabelAlignment(Qt::AlignRight);
        f->setSpacing(10);
        m_apiUrl = new QLineEdit;
        m_apiUrl->setPlaceholderText(QStringLiteral("https://api.openai.com/v1"));
        m_apiKey = new QLineEdit;
        m_apiKey->setEchoMode(QLineEdit::Password);
        m_apiKey->setPlaceholderText(QStringLiteral("sk-..."));
        m_modelName = new QLineEdit;
        m_modelName->setPlaceholderText(QStringLiteral("gpt-4o"));
        m_multimodal = new QCheckBox(QStringLiteral("启用多模态（截图直接发给模型）"));
        m_multimodal->setStyleSheet("font-size:13px;");
        m_maxTokens = new QSpinBox;
        m_maxTokens->setRange(256, 32768);
        m_maxTokens->setSingleStep(256);
        m_timeoutSecs = new QSpinBox;
        m_timeoutSecs->setRange(5, 120);
        m_timeoutSecs->setSuffix(QStringLiteral(" 秒"));
        auto mk = [](const QString &t){ auto *l = new QLabel(t); l->setStyleSheet(labelStyle()); return l; };
        f->addRow(mk(QStringLiteral("API Base URL")), m_apiUrl);
        f->addRow(mk(QStringLiteral("API Key")),      m_apiKey);
        f->addRow(mk(QStringLiteral("模型名称")),     m_modelName);
        f->addRow(mk(QStringLiteral("最大 Token")),   m_maxTokens);
        f->addRow(mk(QStringLiteral("超时")),         m_timeoutSecs);
        f->addRow(new QLabel, m_multimodal);

        // Test connection
        auto *testRow = new QHBoxLayout;
        auto *testBtn = new QPushButton(QStringLiteral("测试连接"));
        testBtn->setStyleSheet(
            "QPushButton{height:30px;padding:0 14px;border-radius:7px;font-size:12px;"
            "border:1px solid rgba(148,163,184,0.2);background:#fff;color:#334155;}"
            "QPushButton:hover{background:#f1f5f9;}");
        connect(testBtn, &QPushButton::clicked, this, &SettingsDialog::onTestConnection);
        testRow->addWidget(testBtn);
        m_testResult = new QLabel;
        m_testResult->setStyleSheet("font-size:12px;");
        testRow->addWidget(m_testResult);
        testRow->addStretch();
        f->addRow(new QLabel, new QWidget); // spacer
        auto *testW = new QWidget; testW->setLayout(testRow);
        f->addRow(new QLabel, testW);

        lay->addWidget(grp);
    }

    // Recognition
    {
        auto *grp = new QGroupBox(QStringLiteral("识别设置"));
        auto *f = new QFormLayout(grp);
        f->setLabelAlignment(Qt::AlignRight);
        f->setSpacing(10);
        m_idleMs = new QSpinBox;
        m_idleMs->setRange(500, 10000);
        m_idleMs->setSuffix(QStringLiteral(" ms"));
        m_idleMs->setSingleStep(500);
        m_captureMode = new QComboBox;
        m_captureMode->addItem(QStringLiteral("活动窗口"), "active_window");
        m_captureMode->addItem(QStringLiteral("全屏"),     "fullscreen");
        m_showUnrecognized = new QCheckBox(QStringLiteral("显示未匹配窗口的识别结果"));
        m_showUnrecognized->setStyleSheet("font-size:13px;");
        m_retentionDays = new QSpinBox;
        m_retentionDays->setRange(1, 365);
        m_retentionDays->setSuffix(QStringLiteral(" 天"));
        auto mk = [](const QString &t){ auto *l = new QLabel(t); l->setStyleSheet(labelStyle()); return l; };
        f->addRow(mk(QStringLiteral("触发阈值")),     m_idleMs);
        f->addRow(mk(QStringLiteral("截屏模式")),     m_captureMode);
        f->addRow(mk(QStringLiteral("历史保留")),     m_retentionDays);
        f->addRow(new QLabel, m_showUnrecognized);
        lay->addWidget(grp);
    }

    // Mini bubble
    {
        auto *grp = new QGroupBox(QStringLiteral("悬浮球 / 气泡"));
        auto *f = new QFormLayout(grp);
        f->setLabelAlignment(Qt::AlignRight);
        m_miniBubble = new QComboBox;
        m_miniBubble->addItem(QStringLiteral("简洁（仅显示状态）"),       "simple");
        m_miniBubble->addItem(QStringLiteral("详细（展示识别内容摘要）"), "detailed");
        auto *ml = new QLabel(QStringLiteral("气泡模式")); ml->setStyleSheet(labelStyle());
        f->addRow(ml, m_miniBubble);
        lay->addWidget(grp);
    }

    lay->addStretch();
    scroll->setWidget(content);
    auto *tl = new QVBoxLayout(tab);
    tl->setContentsMargins(0, 0, 0, 0);
    tl->addWidget(scroll);
}

void SettingsDialog::buildFeaturesTab(QWidget *tab) {
    auto *tl = new QVBoxLayout(tab);
    tl->setContentsMargins(0, 0, 0, 0);

    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(1);
    splitter->setStyleSheet("QSplitter::handle{background:rgba(148,163,184,0.14);}");

    // Left: assistant list
    auto *left = new QWidget;
    left->setFixedWidth(200);
    left->setStyleSheet("background:#fff;border-right:1px solid rgba(148,163,184,0.12);");
    auto *lLay = new QVBoxLayout(left);
    lLay->setContentsMargins(0, 0, 0, 0);
    lLay->setSpacing(0);
    auto *listHeader = new QWidget;
    listHeader->setFixedHeight(44);
    listHeader->setStyleSheet("background:#f8fafc;border-bottom:1px solid rgba(148,163,184,0.12);");
    auto *lhLay = new QHBoxLayout(listHeader);
    lhLay->setContentsMargins(12, 0, 8, 0);
    auto *listTitle = new QLabel(QStringLiteral("助手列表"));
    listTitle->setStyleSheet("font-size:13px;font-weight:600;color:#334155;");
    lhLay->addWidget(listTitle);
    lhLay->addStretch();
    auto *addBtn = new QPushButton(QStringLiteral("+"));
    addBtn->setFixedSize(24, 24);
    addBtn->setStyleSheet(
        "QPushButton{border:none;background:transparent;font-size:16px;color:#2563eb;border-radius:4px;}"
        "QPushButton:hover{background:rgba(37,99,235,0.08);}");
    connect(addBtn, &QPushButton::clicked, this, &SettingsDialog::onAddAssistant);
    lhLay->addWidget(addBtn);
    lLay->addWidget(listHeader);

    m_assistantList = new QListWidget;
    m_assistantList->setStyleSheet(QStringLiteral(R"(
        QListWidget{border:none;background:#fff;outline:none;}
        QListWidget::item{padding:10px 12px;border-bottom:1px solid rgba(0,0,0,0.04);font-size:13px;}
        QListWidget::item:selected{background:rgba(37,99,235,0.08);color:#1d4ed8;}
        QListWidget::item:hover:!selected{background:rgba(0,0,0,0.03);}
    )"));
    connect(m_assistantList, &QListWidget::currentRowChanged,
            this, &SettingsDialog::onAssistantSelected);
    lLay->addWidget(m_assistantList, 1);

    auto *delBtn = new QPushButton(QStringLiteral("删除所选助手"));
    delBtn->setStyleSheet(
        "QPushButton{border:none;background:none;font-size:12px;color:#be123c;"
        "padding:8px 12px;}QPushButton:hover{color:#9f1239;}");
    connect(delBtn, &QPushButton::clicked, this, &SettingsDialog::onDeleteAssistant);
    lLay->addWidget(delBtn);
    splitter->addWidget(left);

    // Right: assistant detail editor
    auto *right = new QScrollArea;
    right->setWidgetResizable(true);
    right->setFrameShape(QFrame::NoFrame);
    right->setStyleSheet("QScrollArea{border:none;background:#f8fafc;}");
    auto *rightContent = new QWidget;
    rightContent->setStyleSheet("background:#f8fafc;");
    auto *rLay = new QVBoxLayout(rightContent);
    rLay->setContentsMargins(20, 16, 20, 20);
    rLay->setSpacing(14);

    // Name + enabled
    auto *nameRow = new QHBoxLayout;
    m_aName = new QLineEdit;
    m_aName->setPlaceholderText(QStringLiteral("助手名称"));
    m_aName->setStyleSheet(inputStyle());
    nameRow->addWidget(m_aName, 1);
    m_aEnabled = new QCheckBox(QStringLiteral("启用"));
    m_aEnabled->setStyleSheet("font-size:13px;");
    nameRow->addWidget(m_aEnabled);
    rLay->addLayout(nameRow);

    auto addPromptSection = [&](const QString &label, QTextEdit *&edit) {
        auto *grp = new QGroupBox(label);
        auto *gl = new QVBoxLayout(grp);
        edit = new QTextEdit;
        edit->setMinimumHeight(90);
        edit->setMaximumHeight(140);
        edit->setStyleSheet(inputStyle());
        gl->addWidget(edit);
        rLay->addWidget(grp);
    };
    addPromptSection(QStringLiteral("系统提示词"), m_aSystemPrompt);
    addPromptSection(QStringLiteral("角色提示词"), m_aRolePrompt);
    addPromptSection(QStringLiteral("约束提示词"), m_aConstraint);
    rLay->addStretch();

    right->setWidget(rightContent);
    splitter->addWidget(right);
    splitter->setSizes({200, 500});
    tl->addWidget(splitter);
}

void SettingsDialog::loadValues() {
    // AI
    const auto cfg = m_settings->aiConfig();
    m_apiUrl->setText(cfg.apiUrl);
    m_apiKey->setText(cfg.apiKey);
    m_modelName->setText(cfg.modelName);
    m_maxTokens->setValue(cfg.maxTokens);
    m_timeoutSecs->setValue(cfg.timeoutSecs);
    m_multimodal->setChecked(cfg.multimodal);
    {
        int idx = m_aiMode->findData(m_settings->aiMode());
        if (idx >= 0) m_aiMode->setCurrentIndex(idx);
    }

    // Recognition
    const auto rec = m_settings->recognitionSettings();
    m_idleMs->setValue(rec.delayMs);
    m_showUnrecognized->setChecked(rec.showUnrecognized);
    m_retentionDays->setValue(rec.historyRetentionDays);
    {
        int idx = m_captureMode->findData(m_settings->captureMode());
        if (idx >= 0) m_captureMode->setCurrentIndex(idx);
    }
    {
        int idx = m_miniBubble->findData(m_settings->miniBubbleMode());
        if (idx >= 0) m_miniBubble->setCurrentIndex(idx);
    }

    // Assistants
    loadAssistants();
}

void SettingsDialog::loadAssistants() {
    m_assistantList->clear();
    const auto list = m_settings->assistants();
    for (const auto &a : list) {
        auto *item = new QListWidgetItem(a.name.isEmpty() ? QStringLiteral("未命名助手") : a.name);
        item->setData(Qt::UserRole, a.id);
        if (!a.enabled)
            item->setForeground(QColor("#94a3b8"));
        m_assistantList->addItem(item);
    }
    if (m_assistantList->count() > 0)
        m_assistantList->setCurrentRow(0);
}

void SettingsDialog::onAssistantSelected(int row) {
    if (row < 0) { m_currentAssistantId.clear(); return; }
    auto *item = m_assistantList->item(row);
    if (!item) return;
    const QString id = item->data(Qt::UserRole).toString();
    const auto list = m_settings->assistants();
    for (const auto &a : list) {
        if (a.id == id) {
            m_currentAssistantId = id;
            m_aName->setText(a.name);
            m_aEnabled->setChecked(a.enabled);
            m_aSystemPrompt->setPlainText(a.systemPrompt);
            m_aRolePrompt->setPlainText(a.rolePrompt);
            m_aConstraint->setPlainText(a.constraintPrompt);
            return;
        }
    }
}

void SettingsDialog::saveCurrentAssistant() {
    if (m_currentAssistantId.isEmpty()) return;
    AssistantConfig a;
    a.id              = m_currentAssistantId;
    a.name            = m_aName->text().trimmed();
    a.enabled         = m_aEnabled->isChecked();
    a.systemPrompt    = m_aSystemPrompt->toPlainText();
    a.systemPromptVisible = true;
    a.rolePrompt      = m_aRolePrompt->toPlainText();
    a.rolePromptVisible = true;
    a.constraintPrompt= m_aConstraint->toPlainText();
    a.constraintPromptVisible = true;
    m_settings->updateAssistant(a);
    // Refresh list label
    if (auto *item = m_assistantList->currentItem())
        item->setText(a.name.isEmpty() ? QStringLiteral("未命名助手") : a.name);
}

void SettingsDialog::onAddAssistant() {
    saveCurrentAssistant();
    const QString id = m_settings->addAssistant();
    auto *item = new QListWidgetItem(QStringLiteral("新建助手"));
    item->setData(Qt::UserRole, id);
    item->setForeground(QColor("#94a3b8"));
    m_assistantList->addItem(item);
    m_assistantList->setCurrentItem(item);
}

void SettingsDialog::onDeleteAssistant() {
    auto *item = m_assistantList->currentItem();
    if (!item) return;
    if (m_assistantList->count() <= 1) return; // keep at least one
    const QString id = item->data(Qt::UserRole).toString();
    m_settings->removeAssistant(id);
    delete m_assistantList->takeItem(m_assistantList->currentRow());
    m_currentAssistantId.clear();
}

void SettingsDialog::onTestConnection() {
    m_testResult->setText(QStringLiteral("测试中..."));
    m_testResult->setStyleSheet("font-size:12px;color:#64748b;");
    AiServiceConfig cfg = m_settings->aiConfig();
    cfg.apiUrl    = m_apiUrl->text().trimmed();
    cfg.apiKey    = m_apiKey->text().trimmed();
    cfg.modelName = m_modelName->text().trimmed();
    auto *client = new AiClient(cfg, this);
    // Use analyzeData with a trivial ping prompt
    client->analyzeData({}, QStringLiteral("reply ok"), QJsonArray{}, {},
        [this, client](AiResult result) {
            if (result.success) {
                m_testResult->setText(QStringLiteral("✓ 连接成功"));
                m_testResult->setStyleSheet("font-size:12px;color:#15803d;");
            } else {
                m_testResult->setText(QStringLiteral("✗ ") + result.errorMessage);
                m_testResult->setStyleSheet("font-size:12px;color:#dc2626;");
            }
            client->deleteLater();
        });
}

void SettingsDialog::onSaveSystem() {
    // Save current assistant edits before closing
    saveCurrentAssistant();

    AiServiceConfig cfg = m_settings->aiConfig();
    cfg.apiUrl      = m_apiUrl->text().trimmed();
    cfg.apiKey      = m_apiKey->text().trimmed();
    cfg.modelName   = m_modelName->text().trimmed();
    cfg.maxTokens   = m_maxTokens->value();
    cfg.timeoutSecs = m_timeoutSecs->value();
    cfg.multimodal  = m_multimodal->isChecked();
    m_settings->setAiConfig(cfg);
    m_settings->setAiMode(m_aiMode->currentData().toString());
    m_settings->setCaptureMode(m_captureMode->currentData().toString());
    m_settings->setMiniBubbleMode(m_miniBubble->currentData().toString());

    RecognitionSettings rec = m_settings->recognitionSettings();
    rec.delayMs              = m_idleMs->value();
    rec.showUnrecognized     = m_showUnrecognized->isChecked();
    rec.historyRetentionDays = m_retentionDays->value();
    m_settings->setRecognitionSettings(rec);
    m_settings->setIdleThresholdMs(m_idleMs->value());

    emit aiConfigChanged();
    accept();
}

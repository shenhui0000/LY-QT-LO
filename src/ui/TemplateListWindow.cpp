#include "TemplateListWindow.h"
#include "TemplateEditorWindow.h"
#include "app/Application.h"
#include "storage/LocalDb.h"
#include "ui/LyStyle.h"
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

using namespace LyStyle;

TemplateListWindow::TemplateListWindow(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(QStringLiteral("智能体管理"));
    setFixedSize(700, 600);
    buildUi();
    loadTemplates();
}

void TemplateListWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffffff"));
    p.drawRoundedRect(rect(), kWorkspaceRadius, kWorkspaceRadius);
}

void TemplateListWindow::buildUi() {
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
    auto *title = new QLabel(QStringLiteral("智能体管理"));
    title->setStyleSheet("font-size:22px;font-weight:800;color:#0f172a;");
    hLay->addWidget(title);
    hLay->addStretch();

    auto btnStyle = [](const QString &bg, const QString &color) {
        return QStringLiteral("QPushButton{height:34px;padding:0 14px;border-radius:12px;"
                              "font-size:13px;font-weight:700;border:none;"
                              "background:%1;color:%2;}"
                              "QPushButton:hover{opacity:0.9;}").arg(bg, color);
    };
    auto *newBtn = new QPushButton(QStringLiteral("+ 新建智能体"));
    newBtn->setStyleSheet(btnStyle("linear-gradient(180deg,#2563eb,#1d4ed8)", "#fff"));
    newBtn->setCursor(Qt::PointingHandCursor);
    connect(newBtn, &QPushButton::clicked, this, &TemplateListWindow::onCreateClicked);
    hLay->addWidget(newBtn);

    auto *importBtn = new QPushButton(QStringLiteral("导入"));
    importBtn->setStyleSheet(
        "QPushButton{height:34px;padding:0 12px;border-radius:12px;font-size:13px;font-weight:600;"
        "border:1px solid rgba(148,163,184,0.18);background:#fff;color:#334155;}"
        "QPushButton:hover{background:#f8fafc;}");
    importBtn->setCursor(Qt::PointingHandCursor);
    connect(importBtn, &QPushButton::clicked, this, &TemplateListWindow::onImportFile);
    hLay->addWidget(importBtn);

    auto *closeBtn = new QPushButton(QStringLiteral("✕"));
    closeBtn->setFixedSize(34, 34);
    closeBtn->setStyleSheet(
        "QPushButton{border:none;background:transparent;font-size:14px;color:#64748b;border-radius:6px;}"
        "QPushButton:hover{background:rgba(0,0,0,0.06);}");
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::hide);
    hLay->addWidget(closeBtn);
    root->addWidget(header);

    // Search bar
    auto *searchBar = new QWidget;
    searchBar->setFixedHeight(52);
    searchBar->setStyleSheet("border-bottom:1px solid rgba(148,163,184,0.12);background:#fff;");
    auto *sLay = new QHBoxLayout(searchBar);
    sLay->setContentsMargins(18, 8, 18, 8);
    sLay->setSpacing(8);
    m_search = new QLineEdit;
    m_search->setPlaceholderText(QStringLiteral("搜索智能体名称..."));
    m_search->setStyleSheet(
        "QLineEdit{border:1px solid rgba(148,163,184,0.16);border-radius:12px;"
        "padding:8px 12px;font-size:13px;outline:none;}"
        "QLineEdit:focus{border-color:#2563eb;}");
    connect(m_search, &QLineEdit::textChanged, this, [this]{ QTimer::singleShot(300, this, &TemplateListWindow::onSearch); });
    sLay->addWidget(m_search, 1);

    m_typeFilter = new QComboBox;
    m_typeFilter->addItems({"全部系统", "HIS", "LIS", "PACS", "EMC"});
    m_typeFilter->setStyleSheet(
        "QComboBox{border:1px solid rgba(148,163,184,0.16);border-radius:12px;"
        "padding:8px 12px;font-size:13px;background:#fff;}"
        "QComboBox::drop-down{border:none;}");
    connect(m_typeFilter, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &TemplateListWindow::onSearch);
    sLay->addWidget(m_typeFilter);
    root->addWidget(searchBar);

    // Scrollable body
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea{border:none;background:#f8fafc;}");
    m_listBody = new QWidget;
    m_listBody->setStyleSheet("background:#f8fafc;");
    m_listLay = new QVBoxLayout(m_listBody);
    m_listLay->setContentsMargins(12, 10, 12, 14);
    m_listLay->setSpacing(8);
    m_listLay->addStretch();
    scroll->setWidget(m_listBody);
    root->addWidget(scroll, 1);
}

void TemplateListWindow::loadTemplates() {
    // Remove all cards (keep stretch at end)
    while (m_listLay->count() > 1)
        delete m_listLay->takeAt(0)->widget();

    const QString kw = m_search ? m_search->text() : QString();
    const QString st = (m_typeFilter && m_typeFilter->currentIndex() > 0)
                       ? m_typeFilter->currentText() : QString();
    QJsonArray arr = Application::instance()->db()->queryTemplates(kw, st);

    if (arr.isEmpty()) {
        auto *empty = new QLabel(kw.isEmpty() && st.isEmpty()
            ? QStringLiteral("暂无智能体，点击\"新建智能体\"开始创建。")
            : QStringLiteral("没有找到匹配的智能体"));
        empty->setAlignment(Qt::AlignCenter);
        empty->setStyleSheet("font-size:13px;color:#94a3b8;padding:40px;");
        m_listLay->insertWidget(0, empty);
        return;
    }
    int idx = 0;
    for (const QJsonValue &v : arr) {
        addTemplateCard(v.toObject());
        ++idx;
    }
}

void TemplateListWindow::addTemplateCard(const QJsonObject &tmpl) {
    const QString id   = tmpl["id"].toString();
    const QString name = tmpl["name"].toString().isEmpty() ? QStringLiteral("未命名模板") : tmpl["name"].toString();

    auto *card = new QWidget;
    card->setStyleSheet(
        "QWidget{background:rgba(255,255,255,0.88);border-radius:16px;"
        "border:1px solid rgba(148,163,184,0.12);}"
        "QWidget:hover{border-color:rgba(148,163,184,0.22);}");
    auto *cLay = new QHBoxLayout(card);
    cLay->setContentsMargins(14, 12, 14, 12);
    cLay->setSpacing(12);

    // Meta
    auto *meta = new QWidget;
    meta->setStyleSheet("background:transparent;border:none;");
    auto *mLay = new QVBoxLayout(meta);
    mLay->setContentsMargins(0, 0, 0, 0);
    mLay->setSpacing(6);
    auto *topRow = new QHBoxLayout;
    topRow->setSpacing(8);
    auto *nameLabel = new QLabel(name);
    nameLabel->setStyleSheet("font-size:14px;font-weight:800;color:#0f172a;background:transparent;border:none;");
    topRow->addWidget(nameLabel);

    auto addTag = [&](const QString &text, const QString &bg, const QString &color) {
        if (text.isEmpty()) return;
        auto *t = new QLabel(text);
        t->setStyleSheet(QStringLiteral("font-size:11px;font-weight:700;padding:0 8px;"
            "height:22px;border-radius:999px;background:%1;color:%2;border:none;").arg(bg, color));
        t->setFixedHeight(22);
        topRow->addWidget(t);
    };
    addTag(tmpl["system_type"].toString(), "rgba(34,197,94,0.12)", "#15803d");
    addTag(tmpl["vendor"].toString(), "rgba(59,130,246,0.12)", "#1d4ed8");
    const QJsonObject ai = tmpl["ai_context"].toObject();
    addTag(ai["scene"].toString(), "rgba(249,115,22,0.12)", "#c2410c");
    if (!tmpl["is_enabled"].toBool(true))
        addTag(QStringLiteral("已禁用"), "rgba(148,163,184,0.16)", "#64748b");
    topRow->addStretch();
    mLay->addLayout(topRow);

    auto *botRow = new QHBoxLayout;
    botRow->setSpacing(12);
    auto infoStyle = QStringLiteral("font-size:12px;color:#64748b;background:transparent;border:none;");
    auto *vLabel = new QLabel(QStringLiteral("v%1").arg(tmpl["version"].toString()));
    vLabel->setStyleSheet(infoStyle);
    botRow->addWidget(vLabel);
    const int fieldCount = tmpl["fields"].toArray().size();
    auto *fLabel = new QLabel(QStringLiteral("%1 字段").arg(fieldCount));
    fLabel->setStyleSheet(infoStyle);
    botRow->addWidget(fLabel);
    const int msgCount = tmpl["message_configs"].toArray().size();
    if (msgCount) {
        auto *mLabel = new QLabel(QStringLiteral("%1 消息").arg(msgCount));
        mLabel->setStyleSheet(infoStyle);
        botRow->addWidget(mLabel);
    }
    botRow->addStretch();
    mLay->addLayout(botRow);
    cLay->addWidget(meta, 1);

    // Actions
    auto *actW = new QWidget;
    actW->setStyleSheet("background:transparent;border:none;");
    auto *actLay = new QHBoxLayout(actW);
    actLay->setContentsMargins(0, 0, 0, 0);
    actLay->setSpacing(6);

    auto btnStyle = QStringLiteral(
        "QPushButton{height:34px;padding:0 12px;border-radius:12px;font-size:13px;"
        "font-weight:600;border:1px solid rgba(148,163,184,0.18);background:#fff;color:#334155;}"
        "QPushButton:hover{background:#f8fafc;}");

    auto *editBtn = new QPushButton(QStringLiteral("编辑"));
    editBtn->setStyleSheet(
        "QPushButton{height:34px;padding:0 12px;border-radius:12px;font-size:13px;"
        "font-weight:500;border:1px solid rgba(148,163,184,0.18);background:#fff;color:#2563eb;}"
        "QPushButton:hover{background:#eff6ff;}");
    connect(editBtn, &QPushButton::clicked, this, [this, id]{ emit openEditor(id); });
    actLay->addWidget(editBtn);

    auto *exportBtn = new QPushButton(QStringLiteral("导出"));
    exportBtn->setStyleSheet(btnStyle);
    connect(exportBtn, &QPushButton::clicked, this, [this, id] {
        const QString json = Application::instance()->db()->exportTemplates({id});
        const QString path = QFileDialog::getSaveFileName(
            this, QStringLiteral("导出模板"),
            QStringLiteral("template_%1.json").arg(id.left(8)),
            QStringLiteral("JSON (*.json)"));
        if (!path.isEmpty()) {
            QFile f(path); if (f.open(QIODevice::WriteOnly)) f.write(json.toUtf8());
        }
    });
    actLay->addWidget(exportBtn);

    auto *dupBtn = new QPushButton(QStringLiteral("复制"));
    dupBtn->setStyleSheet(btnStyle);
    connect(dupBtn, &QPushButton::clicked, this, [this, id] {
        Application::instance()->db()->duplicateTemplate(id);
        loadTemplates();
    });
    actLay->addWidget(dupBtn);

    auto *delBtn = new QPushButton(QStringLiteral("删除"));
    delBtn->setStyleSheet(
        "QPushButton{height:34px;padding:0 12px;border-radius:12px;font-size:13px;"
        "font-weight:600;border:1px solid rgba(148,163,184,0.18);background:#fff;color:#be123c;}"
        "QPushButton:hover{background:#fff1f2;}");
    connect(delBtn, &QPushButton::clicked, this, [this, id, name]{ onDeleteItem(id, name); });
    actLay->addWidget(delBtn);

    cLay->addWidget(actW);
    m_listLay->insertWidget(m_listLay->count() - 1, card);
}

void TemplateListWindow::onSearch() { loadTemplates(); }

void TemplateListWindow::onCreateClicked() {
    emit openWindowPicker();
}

void TemplateListWindow::onImportFile() {
    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("导入模板"), {}, QStringLiteral("JSON (*.json)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return;
    const QString json = QString::fromUtf8(f.readAll());
    int skipped = 0, failed = 0;
    QStringList errors;
    int imported = Application::instance()->db()->importTemplates(json, skipped, failed, errors);
    QMessageBox::information(this, QStringLiteral("导入结果"),
        QStringLiteral("成功 %1 个，跳过 %2 个，失败 %3 个%4")
            .arg(imported).arg(skipped).arg(failed)
            .arg(errors.isEmpty() ? QString() : QStringLiteral("\n") + errors.join('\n')));
    loadTemplates();
}

void TemplateListWindow::onDeleteItem(const QString &id, const QString &name) {
    auto *dlg = new QMessageBox(this);
    dlg->setWindowTitle(QStringLiteral("确认删除"));
    dlg->setText(QStringLiteral("确定要删除智能体「%1」吗？\n此操作不可撤销").arg(name));
    dlg->setStandardButtons(QMessageBox::Cancel | QMessageBox::Yes);
    dlg->button(QMessageBox::Yes)->setText(QStringLiteral("确认删除"));
    dlg->button(QMessageBox::Cancel)->setText(QStringLiteral("取消"));
    if (dlg->exec() == QMessageBox::Yes) {
        Application::instance()->db()->deleteTemplate(id);
        loadTemplates();
    }
}

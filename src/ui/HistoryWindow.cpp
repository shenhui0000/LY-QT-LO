#include "HistoryWindow.h"
#include "app/Application.h"
#include "storage/LocalDb.h"
#include "ui/LyStyle.h"
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QVBoxLayout>

using namespace LyStyle;

HistoryWindow::HistoryWindow(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(QStringLiteral("识别历史"));
    setFixedSize(680, 560);
    buildUi();
    loadHistory();
}

void HistoryWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffffff"));
    p.drawRoundedRect(rect(), kWorkspaceRadius, kWorkspaceRadius);
}

void HistoryWindow::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Header
    auto *header = new QWidget;
    header->setFixedHeight(52);
    header->setStyleSheet(QStringLiteral("background:#f8fafc;border-bottom:1px solid rgba(148,163,184,0.14);"));
    auto *hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(16, 0, 12, 0);
    auto *title = new QLabel(QStringLiteral("识别历史"));
    title->setStyleSheet(QStringLiteral("font-size:15px;font-weight:600;color:#0f172a;"));
    hLay->addWidget(title);
    hLay->addStretch();
    m_clearBtn = new QPushButton(QStringLiteral("清空"));
    m_clearBtn->setStyleSheet(QStringLiteral(
        "QPushButton{border:none;background:none;font-size:13px;color:#d03050;padding:0 6px;}"
        "QPushButton:hover{color:#be123c;}"));
    m_clearBtn->setCursor(Qt::PointingHandCursor);
    m_clearBtn->hide();
    connect(m_clearBtn, &QPushButton::clicked, this, &HistoryWindow::onClearClicked);
    hLay->addWidget(m_clearBtn);
    auto *closeBtn = new QPushButton(QStringLiteral("✕"));
    closeBtn->setFixedSize(28, 28);
    closeBtn->setStyleSheet(QStringLiteral(
        "QPushButton{border:none;background:transparent;font-size:14px;color:#64748b;border-radius:6px;}"
        "QPushButton:hover{background:rgba(0,0,0,0.06);}"));
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::hide);
    hLay->addWidget(closeBtn);
    root->addWidget(header);

    // Body: splitter
    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setHandleWidth(1);
    splitter->setStyleSheet("QSplitter::handle{background:rgba(0,0,0,0.06);}");

    // Left list
    m_list = new QListWidget;
    m_list->setFixedWidth(240);
    m_list->setStyleSheet(QStringLiteral(R"(
        QListWidget{border:none;background:#ffffff;outline:none;}
        QListWidget::item{padding:0;border-bottom:1px solid rgba(0,0,0,0.04);}
        QListWidget::item:selected{background:rgba(24,160,88,0.06);border-left:2px solid #18a058;}
        QListWidget::item:hover:!selected{background:rgba(0,0,0,0.03);}
    )"));
    connect(m_list, &QListWidget::itemClicked, this, &HistoryWindow::onItemClicked);
    splitter->addWidget(m_list);

    // Right detail
    m_detail = new QWidget;
    m_detail->setStyleSheet("background:#ffffff;");
    auto *detLay = new QVBoxLayout(m_detail);
    detLay->setContentsMargins(16, 14, 16, 14);
    detLay->setSpacing(0);
    m_detTitle = new QLabel;
    m_detTitle->setStyleSheet("font-size:14px;font-weight:600;color:#0f172a;margin-bottom:12px;");
    m_detTitle->setWordWrap(true);
    detLay->addWidget(m_detTitle);
    auto *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea{border:none;background:transparent;}");
    m_detBody = new QWidget;
    m_detBody->setStyleSheet("background:transparent;");
    new QVBoxLayout(m_detBody);
    scroll->setWidget(m_detBody);
    detLay->addWidget(scroll, 1);
    splitter->addWidget(m_detail);

    splitter->setSizes({240, 440});
    root->addWidget(splitter, 1);
}

void HistoryWindow::loadHistory() {
    m_items = Application::instance()->db()->queryHistory(50);
    m_list->clear();
    for (const QJsonValue &v : m_items) {
        const QJsonObject o = v.toObject();
        auto *item = new QListWidgetItem;
        // Build a small widget per row
        auto *w = new QWidget;
        w->setFixedHeight(56);
        auto *lay = new QVBoxLayout(w);
        lay->setContentsMargins(12, 8, 12, 8);
        lay->setSpacing(2);
        auto *top = new QHBoxLayout;
        auto *nameLabel = new QLabel(o["template_name"].toString().isEmpty()
                                     ? QStringLiteral("未知模板")
                                     : o["template_name"].toString());
        nameLabel->setStyleSheet("font-size:13px;color:#333;font-weight:500;");
        top->addWidget(nameLabel);
        top->addStretch();
        const QString ts = o["created_at"].toString();
        auto *timeLabel = new QLabel(ts.length() > 10 ? ts.mid(11, 5) : ts);
        timeLabel->setStyleSheet("font-size:11px;color:#bbb;");
        top->addWidget(timeLabel);
        lay->addLayout(top);
        auto *bot = new QHBoxLayout;
        const QString st = o["status"].toString();
        QString stColor = st == "success" ? "#18a058" : (st == "failed" ? "#d03050" : "#f0a020");
        QString stLabel = st == "success" ? "成功"    : (st == "failed" ? "失败"    : "部分");
        auto *stLbl = new QLabel(stLabel);
        stLbl->setStyleSheet(QStringLiteral("font-size:11px;color:%1;").arg(stColor));
        bot->addWidget(stLbl);
        const int dur = o["duration_ms"].toInt();
        if (dur > 0) {
            auto *durLbl = new QLabel(QStringLiteral("%1ms").arg(dur));
            durLbl->setStyleSheet("font-size:11px;color:#bbb;");
            bot->addWidget(durLbl);
        }
        bot->addStretch();
        lay->addLayout(bot);
        item->setSizeHint(w->sizeHint());
        item->setData(Qt::UserRole, o["id"].toString());
        m_list->addItem(item);
        m_list->setItemWidget(item, w);
    }
    m_clearBtn->setVisible(!m_items.isEmpty());
    clearDetail();
}

void HistoryWindow::onItemClicked(QListWidgetItem *item) {
    const QString id = item->data(Qt::UserRole).toString();
    QJsonObject detail = Application::instance()->db()->queryHistoryDetail(id);
    showDetail(detail);
}

void HistoryWindow::showDetail(const QJsonObject &detail) {
    m_detTitle->setText(detail["template_name"].toString());
    // Rebuild body
    QLayout *old = m_detBody->layout();
    delete old;
    auto *lay = new QVBoxLayout(m_detBody);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(12);

    auto addSection = [&](const QString &heading, QWidget *content) {
        auto *lbl = new QLabel(heading.toUpper());
        lbl->setStyleSheet("font-size:11px;color:#999;font-weight:600;margin-bottom:4px;");
        lay->addWidget(lbl);
        lay->addWidget(content);
    };

    // Extracted data
    const QString extRaw = detail["extracted_data"].toString();
    if (!extRaw.isEmpty()) {
        QJsonObject ext = QJsonDocument::fromJson(extRaw.toUtf8()).object();
        QJsonObject fields = ext.contains("fields") ? ext["fields"].toObject() : ext;
        if (!fields.isEmpty()) {
            auto *grid = new QWidget;
            auto *gl = new QVBoxLayout(grid);
            gl->setContentsMargins(0, 0, 0, 0);
            gl->setSpacing(4);
            for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
                auto *row = new QWidget;
                row->setStyleSheet("background:rgba(0,0,0,0.02);border-radius:4px;");
                auto *rl = new QVBoxLayout(row);
                rl->setContentsMargins(8, 6, 8, 6);
                rl->setSpacing(1);
                auto *kl = new QLabel(it.key());
                kl->setStyleSheet("font-size:11px;color:#bbb;");
                auto *vl = new QLabel(it.value().toVariant().toString());
                vl->setStyleSheet("font-size:13px;color:#333;");
                vl->setWordWrap(true);
                rl->addWidget(kl);
                rl->addWidget(vl);
                gl->addWidget(row);
            }
            addSection(QStringLiteral("提取数据"), grid);
        }
    }

    // AI result
    const QString aiRaw = detail["ai_result"].toString();
    if (!aiRaw.isEmpty()) {
        auto *aiLbl = new QLabel;
        aiLbl->setStyleSheet("font-size:13px;color:#555;line-height:1.6;");
        aiLbl->setWordWrap(true);
        QJsonObject ai = QJsonDocument::fromJson(aiRaw.toUtf8()).object();
        QString text;
        if (ai.contains("raw_text"))
            text = ai["raw_text"].toString();
        else if (!ai.isEmpty())
            text = QString::fromUtf8(QJsonDocument(ai).toJson(QJsonDocument::Indented));
        else
            text = aiRaw;
        aiLbl->setText(text);
        addSection(QStringLiteral("AI 分析"), aiLbl);
    }

    // Rule results
    const QString ruleRaw = detail["message_results"].toString();
    if (!ruleRaw.isEmpty()) {
        QJsonArray rules = QJsonDocument::fromJson(ruleRaw.toUtf8()).array();
        if (!rules.isEmpty()) {
            auto *ruleW = new QWidget;
            auto *rl = new QVBoxLayout(ruleW);
            rl->setContentsMargins(0, 0, 0, 0);
            rl->setSpacing(4);
            for (const QJsonValue &rv : rules) {
                QJsonObject r = rv.toObject();
                const QString lvl = r["level"].toString();
                QString borderColor = lvl == "error" ? "#d03050" : (lvl == "warning" ? "#f0a020" : "#2080f0");
                QString bgColor     = lvl == "error" ? "rgba(208,48,80,0.04)" : (lvl == "warning" ? "rgba(240,160,32,0.04)" : "rgba(32,128,240,0.04)");
                auto *row = new QWidget;
                row->setStyleSheet(QStringLiteral("border-left:3px solid %1;background:%2;border-radius:4px;padding:2px 0;").arg(borderColor, bgColor));
                auto *rowL = new QVBoxLayout(row);
                rowL->setContentsMargins(8, 4, 8, 4);
                const QString name = r.contains("title") ? r["title"].toString() : r["name"].toString();
                const QString msg  = r.contains("message") ? r["message"].toString() : r["content"].toString();
                if (!name.isEmpty()) {
                    auto *nl = new QLabel(name);
                    nl->setStyleSheet("font-size:12px;font-weight:500;");
                    rowL->addWidget(nl);
                }
                if (!msg.isEmpty()) {
                    auto *ml = new QLabel(msg);
                    ml->setStyleSheet("font-size:12px;color:#666;");
                    ml->setWordWrap(true);
                    rowL->addWidget(ml);
                }
                rl->addWidget(row);
            }
            addSection(QStringLiteral("规则触发"), ruleW);
        }
    }

    const QString errMsg = detail["error_message"].toString();
    if (!errMsg.isEmpty()) {
        auto *el = new QLabel(errMsg);
        el->setStyleSheet("font-size:13px;color:#d03050;background:rgba(208,48,80,0.06);border-radius:6px;padding:8px;");
        el->setWordWrap(true);
        lay->addWidget(el);
    }

    lay->addStretch();
}

void HistoryWindow::clearDetail() {
    m_detTitle->clear();
    QLayout *old = m_detBody->layout();
    delete old;
    auto *lay = new QVBoxLayout(m_detBody);
    lay->setContentsMargins(0, 0, 0, 0);
    auto *hint = new QLabel(QStringLiteral("← 点击左侧条目查看详情"));
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("font-size:13px;color:#bbb;");
    lay->addStretch();
    lay->addWidget(hint);
    lay->addStretch();
}

void HistoryWindow::onClearClicked() {
    Application::instance()->db()->clearHistory();
    loadHistory();
}

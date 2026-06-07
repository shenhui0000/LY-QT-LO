#include "MainPanel.h"
#include "ChatView.h"
#include "DevLoginDialog.h"
#include "DiagnosisView.h"
#include "HistoryWindow.h"
#include "SettingsDialog.h"
#include "TemplateEditorWindow.h"
#include "TemplateListWindow.h"
#include "WindowPickerWindow.h"
#include "app/Application.h"
#include "app/SettingsManager.h"
#include "ui/LyStyle.h"
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <algorithm>

using namespace LyStyle;

MainPanel::MainPanel(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(QStringLiteral("灵医助手"));
    setFixedSize(kMainPanelWidth, kMainPanelHeight);
    buildUi();
    setStatusIndicator(QStringLiteral("待命"),
                       QStringLiteral("等待本次识别结果"),
                       QStringLiteral("#9fb6cf"));
}

void MainPanel::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(windowGradient(rect()));
    painter.drawRoundedRect(rect(), kWorkspaceRadius, kWorkspaceRadius);
}

void MainPanel::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_header = new QWidget;
    m_header->setFixedHeight(72);
    m_header->setStyleSheet(QStringLiteral("background:%1;").arg(kWindowSurfaceStrong));

    auto *headerLayout = new QHBoxLayout(m_header);
    headerLayout->setContentsMargins(16, 10, 16, 8);
    headerLayout->setSpacing(12);

    auto *brandGroup = new QWidget;
    auto *brandLayout = new QHBoxLayout(brandGroup);
    brandLayout->setContentsMargins(0, 0, 0, 0);
    brandLayout->setSpacing(12);

    auto *brandMark = new QLabel;
    brandMark->setFixedHeight(40);
    brandMark->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    QPixmap wordmark(QStringLiteral(":/icons/wordmark.png"));
    if (!wordmark.isNull()) {
        brandMark->setPixmap(wordmark.scaledToHeight(34, Qt::SmoothTransformation));
    } else {
        brandMark->setText(QStringLiteral("灵医"));
        brandMark->setStyleSheet(QStringLiteral(
            "color:#ffffff;font-size:28px;font-weight:800;"));
    }
    brandLayout->addWidget(brandMark, 0, Qt::AlignTop);

    auto *brandMeta = new QWidget;
    auto *metaLayout = new QVBoxLayout(brandMeta);
    metaLayout->setContentsMargins(0, 0, 0, 0);
    metaLayout->setSpacing(6);

    auto *statusLine = new QWidget;
    auto *statusLayout = new QHBoxLayout(statusLine);
    statusLayout->setContentsMargins(0, 0, 0, 0);
    statusLayout->setSpacing(8);

    m_statusDot = new QLabel;
    m_statusDot->setFixedSize(10, 10);
    m_statusDot->setStyleSheet(QStringLiteral("background:#9fb6cf;border-radius:5px;"));
    statusLayout->addWidget(m_statusDot, 0, Qt::AlignVCenter);

    m_statusLabel = new QLabel(QStringLiteral("待命"));
    m_statusLabel->setStyleSheet(QStringLiteral(
        "color:%1;font-size:13px;font-weight:700;").arg(kTextTitle));
    statusLayout->addWidget(m_statusLabel, 0, Qt::AlignVCenter);

    m_templatePill = new QLabel;
    m_templatePill->hide();
    m_templatePill->setStyleSheet(QStringLiteral(
        "padding:2px 10px;border:1px solid rgba(176,198,224,0.42);"
        "border-radius:999px;background:rgba(255,255,255,0.54);"
        "color:%1;font-size:11px;font-weight:600;").arg(kTextSecondary));
    statusLayout->addWidget(m_templatePill, 0, Qt::AlignVCenter);
    statusLayout->addStretch();
    metaLayout->addWidget(statusLine);

    m_headline = new QLabel(QStringLiteral("等待本次识别结果"));
    m_headline->setStyleSheet(QStringLiteral(
        "color:%1;font-size:11px;").arg(kTextMuted));
    metaLayout->addWidget(m_headline);

    brandLayout->addWidget(brandMeta, 1);
    headerLayout->addWidget(brandGroup, 1);

    auto *collapseButton = new QPushButton(QStringLiteral("收起"));
    collapseButton->setFixedSize(64, 34);
    collapseButton->setStyleSheet(QStringLiteral(R"(
        QPushButton {
            border:1px solid %1;
            border-radius:16px;
            background:rgba(255,255,255,0.78);
            color:%2;
            font-size:12px;
            font-weight:700;
        }
        QPushButton:hover { background:rgba(248,251,255,0.96); }
    )").arg(kBorderSoft, kTextPrimary));
    connect(collapseButton, &QPushButton::clicked, this, &MainPanel::toggleVisible);
    headerLayout->addWidget(collapseButton, 0, Qt::AlignTop);

    root->addWidget(m_header);

    auto *body = new QWidget;
    body->setStyleSheet(QStringLiteral("background:%1;").arg(kPanelSurface));
    auto *bodyLayout = new QHBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(0);

    auto *stage = new QWidget;
    auto *stageLayout = new QVBoxLayout(stage);
    stageLayout->setContentsMargins(10, 8, 10, 8);
    stageLayout->setSpacing(0);

    m_stack = new QStackedWidget;
    m_chat = new ChatView;
    m_diag = new DiagnosisView;
    m_stack->addWidget(m_chat);
    m_stack->addWidget(m_diag);
    m_stack->setCurrentIndex(AssistantTab);
    stageLayout->addWidget(m_stack, 1);

    bodyLayout->addWidget(stage, 1);

    m_sideRail = new QWidget;
    m_sideRail->setFixedWidth(kRailWidth);
    m_sideRail->setStyleSheet(QStringLiteral(
        "background:%1;border-left:1px solid %2;").arg(kSidebarSurface, kBorderSoft));

    auto *railLayout = new QVBoxLayout(m_sideRail);
    railLayout->setContentsMargins(8, 14, 8, 12);
    railLayout->setSpacing(10);

    auto makeRailButton = [this](const QString &text, bool active) {
        auto *button = new QPushButton(text);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumHeight(80);
        button->setStyleSheet(railButtonStyle(active));
        m_railButtons.push_back(button);
        return button;
    };

    auto *assistantButton = makeRailButton(QStringLiteral("小灵\n助手"), true);
    auto *diagnosisButton = makeRailButton(QStringLiteral("临床\n洞察"), false);

    connect(assistantButton, &QPushButton::clicked, this, [this] { switchTab(AssistantTab); });
    connect(diagnosisButton, &QPushButton::clicked, this, [this] { switchTab(DiagnosisTab); });

    railLayout->addWidget(assistantButton);
    railLayout->addWidget(diagnosisButton);
    railLayout->addStretch();

    auto smallBtnStyle = QStringLiteral(R"(
        QPushButton {
            border:1px solid %1;
            border-radius:12px;
            background:rgba(255,255,255,0.82);
            color:%2;
            font-size:11px;
            font-weight:600;
            padding:6px 4px;
        }
        QPushButton:hover { background:rgba(80,103,235,0.10); color:%3; border-color:%3; }
    )").arg(kBorderSoft, kTextPrimary, kAccent);

    auto *historyButton = new QPushButton(QStringLiteral("历史"));
    historyButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    historyButton->setMinimumHeight(40);
    historyButton->setStyleSheet(smallBtnStyle);
    connect(historyButton, &QPushButton::clicked, this, &MainPanel::openHistory);
    railLayout->addWidget(historyButton);

    auto *templatesButton = new QPushButton(QStringLiteral("模板"));
    templatesButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    templatesButton->setMinimumHeight(40);
    templatesButton->setStyleSheet(smallBtnStyle);
    connect(templatesButton, &QPushButton::clicked, this, &MainPanel::openTemplates);
    railLayout->addWidget(templatesButton);

    auto *devButton = new QPushButton(QStringLiteral("开发"));
    devButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    devButton->setMinimumHeight(40);
    devButton->setStyleSheet(smallBtnStyle);
    connect(devButton, &QPushButton::clicked, this, &MainPanel::openDevTools);
    railLayout->addWidget(devButton);

    auto *settingsButton = new QPushButton(QStringLiteral("设置"));
    settingsButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    settingsButton->setMinimumHeight(52);
    settingsButton->setStyleSheet(QStringLiteral(R"(
        QPushButton {
            border:1px solid %1;
            border-radius:16px;
            background:rgba(255,255,255,0.82);
            color:%2;
            font-size:12px;
            font-weight:700;
            padding:10px 8px;
        }
        QPushButton:hover { background:rgba(80,103,235,0.10); color:%3; border-color:%3; }
    )").arg(kBorderSoft, kTextPrimary, kAccent));
    connect(settingsButton, &QPushButton::clicked, this, &MainPanel::openSettings);
    railLayout->addWidget(settingsButton);

    bodyLayout->addWidget(m_sideRail);
    root->addWidget(body, 1);
}

void MainPanel::switchTab(int index) {
    m_currentTab = index;
    if (index == DiagnosisTab) {
        m_stack->setCurrentIndex(DiagnosisTab);
    } else {
        m_stack->setCurrentIndex(AssistantTab);
    }
    updateRailStyles();
}

void MainPanel::updateRailStyles() {
    for (int i = 0; i < m_railButtons.size(); ++i) {
        const bool active = (i == m_currentTab);
        m_railButtons[i]->setStyleSheet(railButtonStyle(active));
    }
}

QString MainPanel::railButtonStyle(bool active) const {
    if (active) {
        return QStringLiteral(R"(
            QPushButton {
                border:1px solid rgba(255,255,255,0.26);
                border-radius:18px;
                background:%1;
                color:#ffffff;
                font-size:12px;
                font-weight:700;
                padding:10px 8px;
            }
        )").arg(kAccentGradient);
    }

    return QStringLiteral(R"(
        QPushButton {
            border:1px solid %1;
            border-radius:18px;
            background:rgba(255,255,255,0.82);
            color:%2;
            font-size:12px;
            font-weight:700;
            padding:10px 8px;
        }
        QPushButton:hover {
            background:rgba(80,103,235,0.10);
            color:%3;
            border-color:%3;
        }
    )").arg(kBorderSoft, kTextPrimary, kAccent);
}

void MainPanel::setStatusIndicator(const QString &statusText,
                                   const QString &headlineText,
                                   const QString &dotColor) {
    m_statusLabel->setText(statusText);
    m_headline->setText(headlineText);
    m_statusDot->setStyleSheet(QStringLiteral(
        "background:%1;border-radius:5px;").arg(dotColor));
}

void MainPanel::toggleVisible() {
    setVisible(!isVisible());
}

void MainPanel::showDiagnosis(const QJsonObject &aiResult, const QJsonObject &extracted) {
    Q_UNUSED(extracted);
    show();
    raise();
    switchTab(DiagnosisTab);
    m_diag->showResult(aiResult, extracted);

    const auto messages = aiResult.value(QStringLiteral("messages")).toArray();
    const bool hasWarnings = std::any_of(messages.begin(), messages.end(), [](const QJsonValue &value) {
        const auto level = value.toObject().value(QStringLiteral("level")).toString();
        return level == QStringLiteral("warning") || level == QStringLiteral("error");
    });

    QString headline = aiResult.value(QStringLiteral("summary")).toString();
    if (headline.isEmpty()) headline = aiResult.value(QStringLiteral("raw_text")).toString();
    if (headline.isEmpty() && !messages.isEmpty()) {
        headline = messages.first().toObject().value(QStringLiteral("message")).toString();
    }
    if (headline.isEmpty()) headline = QStringLiteral("已生成本次识别结果");

    setStatusIndicator(hasWarnings ? QStringLiteral("需关注") : QStringLiteral("已识别"),
                       headline.left(40),
                       hasWarnings ? QStringLiteral("#cf4b73") : QStringLiteral("#26b36d"));
}

void MainPanel::showBusy(bool busy) {
    if (busy) {
        switchTab(DiagnosisTab);
        m_diag->showBusy();
        setStatusIndicator(QStringLiteral("分析中"),
                           QStringLiteral("正在分析当前界面"),
                           QStringLiteral("#3951e3"));
        return;
    }

    m_diag->showEmpty();
    setStatusIndicator(QStringLiteral("待命"),
                       QStringLiteral("等待本次识别结果"),
                       QStringLiteral("#9fb6cf"));
}

void MainPanel::onAnalysisCompleted(const QJsonObject &aiResult, const QJsonObject &extracted) {
    showDiagnosis(aiResult, extracted);
}

void MainPanel::closeEvent(QCloseEvent *event) {
    hide();
    event->ignore();
}

void MainPanel::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        hide();
        return;
    }
    QWidget::keyPressEvent(event);
}

void MainPanel::openHistory() {
    if (!m_historyWin) m_historyWin = new HistoryWindow(this);
    m_historyWin->show();
    m_historyWin->raise();
    m_historyWin->activateWindow();
}

void MainPanel::openTemplates() {
    if (!m_devMode) { openDevTools(); return; }
    if (!m_templateList) {
        m_templateList = new TemplateListWindow(this);
        connect(m_templateList, &TemplateListWindow::openEditor, this, [this](const QString &id) {
            if (!m_templateEd) m_templateEd = new TemplateEditorWindow({}, this);
            m_templateEd->loadTemplate(id);
            m_templateEd->show();
            m_templateEd->raise();
        });
        connect(m_templateList, &TemplateListWindow::openWindowPicker, this, [this] {
            if (!m_pickerWin) {
                m_pickerWin = new WindowPickerWindow(this);
                connect(m_pickerWin, &WindowPickerWindow::windowSelected,
                        this, [this](const QJsonObject &info) {
                    if (!m_templateEd) m_templateEd = new TemplateEditorWindow({}, this);
                    // Pre-fill template with window info
                    QJsonObject t;
                    t["name"]        = info["process_name"].toString();
                    t["system_type"] = QStringLiteral("HIS");
                    t["vendor"]      = QString();
                    t["version"]     = QStringLiteral("1.0.0");
                    t["is_enabled"]  = true;
                    QJsonObject ai;
                    ai["scene"]  = info["window_title"].toString().left(30);
                    t["ai_context"] = ai;
                    m_templateEd->populateFromJson(t);
                    m_templateEd->show();
                    m_templateEd->raise();
                });
            }
            m_pickerWin->show();
            m_pickerWin->raise();
        });
    }
    m_templateList->show();
    m_templateList->raise();
    m_templateList->activateWindow();
}

void MainPanel::openSettings() {
    auto *dialog = new SettingsDialog(Application::instance()->settings(), this);
    connect(dialog, &SettingsDialog::aiConfigChanged, this, &MainPanel::settingsRequested);
    dialog->exec();
}

void MainPanel::openDevTools() {
    if (m_devMode) { openTemplates(); return; }
    auto *dlg = new DevLoginDialog(this);
    if (dlg->exec() == QDialog::Accepted) {
        m_devMode = true;
        openTemplates();
    }
}

#include "WindowPickerWindow.h"
#include "ui/LyStyle.h"
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
struct WinEnumCtx { QJsonArray *arr; };
static BOOL CALLBACK enumWinProc(HWND hwnd, LPARAM lp) {
    if (!IsWindowVisible(hwnd)) return TRUE;
    wchar_t title[256] = {}, cls[256] = {};
    GetWindowTextW(hwnd, title, 256);
    GetClassNameW(hwnd, cls, 256);
    if (wcslen(title) == 0) return TRUE;
    DWORD pid = 0; GetWindowThreadProcessId(hwnd, &pid);
    wchar_t proc[MAX_PATH] = {};
    HANDLE ph = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (ph) { GetProcessImageFileNameW(ph, proc, MAX_PATH); CloseHandle(ph); }
    QString pname = QString::fromWCharArray(proc);
    pname = pname.section('\\', -1);
    auto *arr = reinterpret_cast<WinEnumCtx*>(lp)->arr;
    arr->append(QJsonObject{
        {"process_name", pname},
        {"window_title", QString::fromWCharArray(title)},
        {"window_class",  QString::fromWCharArray(cls)},
    });
    return TRUE;
}
#endif

using namespace LyStyle;

WindowPickerWindow::WindowPickerWindow(QWidget *parent) : QWidget(parent) {
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowTitle(QStringLiteral("窗口识别器"));
    setFixedSize(640, 500);
    buildUi();
}

void WindowPickerWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffffff"));
    p.drawRoundedRect(rect(), kWorkspaceRadius, kWorkspaceRadius);
}

void WindowPickerWindow::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    loadWindows();
}

void WindowPickerWindow::buildUi() {
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Header
    auto *header = new QWidget;
    header->setFixedHeight(52);
    header->setStyleSheet("background:#f8fafc;border-bottom:1px solid rgba(148,163,184,0.14);");
    auto *hLay = new QHBoxLayout(header);
    hLay->setContentsMargins(18, 0, 12, 0);
    auto *title = new QLabel(QStringLiteral("窗口识别器"));
    title->setStyleSheet("font-size:18px;font-weight:700;color:#0f172a;");
    hLay->addWidget(title);
    hLay->addStretch();
    auto *refreshBtn = new QPushButton(QStringLiteral("刷新"));
    refreshBtn->setStyleSheet(
        "QPushButton{height:30px;padding:0 14px;border-radius:8px;font-size:13px;"
        "border:1px solid rgba(148,163,184,0.2);background:#fff;color:#334155;}"
        "QPushButton:hover{background:#f1f5f9;}");
    connect(refreshBtn, &QPushButton::clicked, this, &WindowPickerWindow::onRefresh);
    hLay->addWidget(refreshBtn);
    auto *closeBtn = new QPushButton(QStringLiteral("✕"));
    closeBtn->setFixedSize(28, 28);
    closeBtn->setStyleSheet(
        "QPushButton{border:none;background:transparent;font-size:13px;color:#64748b;border-radius:6px;}"
        "QPushButton:hover{background:rgba(0,0,0,0.07);}");
    connect(closeBtn, &QPushButton::clicked, this, &QWidget::hide);
    hLay->addWidget(closeBtn);
    root->addWidget(header);

    // Body: list | detail
    auto *body = new QWidget;
    body->setStyleSheet("background:#f8fafc;");
    auto *bLay = new QHBoxLayout(body);
    bLay->setContentsMargins(0, 0, 0, 0);
    bLay->setSpacing(0);

    // Left list
    m_list = new QListWidget;
    m_list->setFixedWidth(260);
    m_list->setStyleSheet(R"(
        QListWidget{border:none;border-right:1px solid rgba(148,163,184,0.14);background:#fff;outline:none;}
        QListWidget::item{padding:10px 14px;border-bottom:1px solid rgba(0,0,0,0.04);font-size:13px;}
        QListWidget::item:selected{background:rgba(37,99,235,0.08);color:#1d4ed8;}
        QListWidget::item:hover:!selected{background:rgba(0,0,0,0.03);}
    )");
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        auto *item = m_list->item(row);
        if (!item) { m_selected = {}; return; }
        m_selected = item->data(Qt::UserRole).toJsonObject();
        m_processLbl->setText(m_selected["process_name"].toString());
        m_titleLbl->setText(m_selected["window_title"].toString());
        m_classLbl->setText(m_selected["window_class"].toString());
    });
    bLay->addWidget(m_list);

    // Right detail
    auto *detail = new QWidget;
    detail->setStyleSheet("background:#fff;");
    auto *dLay = new QVBoxLayout(detail);
    dLay->setContentsMargins(20, 16, 20, 20);
    dLay->setSpacing(12);
    auto *dTitle = new QLabel(QStringLiteral("窗口信息"));
    dTitle->setStyleSheet("font-size:14px;font-weight:600;color:#0f172a;");
    dLay->addWidget(dTitle);

    auto addRow = [&](const QString &label, QLabel *&val) {
        auto *row = new QWidget;
        auto *rl  = new QVBoxLayout(row);
        rl->setContentsMargins(0, 0, 0, 0);
        rl->setSpacing(2);
        auto *lbl = new QLabel(label);
        lbl->setStyleSheet("font-size:11px;color:#94a3b8;font-weight:600;");
        rl->addWidget(lbl);
        val = new QLabel;
        val->setStyleSheet("font-size:13px;color:#334155;word-break:break-all;");
        val->setWordWrap(true);
        rl->addWidget(val);
        dLay->addWidget(row);
    };
    addRow(QStringLiteral("进程名"),   m_processLbl);
    addRow(QStringLiteral("窗口标题"), m_titleLbl);
    addRow(QStringLiteral("窗口类名"), m_classLbl);
    dLay->addStretch();

    auto *selectBtn = new QPushButton(QStringLiteral("使用此窗口创建模板"));
    selectBtn->setStyleSheet(
        "QPushButton{height:36px;border-radius:10px;font-size:13px;font-weight:700;"
        "border:none;background:#2563eb;color:#fff;}"
        "QPushButton:hover{background:#1d4ed8;}"
        "QPushButton:disabled{background:#94a3b8;}");
    connect(selectBtn, &QPushButton::clicked, this, &WindowPickerWindow::onSelectClicked);
    dLay->addWidget(selectBtn);
    bLay->addWidget(detail, 1);

    root->addWidget(body, 1);
}

void WindowPickerWindow::loadWindows() {
    m_list->clear();
    m_selected = {};
    if (m_processLbl) m_processLbl->clear();
    if (m_titleLbl)   m_titleLbl->clear();
    if (m_classLbl)   m_classLbl->clear();

    QJsonArray windows;
#ifdef Q_OS_WIN
    WinEnumCtx ctx{&windows};
    EnumWindows(enumWinProc, reinterpret_cast<LPARAM>(&ctx));
#else
    // macOS/Linux: placeholder — show a hint entry
    windows.append(QJsonObject{
        {"process_name", "N/A"},
        {"window_title", "（窗口枚举仅在 Windows 上可用）"},
        {"window_class",  ""},
    });
#endif

    for (const QJsonValue &v : windows) {
        const QJsonObject w = v.toObject();
        auto *item = new QListWidgetItem(w["window_title"].toString());
        item->setData(Qt::UserRole, w);
        m_list->addItem(item);
    }
    if (m_list->count() > 0) m_list->setCurrentRow(0);
}

void WindowPickerWindow::onRefresh() { loadWindows(); }

void WindowPickerWindow::onSelectClicked() {
    if (m_selected.isEmpty()) return;
    emit windowSelected(m_selected);
    hide();
}

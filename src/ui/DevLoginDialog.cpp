#include "DevLoginDialog.h"
#include "app/Application.h"
#include "app/SettingsManager.h"
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

DevLoginDialog::DevLoginDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle(QStringLiteral("开发者模式"));
    setFixedSize(320, 200);
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setStyleSheet(QStringLiteral(
        "QDialog{background:#fff;border-radius:12px;border:1px solid rgba(0,0,0,0.08);}"));

    auto *lay = new QVBoxLayout(this);
    lay->setContentsMargins(32, 28, 32, 28);
    lay->setSpacing(10);
    lay->setAlignment(Qt::AlignCenter);

    auto *title = new QLabel(QStringLiteral("开发者模式"));
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:16px;font-weight:600;");
    lay->addWidget(title);

    auto *hint = new QLabel(QStringLiteral("请输入开发者密码"));
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("font-size:12px;color:#999;");
    lay->addWidget(hint);

    m_pwdEdit = new QLineEdit;
    m_pwdEdit->setEchoMode(QLineEdit::Password);
    m_pwdEdit->setPlaceholderText(QStringLiteral("输入密码..."));
    m_pwdEdit->setAlignment(Qt::AlignCenter);
    m_pwdEdit->setStyleSheet(QStringLiteral(R"(
        QLineEdit{border:1px solid rgba(0,0,0,0.12);border-radius:6px;
                  padding:8px 12px;font-size:14px;}
        QLineEdit:focus{border-color:#18a058;}
    )"));
    connect(m_pwdEdit, &QLineEdit::returnPressed, this, &DevLoginDialog::onVerify);
    lay->addWidget(m_pwdEdit);

    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    auto *cancel = new QPushButton(QStringLiteral("取消"));
    cancel->setStyleSheet("QPushButton{background:rgba(0,0,0,0.05);color:#666;"
                          "border:none;border-radius:6px;padding:6px 20px;font-size:13px;}"
                          "QPushButton:hover{background:rgba(0,0,0,0.09);}");
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    auto *confirm = new QPushButton(QStringLiteral("验证"));
    confirm->setStyleSheet("QPushButton{background:#18a058;color:#fff;"
                           "border:none;border-radius:6px;padding:6px 20px;font-size:13px;}"
                           "QPushButton:hover{background:#15894d;}");
    connect(confirm, &QPushButton::clicked, this, &DevLoginDialog::onVerify);
    btnRow->addWidget(cancel);
    btnRow->addWidget(confirm);
    lay->addLayout(btnRow);

    m_errLbl = new QLabel;
    m_errLbl->setAlignment(Qt::AlignCenter);
    m_errLbl->setStyleSheet("font-size:12px;color:#d03050;");
    m_errLbl->hide();
    lay->addWidget(m_errLbl);
}

void DevLoginDialog::onVerify() {
    const QString pwd = m_pwdEdit->text();
    if (Application::instance()->settings()->verifyDevPassword(pwd)) {
        accept();
    } else {
        m_errLbl->setText(QStringLiteral("密码错误"));
        m_errLbl->show();
        m_pwdEdit->clear();
    }
}

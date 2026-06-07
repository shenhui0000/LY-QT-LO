#pragma once
#include <QDialog>
#include <QLabel>

class QLineEdit;

class DevLoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit DevLoginDialog(QWidget *parent = nullptr);

private slots:
    void onVerify();

private:
    QLineEdit *m_pwdEdit = nullptr;
    QLabel    *m_errLbl  = nullptr;
};

#pragma once
#include <QWidget>
#include <QScrollArea>
#include <QJsonObject>

class DiagnosisView : public QWidget {
    Q_OBJECT
public:
    explicit DiagnosisView(QWidget *parent = nullptr);

    void showResult(const QJsonObject &aiResult, const QJsonObject &extracted);
    void showBusy();
    void showEmpty();
    void showError(const QString &msg);

signals:
    void manualTriggerRequested();

private:
    void buildUi();
    void clearCards();
    void addCard(const QString &title, const QString &body,
                 const QString &level, const QString &color);
    void showPlaceholder(const QString &title, const QString &body, const QString &accentColor);

    QScrollArea *m_scroll    = nullptr;
    QWidget     *m_container = nullptr;
};

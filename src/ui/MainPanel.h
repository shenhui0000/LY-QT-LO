#pragma once
#include <QWidget>
#include <QStackedWidget>
#include <QJsonObject>
#include <QVector>

class ChatView;
class DiagnosisView;
class HistoryWindow;
class TemplateListWindow;
class TemplateEditorWindow;
class WindowPickerWindow;
class DevLoginDialog;
class QPushButton;
class QLabel;

class MainPanel : public QWidget {
    Q_OBJECT
public:
    explicit MainPanel(QWidget *parent = nullptr);

    void toggleVisible();
    void showDiagnosis(const QJsonObject &aiResult, const QJsonObject &extracted);
    void showBusy(bool busy);

public slots:
    void onAnalysisCompleted(const QJsonObject &aiResult, const QJsonObject &extracted);

signals:
    void manualTriggerRequested();
    void settingsRequested();

protected:
    void paintEvent(QPaintEvent *) override;
    void closeEvent(QCloseEvent *) override;
    void keyPressEvent(QKeyEvent *) override;

private:
    enum TabIndex { AssistantTab = 0, DiagnosisTab = 1 };

    void buildUi();
    void switchTab(int index);
    void updateRailStyles();
    QString railButtonStyle(bool active) const;
    void setStatusIndicator(const QString &statusText,
                            const QString &headlineText,
                            const QString &dotColor);
    void openHistory();
    void openTemplates();
    void openSettings();
    void openDevTools();

    QWidget        *m_header       = nullptr;
    QLabel         *m_statusDot    = nullptr;
    QLabel         *m_statusLabel  = nullptr;
    QLabel         *m_headline     = nullptr;
    QLabel         *m_templatePill = nullptr;
    QStackedWidget *m_stack        = nullptr;
    ChatView       *m_chat         = nullptr;
    DiagnosisView  *m_diag         = nullptr;
    QWidget        *m_sideRail     = nullptr;
    QVector<QPushButton *> m_railButtons;
    int m_currentTab = AssistantTab;

    // Lazy-created sub-windows
    HistoryWindow        *m_historyWin  = nullptr;
    TemplateListWindow   *m_templateList= nullptr;
    TemplateEditorWindow *m_templateEd  = nullptr;
    WindowPickerWindow   *m_pickerWin   = nullptr;
    bool m_devMode = false;
};

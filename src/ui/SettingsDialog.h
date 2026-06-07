#pragma once
#include <QDialog>
#include "app/SettingsManager.h"

class QTabWidget;
class QLineEdit;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QTextEdit;
class QListWidget;
class QStackedWidget;
class QLabel;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(SettingsManager *settings, QWidget *parent = nullptr);

signals:
    void aiConfigChanged();

private slots:
    void onSaveSystem();
    void onAddAssistant();
    void onDeleteAssistant();
    void onAssistantSelected(int index);
    void onTestConnection();

private:
    void buildUi();
    void buildSystemTab(QWidget *tab);
    void buildFeaturesTab(QWidget *tab);
    void loadValues();
    void loadAssistants();
    void saveCurrentAssistant();

    SettingsManager *m_settings;

    // System tab – AI
    QLineEdit  *m_apiUrl      = nullptr;
    QLineEdit  *m_apiKey      = nullptr;
    QLineEdit  *m_modelName   = nullptr;
    QComboBox  *m_aiMode      = nullptr;
    QCheckBox  *m_multimodal  = nullptr;
    QSpinBox   *m_maxTokens   = nullptr;
    QSpinBox   *m_timeoutSecs = nullptr;
    QLabel     *m_testResult  = nullptr;

    // System tab – Recognition
    QSpinBox   *m_idleMs      = nullptr;
    QComboBox  *m_captureMode = nullptr;
    QCheckBox  *m_showUnrecognized = nullptr;
    QSpinBox   *m_retentionDays   = nullptr;
    QComboBox  *m_miniBubble  = nullptr;

    // Features tab – Assistants
    QListWidget   *m_assistantList  = nullptr;
    QLineEdit     *m_aName          = nullptr;
    QCheckBox     *m_aEnabled       = nullptr;
    QTextEdit     *m_aSystemPrompt  = nullptr;
    QTextEdit     *m_aRolePrompt    = nullptr;
    QTextEdit     *m_aConstraint    = nullptr;
    QStackedWidget*m_featureStack   = nullptr;

    // current editing assistant id
    QString m_currentAssistantId;
};

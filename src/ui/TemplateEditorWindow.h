#pragma once
#include <QWidget>
#include <QJsonObject>

class QTabWidget;
class QLineEdit;
class QTextEdit;
class QCheckBox;
class QComboBox;
class QListWidget;
class QLabel;

class TemplateEditorWindow : public QWidget {
    Q_OBJECT
public:
    explicit TemplateEditorWindow(const QString &templateId = {}, QWidget *parent = nullptr);
    void loadTemplate(const QString &id);
    void populateFromJson(const QJsonObject &tmpl);

signals:
    void saved();

protected:
    void paintEvent(QPaintEvent *) override;

private slots:
    void onSave();

private:
    void buildUi();
    QJsonObject collectToJson() const;

    QString       m_templateId;
    QLineEdit    *m_name       = nullptr;
    QLineEdit    *m_vendor     = nullptr;
    QComboBox    *m_systemType = nullptr;
    QLineEdit    *m_version    = nullptr;
    QCheckBox    *m_enabled    = nullptr;
    QTextEdit    *m_systemPrompt = nullptr;
    QLineEdit    *m_scene      = nullptr;
    QTextEdit    *m_outputSchema = nullptr;
    QTabWidget   *m_tabs       = nullptr;
};

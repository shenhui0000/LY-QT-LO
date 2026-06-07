#pragma once
#include <QWidget>
#include <QJsonArray>
#include <QJsonObject>

#include <QVBoxLayout>
class QLineEdit;
class QComboBox;
class QListWidget;
class QListWidgetItem;

class TemplateListWindow : public QWidget {
    Q_OBJECT
public:
    explicit TemplateListWindow(QWidget *parent = nullptr);
    void setDevMode(bool dev) { m_devMode = dev; }

signals:
    void openEditor(const QString &templateId);
    void openWindowPicker();

protected:
    void paintEvent(QPaintEvent *) override;

private slots:
    void onSearch();
    void onCreateClicked();
    void onImportFile();
    void onDeleteItem(const QString &id, const QString &name);

private:
    void buildUi();
    void loadTemplates();
    void addTemplateCard(const QJsonObject &tmpl);

    QLineEdit   *m_search     = nullptr;
    QComboBox   *m_typeFilter = nullptr;
    QWidget     *m_listBody   = nullptr;
    QVBoxLayout *m_listLay    = nullptr;
    QWidget     *m_importModal= nullptr;
    bool         m_devMode    = false;
};

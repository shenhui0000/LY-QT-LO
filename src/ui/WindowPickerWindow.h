#pragma once
#include <QWidget>
#include <QJsonObject>

class QListWidget;
class QLabel;
class QLineEdit;

// 对应 LY-Tauri WindowPicker.vue — 开发者工具：列出当前前台窗口，采集进程名/类名/标题
class WindowPickerWindow : public QWidget {
    Q_OBJECT
public:
    explicit WindowPickerWindow(QWidget *parent = nullptr);

signals:
    void windowSelected(const QJsonObject &info); // {process_name, window_title, window_class}

protected:
    void paintEvent(QPaintEvent *) override;
    void showEvent(QShowEvent *) override;

private slots:
    void onRefresh();
    void onSelectClicked();

private:
    void buildUi();
    void loadWindows();

    QListWidget *m_list      = nullptr;
    QLabel      *m_processLbl= nullptr;
    QLabel      *m_titleLbl  = nullptr;
    QLabel      *m_classLbl  = nullptr;
    QJsonObject  m_selected;
};

#pragma once
#include <QWidget>
#include <QJsonArray>
#include <QJsonObject>

class QListWidget;
class QListWidgetItem;
class QLabel;
class QScrollArea;
class QPushButton;
class QSplitter;

class HistoryWindow : public QWidget {
    Q_OBJECT
public:
    explicit HistoryWindow(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *) override;

private slots:
    void onItemClicked(QListWidgetItem *item);
    void onClearClicked();

private:
    void buildUi();
    void loadHistory();
    void showDetail(const QJsonObject &detail);
    void clearDetail();

    QListWidget  *m_list     = nullptr;
    QWidget      *m_detail   = nullptr;
    QLabel       *m_detTitle = nullptr;
    QWidget      *m_detBody  = nullptr;
    QPushButton  *m_clearBtn = nullptr;
    QJsonArray    m_items;
};

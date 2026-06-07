#include "app/Application.h"
#include <QSystemTrayIcon>
#include <QMenu>

int main(int argc, char *argv[]) {
    // 高 DPI 适配（高分屏自动缩放）
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    QGuiApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif

    Application app(argc, argv);

    // 系统托盘图标（可右键退出）
    QSystemTrayIcon tray(QIcon(":/icons/app.png"), &app);
    QMenu menu;
    menu.addAction("退出", &app, &QCoreApplication::quit);
    tray.setContextMenu(&menu);
    tray.setToolTip("灵医助手");
    tray.show();

    return app.exec();
}

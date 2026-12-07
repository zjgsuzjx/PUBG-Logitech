#include "mainwindow.h"
#include "appfiles.h"

#include <QApplication>
#include <QFile>
#include <QLockFile>
#include <QMessageBox>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("PUBG Logitech"));
    app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    QFile theme(QStringLiteral(":/theme.qss"));
    if (theme.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(theme.readAll()));

    QLockFile lock(AppFiles::temporary(QStringLiteral("pubg-logitech.lock")));
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        QMessageBox::warning(nullptr, app.applicationName(),
            lock.error() == QLockFile::LockFailedError
                ? QObject::tr("已有一个实例在运行，请从系统托盘打开。")
                : QObject::tr("无法在临时目录创建运行锁。"));
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}

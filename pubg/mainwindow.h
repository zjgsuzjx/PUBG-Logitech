#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QBoxLayout;
class QFrame;
class QLabel;
class QScreen;
class QSystemTrayIcon;
class QVBoxLayout;

class MainWindow : public QMainWindow
{
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void watchScreen(QScreen *screen);
    void fitToWorkArea(const QRect &workArea);
    void updateLayout();
    void restoreWindow();

    QBoxLayout *shellLayout;
    QBoxLayout *navigation;
    QVBoxLayout *mainLayout;
    QFrame *sidebar;
    QLabel *brand;
    QLabel *pageTitle;
    QMetaObject::Connection workAreaConnection;
    QSystemTrayIcon *tray = nullptr;
};

#endif

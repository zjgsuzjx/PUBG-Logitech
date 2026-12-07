#include "mainwindow.h"

#include "macroconfigview.h"
#include "recognizeview.h"
#include "weaponconfigview.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCursor>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLibrary>
#include <QMenu>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <QSystemTrayIcon>
#include <QVBoxLayout>
#include <QWindow>
#include <windows.h>

namespace {
const QSize minimumWindowSize(390, 250);
const QSize startupMargin(32, 48);
constexpr int sidebarWidth = 150;

QScreen *startupScreen()
{
    const auto cursor = QCursor::pos();
    for (auto *screen : QGuiApplication::screens()) {
        if (screen->geometry().contains(cursor))
            return screen;
    }
    return QGuiApplication::primaryScreen();
}

class ScrollPage : public QScrollArea
{
public:
    ScrollPage(QWidget *page, const char *layoutName, int breakpoint)
        : responsive(page->findChild<QBoxLayout *>(layoutName)), breakpoint(breakpoint)
    {
        setWidgetResizable(true);
        setFrameShape(QFrame::NoFrame);
        setWidget(page);
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        if (responsive) {
            responsive->setDirection(event->size().width() < breakpoint
                ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
        }
        QScrollArea::resizeEvent(event);
    }

private:
    QBoxLayout *responsive;
    int breakpoint;
};

QIcon pageIcon(int index)
{
    QPixmap icon(40, 40);
    icon.fill(Qt::transparent);
    icon.setDevicePixelRatio(2);
    QPainter painter(&icon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(QColor("#77ddcf"), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (index == 0) {
        painter.drawEllipse(QPointF(10, 10), 6, 6);
        painter.drawEllipse(QPointF(10, 10), 1.5, 1.5);
        painter.drawLine(QPointF(10, 2), QPointF(10, 5));
        painter.drawLine(QPointF(10, 15), QPointF(10, 18));
        painter.drawLine(QPointF(2, 10), QPointF(5, 10));
        painter.drawLine(QPointF(15, 10), QPointF(18, 10));
    } else if (index == 1) {
        for (int row = 0; row < 3; ++row) {
            const int y = 5 + row * 5;
            const int x = row == 1 ? 13 : 7;
            painter.drawLine(QPointF(3, y), QPointF(x - 2, y));
            painter.drawEllipse(QPointF(x, y), 1.5, 1.5);
            painter.drawLine(QPointF(x + 2, y), QPointF(17, y));
        }
    } else {
        painter.drawPolyline(QPolygonF({QPointF(7.5, 5.5), QPointF(3, 10), QPointF(7.5, 14.5)}));
        painter.drawPolyline(QPolygonF({QPointF(12.5, 5.5), QPointF(17, 10), QPointF(12.5, 14.5)}));
    }
    return QIcon(icon);
}
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("PUBG Logitech"));
    setWindowIcon(QIcon(":/pubg.ico"));

    auto *shell = new QWidget;
    setCentralWidget(shell);
    shellLayout = new QHBoxLayout(shell);
    shellLayout->setContentsMargins(0, 0, 0, 0);
    shellLayout->setSpacing(0);

    sidebar = new QFrame;
    sidebar->setObjectName("sidebar");
    navigation = new QVBoxLayout(sidebar);
    brand = new QLabel(tr("PUBG Logitech"));
    brand->setProperty("uiRole", "brand");
    navigation->addWidget(brand);
    shellLayout->addWidget(sidebar);

    mainLayout = new QVBoxLayout;
    mainLayout->setSpacing(8);
    shellLayout->addLayout(mainLayout, 1);
    pageTitle = new QLabel;
    pageTitle->setProperty("uiRole", "pageTitle");
    mainLayout->addWidget(pageTitle);

    auto *pages = new QStackedWidget;
    mainLayout->addWidget(pages, 1);
    auto *recognition = new RecognizeView;
    auto *weaponConfig = new WeaponConfigView;
    auto *macroConfig = new MacroConfigView;
    pages->addWidget(new ScrollPage(recognition, "captureControls", 450));
    pages->addWidget(new ScrollPage(weaponConfig, "editors", 485));
    pages->addWidget(new ScrollPage(macroConfig, "macroForms", 485));
    connect(recognition, &RecognizeView::alwaysOnTopChanged, this, [this](bool enabled) {
        setWindowFlag(Qt::WindowStaysOnTopHint, enabled);
        show();
    });

    const QStringList titles{tr("自动识别"), tr("武器参数"), tr("宏配置")};
    auto *buttons = new QButtonGroup(this);
    for (int index = 0; index < titles.size(); ++index) {
        auto *button = new QPushButton(pageIcon(index), titles.at(index), sidebar);
        button->setProperty("uiRole", "navigation");
        button->setIconSize(QSize(17, 17));
        button->setCheckable(true);
        buttons->addButton(button);
        navigation->addWidget(button);
        connect(button, &QPushButton::clicked, this, [=] {
            pages->setCurrentIndex(index);
            pageTitle->setText(titles.at(index));
        });
    }
    navigation->addStretch();
    buttons->buttons().first()->click();

    const auto *screen = startupScreen();
    const QRect workArea = screen ? screen->availableGeometry() : QRect(0, 0, 1024, 768);
    const QSize room = (workArea.size() - startupMargin).expandedTo(QSize(1, 1));
    const QSize preferred(qBound(520, qRound(workArea.width() * 0.74), 780),
                          qBound(340, qRound(workArea.height() * 0.80), 535));
    setMinimumSize(minimumWindowSize.boundedTo(room));
    const auto initialSize = preferred.boundedTo(room);
    const auto initialPosition = workArea.topLeft()
        + QPoint((workArea.width() - initialSize.width()) / 2, (workArea.height() - initialSize.height()) / 2);
    setGeometry(QRect(initialPosition, initialSize));
    updateLayout();

    if (QSystemTrayIcon::isSystemTrayAvailable()) {
        tray = new QSystemTrayIcon(windowIcon(), this);
        tray->setToolTip(windowTitle());
        auto *menu = new QMenu(this);
        menu->addAction(tr("打开窗口"), this, &MainWindow::restoreWindow);
        menu->addAction(tr("退出"), qApp, &QApplication::quit);
        tray->setContextMenu(menu);
        connect(tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
            if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick)
                restoreWindow();
        });
        tray->show();
    }
}

void MainWindow::updateLayout()
{
    const bool compact = width() < 670;
    pageTitle->setVisible(!compact && height() >= 370);
    const auto direction = compact ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight;
    const int navigationWidth = compact ? QWIDGETSIZE_MAX : sidebarWidth;
    if (shellLayout->direction() == direction && sidebar->maximumWidth() == navigationWidth)
        return;

    shellLayout->setDirection(direction);
    sidebar->setMinimumWidth(compact ? 0 : sidebarWidth);
    sidebar->setMaximumWidth(navigationWidth);
    sidebar->setSizePolicy(compact ? QSizePolicy::Expanding : QSizePolicy::Fixed,
                           compact ? QSizePolicy::Fixed : QSizePolicy::Expanding);
    navigation->setDirection(compact ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    navigation->setContentsMargins(9, compact ? 6 : 15, 9, compact ? 6 : 12);
    navigation->setSpacing(compact ? 6 : 7);
    brand->setVisible(!compact);
    for (int index = 1; index < navigation->count() - 1; ++index)
        navigation->setStretch(index, compact ? 1 : 0);
    navigation->setStretch(navigation->count() - 1, compact ? 0 : 1);
    mainLayout->setContentsMargins(compact ? 10 : 15, compact ? 8 : 12,
                                   compact ? 10 : 15, 10);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateLayout();
}

void MainWindow::watchScreen(QScreen *screen)
{
    disconnect(workAreaConnection);
    if (!screen)
        return;

    workAreaConnection = connect(screen, &QScreen::availableGeometryChanged, this, &MainWindow::fitToWorkArea);
    fitToWorkArea(screen->availableGeometry());
}

void MainWindow::fitToWorkArea(const QRect &workArea)
{
    if (workArea.isEmpty() || isMaximized() || isFullScreen())
        return;

    const auto frame = frameGeometry();
    const auto decoration = (frame.size() - size()).expandedTo(QSize(0, 0));
    const auto room = (workArea.size() - decoration).expandedTo(QSize(1, 1));
    const auto insetRoom = (room - startupMargin).expandedTo(QSize(1, 1));
    setMinimumSize(minimumWindowSize.boundedTo(insetRoom));
    const auto fitted = size().boundedTo(room);
    if (fitted != size())
        resize(fitted);

    const auto positionLimit = (workArea.size() - fitted - decoration).expandedTo(QSize(0, 0));
    const QPoint position(qBound(workArea.x(), frame.x(), workArea.x() + positionLimit.width()),
                          qBound(workArea.y(), frame.y(), workArea.y() + positionLimit.height()));
    if (position != frame.topLeft())
        move(position);
}

void MainWindow::restoreWindow()
{
    setWindowState(windowState() & ~Qt::WindowMinimized);
    show();
    raise();
    activateWindow();
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange && isMinimized() && tray
        && QSystemTrayIcon::isSystemTrayAvailable()) {
        hide();
    }
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    if (auto *window = windowHandle()) {
        connect(window, &QWindow::screenChanged, this, &MainWindow::watchScreen, Qt::UniqueConnection);
        watchScreen(window->screen());
    }
    using CaptionAttribute = HRESULT (WINAPI *)(HWND, DWORD, LPCVOID, DWORD);
    static const auto setAttribute = reinterpret_cast<CaptionAttribute>(
        QLibrary::resolve(QStringLiteral("dwmapi"), "DwmSetWindowAttribute"));
    if (setAttribute) {
        const BOOL dark = TRUE;
        setAttribute(reinterpret_cast<HWND>(winId()), 20, &dark, sizeof(dark));
    }
}

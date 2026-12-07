#include "recognizeview.h"
#include "ui_recognizeview.h"
#include "cvutils.h"
#include "mainwindow.h"
#include <QDebug>
#include <QFile>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QMessageBox>
#include "utils.h"
#include "dxgicapture.h"
#include <windows.h>

namespace {
LRESULT CALLBACK keyboardWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE) {
        const auto *create = reinterpret_cast<const CREATESTRUCTW *>(lParam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    } else if (message == WM_INPUT) {
        auto *recog = reinterpret_cast<Recognizer *>(GetWindowLongPtrW(window, GWLP_USERDATA));
        RAWINPUT input = {};
        UINT size = sizeof(input);
        const UINT bytes = GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT,
                                           &input, &size, sizeof(RAWINPUTHEADER));
        if (recog && bytes != UINT(-1) && input.header.dwType == RIM_TYPEKEYBOARD)
            recog->postGameKey(input.data.keyboard.VKey, input.data.keyboard.Flags & RI_KEY_BREAK);
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

HWND startKeyboardInput(Recognizer *receiver)
{
    static constexpr wchar_t windowClass[] = L"PubgLogiKeyboardInput";
    const HINSTANCE module = GetModuleHandleW(nullptr);
    static const ATOM windowClassId = [module] {
        WNDCLASSW definition = {};
        definition.hInstance = module;
        definition.lpszClassName = windowClass;
        definition.lpfnWndProc = keyboardWindowProc;
        return RegisterClassW(&definition);
    }();
    if (!windowClassId) {
        SetLastError(ERROR_CANNOT_FIND_WND_CLASS);
        return nullptr;
    }

    const HWND window = CreateWindowExW(0, windowClass, L"", 0, 0, 0, 0, 0,
                                       HWND_MESSAGE, nullptr, module, receiver);
    if (!window)
        return nullptr;

    // Generic Desktop / Keyboard. Keep the game's normal keyboard messages enabled.
    const RAWINPUTDEVICE keyboard = {0x01, 0x06, RIDEV_INPUTSINK, window};
    if (!RegisterRawInputDevices(&keyboard, 1, sizeof(keyboard))) {
        const DWORD error = GetLastError();
        DestroyWindow(window);
        SetLastError(error);
        return nullptr;
    }
    return window;
}

void stopKeyboardInput(quintptr handle)
{
    if (handle) {
        const RAWINPUTDEVICE keyboard = {0x01, 0x06, RIDEV_REMOVE, nullptr};
        RegisterRawInputDevices(&keyboard, 1, sizeof(keyboard));
        DestroyWindow(reinterpret_cast<HWND>(handle));
    }
}
}

RecognizeView::RecognizeView(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::RecognizeView)
{
    ui->setupUi(this);
    this->recog = Recognizer::getInstance();

    this->loadJson();

    if(!this->recog->init_success) {
        this->ui->checkBox_enable->setChecked(false);
        this->ui->checkBox_enable->setDisabled(true);
        this->ui->checkBox_enable->setText("初始化失败");
        this->ui->fpsSlider->setDisabled(true);
        this->ui->resetPoseButton->setDisabled(true);
        this->ui->inputStatus->setText(tr("识别初始化失败"));
    } else {
        connect(this->recog,
                SIGNAL(updateView(const QImage &, int, int, int, int,
                                  const QImage &, int, int, int, int,
                                  int, int)),
                this,
                SLOT(updateView(const QImage &, int, int, int, int,
                                const QImage &, int, int, int, int,
                                int, int)),
                Qt::QueuedConnection);
        connect(this->recog, &Recognizer::inputStatusChanged, this, [this](const QString &status) {
            if (this->ui->checkBox_enable->isChecked())
                this->ui->inputStatus->setText(status);
        }, Qt::QueuedConnection);
        this->recog->saveLua();
    }

}

RecognizeView::~RecognizeView()
{
    stopKeyboardInput(this->keyboardWindow);
    this->recog->stop();
    this->saveJson();
    delete ui;
    // delete this->recog;
}

void RecognizeView::loadJson()
{
    QFile file(QApplication::applicationDirPath() + "/resource/recognizer.json");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        this->config = QJsonDocument::fromJson(file.readAll()).object();

    this->ui->comboBox_capturemode->setCurrentIndex(this->config.value("capturemode").toInt(0));
    this->ui->fpsSlider->setValue(this->config.value("rate").toInt(16));
}

void RecognizeView::saveJson()
{
    this->config.insert("rate", this->ui->fpsSlider->value());
    this->config.insert("capturemode", this->ui->comboBox_capturemode->currentIndex());

    QFile file(QApplication::applicationDirPath() + "/resource/recognizer.json");
    if (file.open(QIODevice::WriteOnly | QIODevice::Text))
        file.write(QJsonDocument(this->config).toJson());
}

void RecognizeView::on_checkBox_enable_clicked(bool checked)
{
    if (checked) {
        this->keyboardWindow = reinterpret_cast<quintptr>(startKeyboardInput(this->recog));
        if (!this->keyboardWindow) {
            const DWORD error = GetLastError();
            this->ui->checkBox_enable->setChecked(false);
            this->ui->inputStatus->setText(tr("无法接收键盘事件，Windows 错误 %1").arg(error));
            return;
        }
        this->ui->inputStatus->setText(tr("等待 PUBG 切到前台"));
        this->recog->start();
    } else {
        stopKeyboardInput(this->keyboardWindow);
        this->keyboardWindow = 0;
        this->recog->stop();
        this->ui->inputStatus->setText(tr("自动识别未启用"));
    }
    this->ui->comboBox_capturemode->setEnabled(!checked);
}

void RecognizeView::on_resetPoseButton_clicked()
{
    this->recog->requestPoseReset();
}

void RecognizeView::on_fpsSlider_valueChanged(int value)
{
    this->ui->label_fps->setText(QString::number(value)+"fps");
    if(this->recog && this->recog->init_success) {
        this->recog->setFPS(value);
    }
}

void RecognizeView::updateView(const QImage &w1, int w1scope, int w1a1, int w1a2, int w1a4,
                               const QImage &w2, int w2scope, int w2a1, int w2a2, int w2a4,
                               int pos, int currentw)
{
    this->ui->w1->setPixmap(QPixmap::fromImage(w1));
    switch(w1scope) {
        case 0:
            this->ui->w1scope->setText("无");
            break;
        case 1:
            this->ui->w1scope->setText("红点");
            break;
        case 2:
            this->ui->w1scope->setText("全息");
            break;
        case 3:
            this->ui->w1scope->setText("二倍镜");
            break;
        case 4:
            this->ui->w1scope->setText("三倍镜");
            break;
        case 5:
            this->ui->w1scope->setText("四倍镜");
            break;
        case 6:
            this->ui->w1scope->setText("六倍镜");
            break;
    }

    switch (w1a1) {
        case 0:
            this->ui->w1a1->setText("无");
            break;
        case 1:
            this->ui->w1a1->setText("补偿器");
            break;
        case 2:
            this->ui->w1a1->setText("消焰器");
            break;
        case 3:
            this->ui->w1a1->setText("消音器");
            break;
        case 4:
            this->ui->w1a1->setText("制退器");
            break;
    }
    switch (w1a2) {
        case 0:
            this->ui->w1a2->setText("无");
            break;
        case 1:
            this->ui->w1a2->setText("垂直");
            break;
        case 2:
            this->ui->w1a2->setText("三角");
            break;
        case 3:
            this->ui->w1a2->setText("轻型");
            break;
        case 4:
            this->ui->w1a2->setText("激光");
            break;
        case 5:
            this->ui->w1a2->setText("拇指");
            break;
        case 6:
            this->ui->w1a2->setText("半截");
            break;
    }
    switch (w1a4) {
        case 0:
            this->ui->w1a4->setText("无");
            break;
        case 1:
            this->ui->w1a4->setText("枪托");
            break;
        case 2:
            this->ui->w1a4->setText("重型枪托");
            break;
    }


    this->ui->w2->setPixmap(QPixmap::fromImage(w2));
    switch(w2scope) {
        case 0:
            this->ui->w2scope->setText("无");
            break;
        case 1:
            this->ui->w2scope->setText("红点");
            break;
        case 2:
            this->ui->w2scope->setText("全息");
            break;
        case 3:
            this->ui->w2scope->setText("二倍镜");
            break;
        case 4:
            this->ui->w2scope->setText("三倍镜");
            break;
        case 5:
            this->ui->w2scope->setText("四倍镜");
            break;
        case 6:
            this->ui->w2scope->setText("六倍镜");
            break;
    }

    switch (w2a1) {
        case 0:
            this->ui->w2a1->setText("无");
            break;
        case 1:
            this->ui->w2a1->setText("补偿器");
            break;
        case 2:
            this->ui->w2a1->setText("消焰器");
            break;
        case 3:
            this->ui->w2a1->setText("消音器");
            break;
        case 4:
            this->ui->w2a1->setText("制退器");
            break;
    }
    switch (w2a2) {
        case 0:
            this->ui->w2a2->setText("无");
            break;
        case 1:
            this->ui->w2a2->setText("垂直");
            break;
        case 2:
            this->ui->w2a2->setText("三角");
            break;
        case 3:
            this->ui->w2a2->setText("轻型");
            break;
        case 4:
            this->ui->w2a2->setText("激光");
            break;
        case 5:
            this->ui->w2a2->setText("拇指");
            break;
        case 6:
            this->ui->w2a2->setText("半截");
            break;
    }
    switch (w2a4) {
        case 0:
            this->ui->w2a4->setText("无");
            break;
        case 1:
            this->ui->w2a4->setText("枪托");
            break;
        case 2:
            this->ui->w2a4->setText("重型枪托");
            break;
    }


    switch (pos) {
        case 0:
            this->ui->pos->setText("未知");
            break;
        case 1:
            this->ui->pos->setText("蹲");
            break;
        case 2:
            this->ui->pos->setText("站");
            break;
        case 3:
            this->ui->pos->setText("趴");
            break;
    }

    this->ui->currentw->setText(QString::number(currentw) + "号");
}


void RecognizeView::on_checkBox_top_clicked(bool checked)
{
    if(MainWindow::win) {
        if(checked) {
            MainWindow::win->setWindowFlag(Qt::WindowStaysOnTopHint, true);
            MainWindow::win->show();
        } else {
            MainWindow::win->setWindowFlag(Qt::WindowStaysOnTopHint, false);
            MainWindow::win->show();
        }
    }
}


void RecognizeView::on_comboBox_capturemode_currentIndexChanged(int index)
{
    CVUtils::screenshot_mode = index;
    if (index == 0) {
        if(!DXGICapture::getInstance()->success && !DXGICapture::getInstance()->init()) {
            QMessageBox msg;
            msg.setText(QString("DXGI初始化失败！\n" + DXGICapture::getInstance()->result));
            msg.setDefaultButton(QMessageBox::Ok);
            msg.exec();
        }
    } else {
        DXGICapture::getInstance()->deinit();
    }
    if(!index) {
        this->ui->fpsSlider->setRange(1, 60);
    } else {
        this->ui->fpsSlider->setRange(1, 30);
    }
}

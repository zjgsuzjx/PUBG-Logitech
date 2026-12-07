#include "recognizeview.h"
#include "ui_recognizeview.h"

#include "appfiles.h"
#include "componentlabels.h"
#include "cvutils.h"
#include "dxgicapture.h"
#include "recognizer.h"

#include <QSignalBlocker>
#include <QStyle>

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

RecognizeView::RecognizeView(QWidget *parent)
    : QWidget(parent), ui(new Ui::RecognizeView), recognizer(Recognizer::getInstance())
{
    ui->setupUi(this);
    saveTimer.setSingleShot(true);
    saveTimer.setInterval(300);

    QString loadError;
    settings = AppFiles::readJson(AppFiles::resource(QStringLiteral("recognizer.json")), &loadError);
    ui->comboBox_capturemode->setCurrentIndex(settings.value("capturemode").toInt() == 1 ? 1 : 0);
    const auto initError = recognizer->initializationError();
    if (initError.isEmpty()) {
        setCaptureMode(ui->comboBox_capturemode->currentIndex());
    } else {
        ui->inputStatus->setText(tr("识别不可用"));
        ui->captureFeedback->setText(initError);
        ui->captureFeedback->show();
        ui->checkBox_enable->setEnabled(false);
        ui->fpsSlider->setEnabled(false);
        ui->comboBox_capturemode->setEnabled(false);
        ui->resetPoseButton->setEnabled(false);
        updateView(RecognitionState());
    }
    ui->fpsSlider->setValue(settings.value("rate").toInt(16));
    updateRate(ui->fpsSlider->value());

    connect(recognizer, &Recognizer::stateChanged, this, &RecognizeView::updateView, Qt::QueuedConnection);
    connect(recognizer, &Recognizer::inputStatusChanged, this, [this](const QString &status) {
        if (ui->checkBox_enable->isChecked())
            ui->inputStatus->setText(status);
    }, Qt::QueuedConnection);
    connect(recognizer, &Recognizer::outputErrorChanged, this, [this](const QString &error) {
        ui->outputFeedback->setText(tr("写入识别结果失败：%1").arg(error));
        ui->outputFeedback->setVisible(!error.isEmpty());
    }, Qt::QueuedConnection);

    if (!loadError.isEmpty()) {
        ui->captureFeedback->setText(tr("读取截图设置失败：%1").arg(loadError));
        ui->captureFeedback->show();
    }
    recognizer->requestPoseReset();

    connect(&saveTimer, &QTimer::timeout, this, &RecognizeView::saveSettings);
    connect(ui->checkBox_enable, &QCheckBox::clicked, this, &RecognizeView::toggleRecognition);
    connect(ui->checkBox_top, &QCheckBox::clicked, this, &RecognizeView::alwaysOnTopChanged);
    connect(ui->resetPoseButton, &QPushButton::clicked, recognizer, &Recognizer::requestPoseReset);
    connect(ui->fpsSlider, &QSlider::valueChanged, this, [this](int rate) {
        updateRate(rate);
        settingsChanged = true;
        saveTimer.start();
    });
    connect(ui->comboBox_capturemode, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int index) {
        setCaptureMode(index);
        settingsChanged = true;
        saveTimer.start();
    });
}

RecognizeView::~RecognizeView()
{
    stopKeyboardInput(keyboardWindow);
    recognizer->stop();
    saveSettings();
    delete ui;
}

void RecognizeView::saveSettings()
{
    if (!settingsChanged)
        return;

    settings.insert("rate", ui->fpsSlider->value());
    settings.insert("capturemode", ui->comboBox_capturemode->currentIndex());
    const auto error = AppFiles::writeJson(AppFiles::resource(QStringLiteral("recognizer.json")), settings);
    settingsChanged = !error.isEmpty();
    const auto message = error.isEmpty() ? captureWarning : tr("保存截图设置失败：%1").arg(error);
    ui->captureFeedback->setText(message);
    ui->captureFeedback->setVisible(!message.isEmpty());
}

void RecognizeView::toggleRecognition(bool enabled)
{
    if (enabled) {
        keyboardWindow = reinterpret_cast<quintptr>(startKeyboardInput(recognizer));
        if (!keyboardWindow) {
            const auto error = GetLastError();
            ui->checkBox_enable->setChecked(false);
            ui->inputStatus->setText(tr("无法接收键盘事件，Windows 错误 %1").arg(error));
            return;
        }
        ui->inputStatus->setText(tr("等待 PUBG 切到前台"));
        recognizer->start();
    } else {
        stopKeyboardInput(keyboardWindow);
        keyboardWindow = 0;
        recognizer->stop();
        ui->inputStatus->setText(tr("自动识别未启用"));
    }
    ui->comboBox_capturemode->setEnabled(!enabled);
}

void RecognizeView::updateRate(int rate)
{
    ui->label_fps->setText(tr("%1 FPS").arg(rate));
    recognizer->setFPS(rate);
}

void RecognizeView::setCaptureMode(int index)
{
    auto *capture = DXGICapture::getInstance();
    captureWarning.clear();
    if (index == 0 && !capture->init()) {
        captureWarning = tr("DXGI 初始化失败，已切换为 GDI 截图。%1").arg(capture->result.simplified());
        const QSignalBlocker blocker(ui->comboBox_capturemode);
        ui->comboBox_capturemode->setCurrentIndex(1);
        index = 1;
    }
    if (index == 1)
        capture->deinit();
    CVUtils::screenshot_mode = index;
    ui->fpsSlider->setRange(1, index == 0 ? 60 : 30);
    ui->captureFeedback->setText(captureWarning);
    ui->captureFeedback->setVisible(!captureWarning.isEmpty());
}

void RecognizeView::updateView(const RecognitionState &state)
{
    struct SlotWidgets {
        QFrame *card;
        QLabel *active;
        QLabel *preview;
        QLabel *scope;
        QLabel *muzzle;
        QLabel *grip;
        QLabel *stock;
    };
    const SlotWidgets fields[] = {
        {ui->slot1, ui->slotActive1, ui->w1, ui->w1scope, ui->w1a1, ui->w1a2, ui->w1a4},
        {ui->slot2, ui->slotActive2, ui->w2, ui->w2scope, ui->w2a1, ui->w2a2, ui->w2a4}
    };

    for (int index = 0; index < 2; ++index) {
        const auto &slot = state.weapons[index];
        const auto &view = fields[index];
        const bool active = index + 1 == state.activeSlot;
        if (view.card->property("active") != active) {
            view.card->setProperty("active", active);
            view.card->style()->unpolish(view.card);
            view.card->style()->polish(view.card);
            view.card->update();
        }
        view.active->setVisible(active);
        const bool identified = slot.weapon != QStringLiteral("none");
        view.preview->setText(identified ? slot.weapon.toUpper() : tr("等待识别"));
        view.preview->setAccessibleName(view.preview->text());
        view.scope->setText(identified ? componentLabel(Component::Scope, slot.scope) : QStringLiteral("—"));
        view.muzzle->setText(identified ? componentLabel(Component::Muzzle, slot.muzzle) : QStringLiteral("—"));
        view.grip->setText(identified ? componentLabel(Component::Grip, slot.grip) : QStringLiteral("—"));
        view.stock->setText(identified ? componentLabel(Component::Stock, slot.stock) : QStringLiteral("—"));
    }

    ui->pos->setText(componentLabel(Component::Pose, state.pose));
    ui->currentw->setText(tr("%1 号").arg(state.activeSlot));
}

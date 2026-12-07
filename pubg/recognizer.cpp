#include "recognizer.h"

#include "appfiles.h"
#include "cvutils.h"
#include "globalstatic.h"
#include "utils.h"

#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QJsonArray>
#include <QMutexLocker>
#include <QThread>
#include <functional>

namespace {
class RecognitionThread : public QThread
{
public:
    explicit RecognitionThread(std::function<void()> task) : task(std::move(task)) {}
private:
    void run() override { task(); }
    std::function<void()> task;
};

constexpr int keyboardPollMs = 10;
constexpr int inventoryTimeoutMs = 1200;

cv::Rect readRegion(const QJsonObject &profile, const QString &name, const QSize &size)
{
    const auto values = profile.value(name).toArray();
    if (values.size() != 4)
        return {};

    const int x = values.at(0).toInt(-1);
    const int y = values.at(1).toInt(-1);
    const int w = values.at(2).toInt(-1);
    const int h = values.at(3).toInt(-1);
    if (x < 0 || y < 0 || w <= 0 || h <= 0 || w > size.width() - x || h > size.height() - y)
        return {};
    return {x, y, w, h};
}

cv::Mat readImage(const QString &file)
{
    const auto bytes = AppFiles::read(file);
    if (bytes.isEmpty())
        return {};
    auto buffer = cv::Mat(1, bytes.size(), CV_8UC1, const_cast<char *>(bytes.constData()));
    auto image = cv::imdecode(buffer, cv::IMREAD_COLOR);
#if BPIX == 4
    if (!image.empty())
        cv::cvtColor(image, image, cv::COLOR_BGR2BGRA);
#endif
    return image;
}

bool loadTemplates(const QString &path, QList<RecognizeObject> &templates, bool numericIds)
{
    const QDir dir(path);
    for (const auto &file : dir.entryInfoList({QStringLiteral("*.png")}, QDir::Files, QDir::Name)) {
        auto image = readImage(file.absoluteFilePath());
        if (image.empty())
            return false;

        const auto name = file.completeBaseName();
        bool hasId = false;
        const int id = name.section(QLatin1Char('_'), 0, 0).toInt(&hasId);
        if (numericIds && (!hasId || id < 0))
            return false;
        if (!numericIds)
            CVUtils::to_black_white_above200(image, false);
        templates.append(RecognizeObject(name, image, numericIds ? id : 0));
    }
    return !templates.isEmpty();
}

int nearestTemplate(const QString &hash, const QList<RecognizeObject> &templates,
                    int threshold, bool preferLastTie = false)
{
    int best = -1;
    for (int index = 0; index < templates.size(); ++index) {
        const int distance = CVUtils::HammingDistance(hash, templates.at(index).phash);
        if (distance < threshold) {
            best = index;
            threshold = preferLastTie ? distance + 1 : distance;
        }
    }
    return best;
}

void updateComponent(const cv::Mat &screen, const cv::Rect &rect, const QList<RecognizeObject> &templates,
                     int threshold, int &value, bool preferLastTie = false)
{
    auto crop = screen(rect).clone();
    CVUtils::to_black_white(crop, false);
    const int index = nearestTemplate(CVUtils::pHash(crop), templates, threshold, preferLastTie);
    if (index >= 0)
        value = templates.at(index).id;
}

bool isPubgWindow(HWND window)
{
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    const HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (!process)
        return false;

    wchar_t path[MAX_PATH];
    DWORD length = MAX_PATH;
    const bool found = QueryFullProcessImageNameW(process, 0, path, &length);
    CloseHandle(process);
    return found && QString::fromWCharArray(path, length).section(QLatin1Char('\\'), -1)
        .compare(QStringLiteral("TslGame.exe"), Qt::CaseInsensitive) == 0;
}
}

Recognizer::Recognizer(const QSize &screenSize)
    : resolution(screenSize), thread(new RecognitionThread([this] { recognizeLoop(); }))
{
    qRegisterMetaType<RecognitionState>();
    luaTemplate = QString::fromUtf8(AppFiles::read(QStringLiteral(":/rec.lua")));
    if (luaTemplate.isEmpty()) {
        initError = tr("找不到识别结果脚本模板");
        return;
    }
    const auto profile = QStringLiteral("%1_%2").arg(resolution.width()).arg(resolution.height());
    const auto path = AppFiles::resource(profile);
    const auto profilePath = AppFiles::resource(QStringLiteral("resolution/") + profile + QStringLiteral(".json"));
    const auto values = AppFiles::readJson(profilePath);
    if (values.isEmpty() || !QDir(path).exists()) {
        initError = tr("缺少 %1 × %2 的识别模板").arg(resolution.width()).arg(resolution.height());
        return;
    }

    for (int index = 0; index < 2; ++index) {
        const auto number = QString::number(index + 1);
        const auto prefix = QStringLiteral("w") + number;
        auto &slot = regions[index];
        slot.inventory = readRegion(values, QStringLiteral("bp") + number, resolution);
        slot.name = readRegion(values, prefix, resolution);
        slot.scope = readRegion(values, prefix + QStringLiteral("scope"), resolution);
        slot.muzzle = readRegion(values, prefix + QStringLiteral("a1"), resolution);
        slot.grip = readRegion(values, prefix + QStringLiteral("a2"), resolution);
        slot.stock = readRegion(values, prefix + QStringLiteral("a4"), resolution);
        if (slot.inventory.empty() || slot.name.empty() || slot.scope.empty()
            || slot.muzzle.empty() || slot.grip.empty() || slot.stock.empty()) {
            initError = tr("识别模板的截图区域配置无效：%1").arg(profile);
            return;
        }

        auto image = readImage(path + QStringLiteral("/bp/bp") + number + QStringLiteral(".png"));
        if (image.empty()) {
            initError = tr("无法读取 %1 的背包模板").arg(profile);
            return;
        }
        inventories.append(RecognizeObject(QStringLiteral("bp") + number, image, index + 1));
    }

    if (!loadTemplates(path + QStringLiteral("/gun"), weapons, false)
        || !loadTemplates(path + QStringLiteral("/scope"), scopes, true)
        || !loadTemplates(path + QStringLiteral("/attachments/1"), muzzles, true)
        || !loadTemplates(path + QStringLiteral("/attachments/2"), grips, true)
        || !loadTemplates(path + QStringLiteral("/attachments/4"), stocks, true)) {
        initError = tr("无法读取 %1 的枪械或配件模板").arg(profile);
    }
}

Recognizer *Recognizer::getInstance()
{
    static Recognizer recognizer(CVUtils::desktopResolution());
    return &recognizer;
}

Recognizer::~Recognizer()
{
    stop();
    delete thread;
}

void Recognizer::start()
{
    if (!initError.isEmpty() || running.exchange(true))
        return;

    heldGameKeys = 0;
    thread->start();
}

void Recognizer::stop()
{
    if (!running.exchange(false))
        return;

    thread->wait();
    resetPoseRequested = false;
    gamePresses.clear();
    state = RecognitionState();
    outputActive = false;
    needsWrite = true;
    writeState();
    publishState();
}

void Recognizer::setFPS(int rate)
{
    fps = qMax(1, rate);
}

void Recognizer::requestPoseReset()
{
    if (luaTemplate.isEmpty())
        return;
    if (running) {
        resetPoseRequested = true;
    } else {
        setPose(Standing);
        writeState();
        publishState();
    }
}

bool Recognizer::doRecognize(const cv::Mat &screen)
{
    const int bagThreshold = screen.cols == 1920 ? 6 : 10;
    int bags = 0;
    bool recognized = false;
    for (int index = 0; index < 2; ++index) {
        const auto &region = regions[index];
        auto bag = screen(region.inventory);
        if (CVUtils::HammingDistance(CVUtils::pHash(bag), inventories.at(index).phash) >= bagThreshold) {
            previousWeapon[index] = -1;
            continue;
        }

        ++bags;
        auto name = screen(region.name).clone();
        CVUtils::to_black_white_above200(name, false);
        const int match = nearestTemplate(CVUtils::pHash(name), weapons, 8);
        const bool confirmed = match >= 0 && match == previousWeapon[index];
        previousWeapon[index] = match;
        recognized |= match >= 0;
        if (!confirmed)
            continue;

        auto &slot = state.weapons[index];
        const auto &weapon = weapons.at(match);
        if (slot.weapon != weapon.name) {
            slot = RecognizedSlot();
            slot.weapon = weapon.name;
        }
        updateComponent(screen, region.scope, scopes, 15, slot.scope, true);
        updateComponent(screen, region.muzzle, muzzles, 20, slot.muzzle);
        updateComponent(screen, region.grip, grips, 15, slot.grip);
        updateComponent(screen, region.stock, stocks, 15, slot.stock);
    }
    return recognized || bags == 2;
}

void Recognizer::writeState()
{
    if (!needsWrite)
        return;

    const auto &slot = state.weapons[state.activeSlot - 1];
    const auto weapon = outputActive ? slot : RecognizedSlot();
    const auto script = luaTemplate.arg(Utils::toLuaUnicode(weapon.weapon), QString::number(state.pose),
        QString::number(weapon.scope), QString::number(weapon.muzzle), QString::number(weapon.grip),
        QStringLiteral("0"), QString::number(weapon.stock), QStringLiteral("0"), QStringLiteral("0"));
    const auto error = AppFiles::write(AppFiles::temporary(GlobalStatic::rec_name), script.toUtf8());
    needsWrite = !error.isEmpty();
    if (error != outputError) {
        outputError = error;
        emit outputErrorChanged(error);
    }
}

void Recognizer::publishState()
{
    emit stateChanged(state);
}

void Recognizer::setPose(Pose pose)
{
    if (state.pose != pose) {
        state.pose = pose;
        needsWrite = true;
    }
}

void Recognizer::postGameKey(unsigned virtualKey, bool released)
{
    if (!running)
        return;

    unsigned key;
    switch (virtualKey) {
    case VK_TAB: key = InventoryKey; break;
    case VK_ESCAPE: key = EscapeKey; break;
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: key = CrouchKey; break;
    case 'Z': key = ProneKey; break;
    case '1': case VK_NUMPAD1: key = FirstWeaponKey; break;
    case '2': case VK_NUMPAD2: key = SecondWeaponKey; break;
    case VK_MENU: case VK_LMENU: case VK_RMENU: key = AltKey; break;
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: key = ShiftKey; break;
    default: return;
    }

    if (released) {
        heldGameKeys &= ~key;
        return;
    }
    if (heldGameKeys & key)
        return;
    heldGameKeys |= key;

    if ((key & (AltKey | ShiftKey))
        || (key == InventoryKey && (heldGameKeys & (AltKey | ShiftKey)))
        || (key == CrouchKey && (heldGameKeys & AltKey))) {
        return;
    }

    QMutexLocker lock(&pressesMutex);
    gamePresses.append({reinterpret_cast<quintptr>(GetForegroundWindow()), key});
}

void Recognizer::setInputStatus(const QString &status)
{
    if (inputStatus != status) {
        inputStatus = status;
        emit inputStatusChanged(status);
    }
}

void Recognizer::stopInventoryScan()
{
    inventoryDeadline = 0;
    previousWeapon.fill(-1);
}

void Recognizer::applyGameKeys(unsigned pressed, qint64 now)
{
    if (pressed & EscapeKey) {
        if (inventoryDeadline)
            setInputStatus(tr("背包截图已停止"));
        stopInventoryScan();
    } else if (pressed & InventoryKey) {
        if (inventoryDeadline > now) {
            stopInventoryScan();
            setInputStatus(tr("背包截图已停止"));
        } else {
            stopInventoryScan();
            inventoryDeadline = now + inventoryTimeoutMs;
            nextCapture = now;
            setInputStatus(tr("收到 Tab，正在截图"));
        }
    }

    if (pressed & CrouchKey)
        setPose(state.pose == Crouching ? Standing : Crouching);
    if (pressed & ProneKey)
        setPose(state.pose == Prone ? Standing : Prone);

    const int slot = pressed & FirstWeaponKey ? 1 : pressed & SecondWeaponKey ? 2 : state.activeSlot;
    if (state.activeSlot != slot) {
        state.activeSlot = slot;
        needsWrite = true;
    }
}

void Recognizer::recognizeLoop()
{
    stopInventoryScan();
    publishState();
    inputStatus.clear();
    setInputStatus(tr("等待 PUBG 切到前台"));
    QElapsedTimer clock;
    clock.start();

    qint64 nextLuaRetry = 0;
    HWND lastWindow = nullptr;
    bool pubgForeground = false;
    while (running) {
        const qint64 now = clock.elapsed();
        const HWND window = GetForegroundWindow();

        if (resetPoseRequested.exchange(false)) {
            setPose(Standing);
            publishState();
        }
        if (window != lastWindow) {
            stopInventoryScan();
            lastWindow = window;
            pubgForeground = window && isPubgWindow(window);
            if (outputActive != pubgForeground) {
                outputActive = pubgForeground;
                needsWrite = true;
            }
            setInputStatus(pubgForeground ? tr("已连接 PUBG，按 Tab 识别背包")
                                          : tr("等待 PUBG 切到前台"));
        }

        QVector<GamePress> presses;
        {
            QMutexLocker lock(&pressesMutex);
            presses.swap(gamePresses);
        }
        for (const auto &press : presses) {
            if (pubgForeground && press.window == reinterpret_cast<quintptr>(window)) {
                applyGameKeys(press.key, now);
                publishState();
            }
        }

        if (inventoryDeadline && now >= inventoryDeadline) {
            stopInventoryScan();
            setInputStatus(tr("背包截图已停止"));
        }
        if (pubgForeground && inventoryDeadline && now >= nextCapture) {
            nextCapture = now + 1000 / fps.load();
            const auto screen = CVUtils::screenShot();
            if (GetForegroundWindow() != window) {
                stopInventoryScan();
            } else if (!screen.empty()) {
                if (resolution == QSize(screen.cols, screen.rows)) {
                    const auto before = state.weapons[state.activeSlot - 1];
                    if (doRecognize(screen)) {
                        inventoryDeadline = clock.elapsed() + inventoryTimeoutMs;
                        setInputStatus(tr("已匹配背包"));
                    } else {
                        setInputStatus(tr("正在截图，等待匹配背包"));
                    }
                    const auto &after = state.weapons[state.activeSlot - 1];
                    needsWrite |= before.weapon != after.weapon || before.scope != after.scope
                        || before.muzzle != after.muzzle || before.grip != after.grip || before.stock != after.stock;
                    publishState();
                } else {
                    previousWeapon.fill(-1);
                    setInputStatus(tr("截图分辨率 %1×%2，识别模板 %3×%4")
                        .arg(screen.cols).arg(screen.rows).arg(resolution.width()).arg(resolution.height()));
                }
            }
        }

        if (needsWrite && now >= nextLuaRetry) {
            writeState();
            nextLuaRetry = needsWrite ? now + 100 : 0;
        }
        QThread::msleep(keyboardPollMs);
    }
    writeState();
}

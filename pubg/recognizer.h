#ifndef RECOGNIZER_H
#define RECOGNIZER_H

#include "recognizeobject.h"

#include <QMetaType>
#include <QMutex>
#include <QObject>
#include <QSize>
#include <QVector>
#include <array>
#include <atomic>

class QThread;

struct RecognizedSlot {
    QString weapon = QStringLiteral("none");
    int scope = 0;
    int muzzle = 0;
    int grip = 0;
    int stock = 0;
};

struct RecognitionState {
    std::array<RecognizedSlot, 2> weapons;
    int pose = 2;
    int activeSlot = 1;
};
Q_DECLARE_METATYPE(RecognitionState)

class Recognizer : public QObject
{
    Q_OBJECT

public:
    static Recognizer *getInstance();
    ~Recognizer() override;

    const QString &initializationError() const { return initError; }
    void start();
    void stop();
    void setFPS(int rate);
    void requestPoseReset();
    void postGameKey(unsigned virtualKey, bool released);

signals:
    void inputStatusChanged(const QString &status);
    void outputErrorChanged(const QString &error);
    void stateChanged(const RecognitionState &state);

private:
    explicit Recognizer(const QSize &screenSize);

    enum Pose { Crouching = 1, Standing = 2, Prone = 3 };
    enum GameKey : unsigned {
        InventoryKey = 1 << 0, EscapeKey = 1 << 1, CrouchKey = 1 << 2, ProneKey = 1 << 3,
        FirstWeaponKey = 1 << 4, SecondWeaponKey = 1 << 5, AltKey = 1 << 6, ShiftKey = 1 << 7
    };

    struct GamePress {
        quintptr window;
        unsigned key;
    };
    struct SlotRegions {
        cv::Rect inventory;
        cv::Rect name;
        cv::Rect scope;
        cv::Rect muzzle;
        cv::Rect grip;
        cv::Rect stock;
    };

    void recognizeLoop();
    bool doRecognize(const cv::Mat &screen);
    void setInputStatus(const QString &status);
    void applyGameKeys(unsigned pressed, qint64 now);
    void stopInventoryScan();
    void setPose(Pose pose);
    void publishState();
    void writeState();

    RecognitionState state;
    QSize resolution;
    QString initError;
    QString luaTemplate;
    QString outputError;
    std::array<SlotRegions, 2> regions;
    std::array<int, 2> previousWeapon{{-1, -1}};
    QList<RecognizeObject> weapons;
    QList<RecognizeObject> scopes;
    QList<RecognizeObject> muzzles;
    QList<RecognizeObject> grips;
    QList<RecognizeObject> stocks;
    QList<RecognizeObject> inventories;

    std::atomic<int> fps{16};
    std::atomic<bool> running{false};
    std::atomic<bool> resetPoseRequested{false};
    QThread *thread;
    QMutex pressesMutex;
    QVector<GamePress> gamePresses;
    unsigned heldGameKeys = 0;
    QString inputStatus;
    qint64 inventoryDeadline = 0;
    qint64 nextCapture = 0;
    bool needsWrite = true;
    bool outputActive = false;
};

#endif

#ifndef RECOGNIZER_H
#define RECOGNIZER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QMutex>
#include <QMap>
#include <QThread>
#include <QImage>
#include <QVector>
#include "recognizeobject.h"
#include <atomic>

class Recognizer : public QObject
{
    Q_OBJECT
public:

    int screen_width;
    int screen_height;
    int bp1_x;
    int bp1_y;
    int bp2_x;
    int bp2_y;
    int bp_width;
    int bp_height;

    int w1_x;
    int w1_y;
    int w2_x;
    int w2_y;
    int w1_width;
    int w1_height;
    int w2_width;
    int w2_height;

    int w1scope_x;
    int w1scope_y;
    int w1scope_width;
    int w1scope_height;

    int w1a1_x;
    int w1a1_y;
    int w1a1_width;
    int w1a1_height;

    int w1a2_x;
    int w1a2_y;
    int w1a2_width;
    int w1a2_height;

    int w1a3_x;
    int w1a3_y;
    int w1a3_width;
    int w1a3_height;

    int w1a4_x;
    int w1a4_y;
    int w1a4_width;
    int w1a4_height;


    int w2scope_x;
    int w2scope_y;
    int w2scope_width;
    int w2scope_height;

    int w2a1_x;
    int w2a1_y;
    int w2a1_width;
    int w2a1_height;

    int w2a2_x;
    int w2a2_y;
    int w2a2_width;
    int w2a2_height;

    int w2a3_x;
    int w2a3_y;
    int w2a3_width;
    int w2a3_height;

    int w2a4_x;
    int w2a4_y;
    int w2a4_width;
    int w2a4_height;

    bool bag1 = false;
    bool bag2 = false;
    int currentweapon;
    QString weapon1;
    int w1scope;
    int w1a1;
    int w1a2;
    int w1a4;

    QString weapon2;
    int w2scope;
    int w2a1;
    int w2a2;
    int w2a4;


    QString rweapon;
    int rpose;
    int rx;
    int ry;
    int rscope;
    int rattachment1;
    int rattachment2;
    int rattachment3;
    int rattachment4;


    QImage w1_img;
    QImage w2_img;

    std::atomic<int> fps{16};

    QList<RecognizeObject> weapons;
    QList<RecognizeObject> scopes;
    QList<RecognizeObject> attachment1s;
    QList<RecognizeObject> attachment2s;
    QList<RecognizeObject> attachment4s;
    QList<RecognizeObject> poses;
    QList<RecognizeObject> bps;

    std::atomic<bool> isrunning{false};
    QThread *pthread = NULL;

    bool needupdate;
    bool init_success;

    QString luaCode;

    static Recognizer* getInstance();
    ~Recognizer();

    void start();
    void stop();
    void setFPS(int fps);

    bool isBagOpen(cv::Mat &screen);

    int weaponNameRecognize(cv::Mat &screen, int x, int y, int width, int height);
    void scopeRecognize(cv::Mat &screen, bool updateSlot1, bool updateSlot2);
    void attachRecognize(cv::Mat &screen, bool updateSlot1, bool updateSlot2);

    bool saveLua();
    void printLua();

    bool doRecognize(cv::Mat &screen);
    void requestPoseReset();
    void postGameKey(unsigned virtualKey, bool released);

signals:
    void inputStatusChanged(const QString &status);
    void updateView(const QImage &w1, int w1scope, int w1a1, int w1a2, int w1a4,
                    const QImage &w2, int w2scope, int w2a1, int w2a2, int w2a4,
                    int pos, int currentw);

public slots:
    void recognizeLoop();

private:
    explicit Recognizer(QObject *parent = nullptr);

    enum Pose { Crouching = 1, Standing = 2, Prone = 3 };
    enum GameKey : unsigned {
        InventoryKey = 1 << 0,
        EscapeKey = 1 << 1,
        CrouchKey = 1 << 2,
        ProneKey = 1 << 3,
        FirstWeaponKey = 1 << 4,
        SecondWeaponKey = 1 << 5,
        AltKey = 1 << 6,
        ShiftKey = 1 << 7
    };

    struct GamePress {
        quintptr window;
        unsigned key;
    };

    void setInputStatus(const QString &status);
    void applyGameKeys(unsigned pressed, qint64 now);
    void stopInventoryScan();
    void clearInventoryConfirmation();
    void selectWeapon(int slot);
    void syncActiveWeapon();
    void setPose(Pose pose);
    void publishState();

    std::atomic<bool> resetPoseRequested{false};
    QMutex pressesMutex;
    QVector<GamePress> gamePresses;
    unsigned heldGameKeys = 0;
    QString inputStatus;
    qint64 inventoryDeadline = 0;
    qint64 nextCapture = 0;
    int previousInventoryWeapon1 = -1;
    int previousInventoryWeapon2 = -1;
};

#endif // RECOGNIZER_H

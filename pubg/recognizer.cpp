#include "recognizer.h"
#include "cvutils.h"
#include "globalstatic.h"
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonArray>
#include <QApplication>
#include <QElapsedTimer>
#include <QSaveFile>
#include <QDebug>
#include <QMessageBox>
#include <QMutexLocker>
#include <windows.h>

Recognizer::Recognizer(QObject *parent) : QObject(parent)
{
    this->init_success = false;
    this->needupdate = true;

    QString pwd = QApplication::applicationDirPath();

    RECT desktop = {};
    GetWindowRect(GetDesktopWindow(), &desktop);
    const int width = desktop.right;
    const int height = desktop.bottom;
    this->screen_width = width;
    this->screen_height = height;
    QString resource_path = "/resource/%1_%2";
    resource_path = pwd + resource_path.arg(width).arg(height);
    QDir resource_dir(resource_path);
    if (!resource_dir.exists()) {
        QMessageBox msg;
        msg.setText(QString("暂不支持分辨率%1x%2!").arg(width).arg(height));
        msg.setDefaultButton(QMessageBox::Ok);
        msg.exec();
        return;
    }

    QString resolution_file_path =  "/resource/resolution/%1_%2.json";
    resolution_file_path = resolution_file_path.arg(width).arg(height);
    QFile jsonf(pwd + resolution_file_path);
    if(!jsonf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox msg;
        msg.setText(QString("暂不支持分辨率%1x%2!").arg(width).arg(height));
        msg.setDefaultButton(QMessageBox::Ok);
        msg.exec();
        return;
    }

    QString jsonstr = jsonf.readAll();
    jsonf.close();
    QJsonParseError err;
    QJsonDocument document = QJsonDocument::fromJson(jsonstr.toUtf8(), &err);
    if(err.error != QJsonParseError::NoError) {
        qWarning() << "parse Json failed!";
        return;
    }

    QJsonObject jsonObj = document.object();

    if(jsonObj.contains("bp1")) {
        QJsonValue v = jsonObj.value("bp1");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->bp1_x = arr.at(0).toInt(0);
            this->bp1_y = arr.at(1).toInt(0);
            this->bp_width = arr.at(2).toInt(0);
            this->bp_height = arr.at(3).toInt(0);
        } else return;
    } else return;

    if(jsonObj.contains("bp2")) {
        QJsonValue v = jsonObj.value("bp2");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->bp2_x = arr.at(0).toInt(0);
            this->bp2_y = arr.at(1).toInt(0);
            this->bp_width = arr.at(2).toInt(0);
            this->bp_height = arr.at(3).toInt(0);
        } else return;
    } else return;

    if(jsonObj.contains("w1")) {
        QJsonValue v = jsonObj.value("w1");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w1_x = arr.at(0).toInt(0);
            this->w1_y = arr.at(1).toInt(0);
            this->w1_width = arr.at(2).toInt(0);
            this->w1_height = arr.at(3).toInt(0);
        } else return;
    } else return;

    if(jsonObj.contains("w2")) {
        QJsonValue v = jsonObj.value("w2");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w2_x = arr.at(0).toInt(0);
            this->w2_y = arr.at(1).toInt(0);
            this->w2_width = arr.at(2).toInt(0);
            this->w2_height = arr.at(3).toInt(0);
        } else return;
    } else return;

    if(jsonObj.contains("w1scope")) {
        QJsonValue v = jsonObj.value("w1scope");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w1scope_x = arr.at(0).toInt();
            this->w1scope_y = arr.at(1).toInt();
            this->w1scope_width = arr.at(2).toInt(0);
            this->w1scope_height = arr.at(3).toInt(0);
        } else return;
    } else return;

    if(jsonObj.contains("w1a1")) {
        QJsonValue v = jsonObj.value("w1a1");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w1a1_x = arr.at(0).toInt(0);
            this->w1a1_y = arr.at(1).toInt(0);
            this->w1a1_width = arr.at(2).toInt(0);;
            this->w1a1_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w1a2")) {
        QJsonValue v = jsonObj.value("w1a2");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w1a2_x = arr.at(0).toInt(0);
            this->w1a2_y = arr.at(1).toInt(0);
            this->w1a2_width = arr.at(2).toInt(0);;
            this->w1a2_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w1a3")) {
        QJsonValue v = jsonObj.value("w1a3");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w1a3_x = arr.at(0).toInt(0);
            this->w1a3_y = arr.at(1).toInt(0);
            this->w1a3_width = arr.at(2).toInt(0);;
            this->w1a3_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w1a4")) {
        QJsonValue v = jsonObj.value("w1a4");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w1a4_x = arr.at(0).toInt(0);
            this->w1a4_y = arr.at(1).toInt(0);
            this->w1a4_width = arr.at(2).toInt(0);;
            this->w1a4_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w2scope")) {
        QJsonValue v = jsonObj.value("w2scope");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w2scope_x = arr.at(0).toInt(0);
            this->w2scope_y = arr.at(1).toInt(0);
            this->w2scope_width = arr.at(2).toInt(0);;
            this->w2scope_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w2a1")) {
        QJsonValue v = jsonObj.value("w2a1");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w2a1_x = arr.at(0).toInt(0);
            this->w2a1_y = arr.at(1).toInt(0);
            this->w2a1_width = arr.at(2).toInt(0);;
            this->w2a1_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w2a2")) {
        QJsonValue v = jsonObj.value("w2a2");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w2a2_x = arr.at(0).toInt(0);
            this->w2a2_y = arr.at(1).toInt(0);
            this->w2a2_width = arr.at(2).toInt(0);;
            this->w2a2_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w2a3")) {
        QJsonValue v = jsonObj.value("w2a3");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w2a3_x = arr.at(0).toInt(0);
            this->w2a3_y = arr.at(1).toInt(0);
            this->w2a3_width = arr.at(2).toInt(0);;
            this->w2a3_height = arr.at(3).toInt(0);;
        } else return;
    } else return;

    if(jsonObj.contains("w2a4")) {
        QJsonValue v = jsonObj.value("w2a4");
        if(v.isArray()) {
            QJsonArray arr = v.toArray();
            if(arr.size() < 4) return;
            this->w2a4_x = arr.at(0).toInt(0);
            this->w2a4_y = arr.at(1).toInt(0);
            this->w2a4_width = arr.at(2).toInt(0);;
            this->w2a4_height = arr.at(3).toInt(0);;
        } else return;
    } else return;


    qDebug() << "Parse Json success!";

    this->currentweapon = 1;

    this->weapon1 = "none";
    this->w1scope = 0;
    this->w1a1 = 0; // no a1
    this->w1a2 = 0; // no a2
    this->w1a4 = 0;

    this->weapon2 = "none";
    this->w2scope = 0;
    this->w2a1 = 0; // no a1
    this->w2a2 = 0; // no a2
    this->w2a4 = 0;


    ///////////////////////
    this->rweapon = "none";
    this->rpose = Standing;
    this->rx = 0;
    this->ry = 0;
    this->rscope = 0;
    this->rattachment1 = 0;
    this->rattachment2 = 0;
    this->rattachment3 = 0;
    this->rattachment4 = 0;

    this->fps = 16;

    QDir gun_dir(resource_path + "/gun");
    if(gun_dir.exists()) {
        QStringList filters;
        filters << "*.png";
        QStringList guns = gun_dir.entryList(filters, QDir::Files|QDir::Readable, QDir::Name);
        for(int i=0; i < guns.size(); i++) {
            QString filename = guns[i];
            QString gun_name;
            int index = filename.indexOf('.');
            if(index == -1) gun_name = filename;
            else {
                gun_name = filename.left(index);
            }
            cv::Mat p_img = cv::imread((gun_dir.path() + "/" + filename).toLocal8Bit().toStdString());
            if(p_img.empty()) return;
#if BPIX == 4
            if (p_img.channels() == 3)
                cv::cvtColor(p_img, p_img, cv::COLOR_BGR2BGRA);
#endif
            // this->weapons.append(RecognizeObject(gun_name, p_img, 0, 16));
            // 由原来枪械图片识别改为背包枪械名字识别
            this->weapons.append(RecognizeObject(gun_name, p_img, 0)); // guns don't need id
        }
    } else return;

    QDir pose_dir(resource_path + "/pose");
    if(pose_dir.exists()) {
        QStringList filters;
        filters << "*.png";
        QStringList p = pose_dir.entryList(filters, QDir::Files|QDir::Readable, QDir::Name);
        for(int i=0; i < p.size(); i++) {
            QString filename = p[i];
            QString p_name;
            int index = filename.indexOf('.');
            if(index == -1) p_name = filename;
            else {
                p_name = filename.left(index);
            }
            cv::Mat p_img = cv::imread((pose_dir.path() + "/" + filename).toLocal8Bit().toStdString());
            if(p_img.empty()) return;
#if BPIX == 4
            if (p_img.channels() == 3)
                cv::cvtColor(p_img, p_img, cv::COLOR_BGR2BGRA);
#endif
            this->poses.append(RecognizeObject(p_name, p_img, p_name.toInt()));
        }
    } else return;

    qDebug() << "Pose init success!";

    QDir scope_dir(resource_path + "/scope");
    if(scope_dir.exists()) {
        QStringList filters;
        filters << "*.png";
        QStringList p = scope_dir.entryList(filters, QDir::Files|QDir::Readable, QDir::Name);
        for(int i=0; i < p.size(); i++) {
            QString filename = p[i];
            QString p_name;
            int index = filename.indexOf('.');
            if(index == -1) p_name = filename;
            else {
                p_name = filename.left(index);
            }

            int id = 0;
            if(p_name.indexOf('_') == -1) {
                id = p_name.toInt();
            } else {
                id = p_name.left(p_name.indexOf('_')).toInt();
            }
            cv::Mat p_img = cv::imread((scope_dir.path() + "/" + filename).toLocal8Bit().toStdString());
            if(p_img.empty()) return;
#if BPIX == 4
            if (p_img.channels() == 3)
                cv::cvtColor(p_img, p_img, cv::COLOR_BGR2BGRA);
#endif
            this->scopes.append(RecognizeObject(p_name, p_img, id)); // index 0 is ignored when saving to lua
        }
    } else return;

    qDebug() << "Scope init success!";

    QDir attachs1(resource_path + "/attachments/1");
    if(attachs1.exists()) {
        QStringList filters;
        filters << "*.png";
        QStringList p = attachs1.entryList(filters, QDir::Files|QDir::Readable, QDir::Name);
        for(int i=0; i < p.size(); i++) {
            QString filename = p[i];
            QString p_name;
            int index = filename.indexOf('.');
            if(index == -1) p_name = filename;
            else {
                p_name = filename.left(index);
            }

            int id = 0;
            if(p_name.indexOf('_') == -1) {
                id = p_name.toInt();
            } else {
                id = p_name.left(p_name.indexOf('_')).toInt();
            }
            cv::Mat p_img = cv::imread((attachs1.path() + "/" + filename).toLocal8Bit().toStdString());
            if(p_img.empty()) return;
#if BPIX == 4
            if (p_img.channels() == 3)
                cv::cvtColor(p_img, p_img, cv::COLOR_BGR2BGRA);
#endif
            this->attachment1s.append(RecognizeObject(p_name, p_img, id)); // index 0 is needed, in lua the first item's index is 1
        }
    } else return;

    qDebug() << "a1 init success!";

    QDir attachs2(resource_path + "/attachments/2");
    if(attachs2.exists()) {
        QStringList filters;
        filters << "*.png";
        QStringList p = attachs2.entryList(filters, QDir::Files|QDir::Readable, QDir::Name);
        for(int i=0; i < p.size(); i++) {
            QString filename = p[i];
            QString p_name;
            int index = filename.indexOf('.');
            if(index == -1) p_name = filename;
            else {
                p_name = filename.left(index);
            }

            int id = 0;
            if(p_name.indexOf('_') == -1)
            {
                id = p_name.toInt();
            } else {
                id = p_name.left(p_name.indexOf('_')).toInt();
            }
            cv::Mat p_img = cv::imread((attachs2.path() + "/" + filename).toLocal8Bit().toStdString());
            if(p_img.empty()) return;
#if BPIX == 4
            if (p_img.channels() == 3)
                cv::cvtColor(p_img, p_img, cv::COLOR_BGR2BGRA);
#endif
            this->attachment2s.append(RecognizeObject(p_name, p_img, id)); // index 0 is needed, in lua the first item's index is 1
        }
    } else return;

    qDebug() << "a2 init success!";

    QDir attachs4(resource_path + "/attachments/4");
    if(attachs4.exists()) {
        QStringList filters;
        filters << "*.png";
        QStringList p = attachs4.entryList(filters, QDir::Files|QDir::Readable, QDir::Name);
        for(int i=0; i < p.size(); i++) {
            QString filename = p[i];
            QString p_name;
            int index = filename.indexOf('.');
            if(index == -1) p_name = filename;
            else {
                p_name = filename.left(index);
            }

            int id = 0;
            if(p_name.indexOf('_') == -1)
            {
                id = p_name.toInt();
            } else {
                id = p_name.left(p_name.indexOf('_')).toInt();
            }
            cv::Mat p_img = cv::imread((attachs4.path() + "/" + filename).toLocal8Bit().toStdString());
            if(p_img.empty()) return;
#if BPIX == 4
            if (p_img.channels() == 3)
                cv::cvtColor(p_img, p_img, cv::COLOR_BGR2BGRA);
#endif
            this->attachment4s.append(RecognizeObject(p_name, p_img, id)); // index 0 is needed, in lua the first item's index is 1
        }
    } else return;

    qDebug() << "a4 init success!";

    // 背包数字根据height分辨率不同选择不同的图标
    QString bpp = resource_path + "/bp/bp1.png";
    cv::Mat bpp_img = cv::imread(bpp.toLocal8Bit().toStdString());
    if(bpp_img.empty()) return;
    this->bps.append(RecognizeObject("bp1", bpp_img, 1));

    bpp = resource_path + "/bp/bp2.png";
    bpp_img = cv::imread(bpp.toLocal8Bit().toStdString());
    if(bpp_img.empty()) return;
    this->bps.append(RecognizeObject("bp2", bpp_img, 2));

    QFile f(":/rec.lua");
    if(f.open(QIODevice::ReadOnly|QIODevice::Text)) {
        this->luaCode = f.readAll();
        f.close();
    }

    this->init_success = true;
}

Recognizer *Recognizer::getInstance()
{
    static Recognizer recogInstance(NULL);
    return &recogInstance;
}

Recognizer::~Recognizer()
{
    this->stop();
    delete this->pthread;
}

void Recognizer::start()
{
    if (this->isrunning.exchange(true))
        return;

    this->heldGameKeys = 0;
    if (!this->pthread) {
        this->pthread = new QThread();
        this->moveToThread(this->pthread);
        connect(this->pthread, &QThread::started, this, &Recognizer::recognizeLoop);
    }
    this->pthread->start();
}

void Recognizer::stop()
{
    if (!this->isrunning.exchange(false))
        return;

    this->pthread->quit();
    this->pthread->wait();
    this->gamePresses.clear();
}

void Recognizer::setFPS(int fps)
{
    this->fps = fps;
}

void Recognizer::requestPoseReset()
{
    if (this->isrunning) {
        this->resetPoseRequested = true;
    } else {
        this->resetPoseRequested = false;
        this->setPose(Standing);
        this->publishState();
    }
}

bool Recognizer::isBagOpen(cv::Mat &screen)
{
    if(this->bps.size() < 2) return false;

    cv::Mat bp1 = CVUtils::cropMat(screen, this->bp1_x, this->bp1_y, this->bp_width, this->bp_height);
    cv::Mat bp2 = CVUtils::cropMat(screen, this->bp2_x, this->bp2_y, this->bp_width, this->bp_height);

    int d1 = CVUtils::HammingDistance(CVUtils::pHash(bp1), this->bps.at(0).phash);
    int d2 = CVUtils::HammingDistance(CVUtils::pHash(bp2), this->bps.at(1).phash);
    if (screen.cols != 1920) {
        this->bag1 = d1 < 10;
        this->bag2 = d2 < 10;
    } else {
        this->bag1 = d1 < 6;
        this->bag2 = d2 < 6;
    }
    return this->bag1 || this->bag2;
}

int Recognizer::weaponNameRecognize(cv::Mat &screen, int x, int y, int width, int height)
{

    cv::Mat w = CVUtils::cropMat(screen, x, y, width, height);

    CVUtils::to_black_white_above200(w, false);

    QString hash1 = CVUtils::pHash(w);

    int windex = -1;

    int d1 = 8;

    int len = this->weapons.size();
    for(int i=0; i<len; i++) {
        QString phash = this->weapons.at(i).phash;
        int d = CVUtils::HammingDistance(phash, hash1);
        if(d < d1) {
            windex = i;
            d1 = d;
        }
    }
    return windex;
}

void Recognizer::scopeRecognize(cv::Mat &screen, bool updateSlot1, bool updateSlot2)
{
    cv::Mat w1scope = CVUtils::cropMat(screen, this->w1scope_x, this->w1scope_y, this->w1scope_width, this->w1scope_height);
    cv::Mat w2scope = CVUtils::cropMat(screen, this->w2scope_x, this->w2scope_y, this->w2scope_width, this->w2scope_height);

    CVUtils::to_black_white(w1scope, false);
    CVUtils::to_black_white(w2scope, false);

    QString hash1 = CVUtils::pHash(w1scope);
    QString hash2 = CVUtils::pHash(w2scope);

    int len = this->scopes.size();

    int d1 = 20;
    int d2 = 20;

    for(int i=0; i<len; i++) {
        int d;

        d = CVUtils::HammingDistance(hash1, this->scopes.at(i).phash);
        if(updateSlot1 && d < 15 && d <= d1) {
            d1 = d;
            this->w1scope = this->scopes.at(i).id;
        }

        d = CVUtils::HammingDistance(hash2, this->scopes.at(i).phash);
        if(updateSlot2 && d < 15 && d <= d2) {
            d2 = d;
            this->w2scope = this->scopes.at(i).id;
        }
    }

}

void Recognizer::attachRecognize(cv::Mat &screen, bool updateSlot1, bool updateSlot2)
{
    cv::Mat a11 = CVUtils::cropMat(screen, this->w1a1_x, this->w1a1_y, this->w1a1_width, this->w1a1_height);
    CVUtils::to_black_white(a11, false);
    QString hash11 = CVUtils::pHash(a11);

    cv::Mat a21 = CVUtils::cropMat(screen, this->w2a1_x, this->w2a1_y, this->w2a1_width, this->w2a1_height);
    CVUtils::to_black_white(a21, false);
    QString hash21 = CVUtils::pHash(a21);

    cv::Mat a12 = CVUtils::cropMat(screen, this->w1a2_x, this->w1a2_y, this->w1a2_width, this->w1a2_height);
    CVUtils::to_black_white(a12, false);
    QString hash12 = CVUtils::pHash(a12);

    cv::Mat a22 = CVUtils::cropMat(screen, this->w2a2_x, this->w2a2_y, this->w2a2_width, this->w2a2_height);
    CVUtils::to_black_white(a22, false);
    QString hash22 = CVUtils::pHash(a22);

    cv::Mat a14 = CVUtils::cropMat(screen, this->w1a4_x, this->w1a4_y, this->w1a4_width, this->w1a4_height);
    CVUtils::to_black_white(a14, false);
    QString hash14 = CVUtils::pHash(a14);

    cv::Mat a24 = CVUtils::cropMat(screen, this->w2a4_x, this->w2a4_y, this->w2a4_width, this->w2a4_height);
    CVUtils::to_black_white(a24, false);
    QString hash24 = CVUtils::pHash(a24);

    int d1 = 20;
    int d2 = 20;

    for(int i=0; i<this->attachment1s.size(); i++) {
        int d = CVUtils::HammingDistance(hash11, this->attachment1s.at(i).phash);

        if(updateSlot1 && d < d1) {
            d1 = d;
            this->w1a1 = this->attachment1s.at(i).id;
        }
        d = CVUtils::HammingDistance(hash21, this->attachment1s.at(i).phash);
        if(updateSlot2 && d < d2) {
            d2 = d;
            this->w2a1 = this->attachment1s.at(i).id;
        }
    }

    d1 = 15;
    d2 = 15;

    for(int i=0; i<this->attachment2s.size(); i++) {
        int d = CVUtils::HammingDistance(hash12, this->attachment2s.at(i).phash);
        if(updateSlot1 && d < d1) {
            d1 = d;
            this->w1a2 = this->attachment2s.at(i).id;
        }

        d = CVUtils::HammingDistance(hash22, this->attachment2s.at(i).phash);
        if(updateSlot2 && d < d2) {
            d2 = d;
            this->w2a2 = this->attachment2s.at(i).id;
        }
    }

    d1 = 15;
    d2 = 15;

    for(int i=0; i<this->attachment4s.size(); i++) {
        int d = CVUtils::HammingDistance(hash14, this->attachment4s.at(i).phash);
        if(updateSlot1 && d < d1) {
            d1 = d;
            this->w1a4 = this->attachment4s.at(i).id;
        }

        d = CVUtils::HammingDistance(hash24, this->attachment4s.at(i).phash);
        if(updateSlot2 && d < d2) {
            d2 = d;
            this->w2a4 = this->attachment4s.at(i).id;
        }
    }

}

bool Recognizer::saveLua()
{
    QSaveFile f(QDir::temp().absolutePath() + "/" + GlobalStatic::rec_name);
    if(f.open(QIODevice::WriteOnly)) {
        f.write((this->luaCode.arg(this->rweapon)
                 .arg(this->rpose)
                 .arg(this->rscope)
                 .arg(this->rattachment1)
                 .arg(this->rattachment2)
                 .arg(this->rattachment3)
                 .arg(this->rattachment4))
                 .arg(this->rx)
                 .arg(this->ry).toLocal8Bit());
        return f.commit();
    }
    return false;
}

void Recognizer::printLua()
{
    qDebug() << (this->luaCode.arg(this->rweapon)
                .arg(this->rpose)
                .arg(this->rx)
                .arg(this->ry)
                .arg(this->rscope)
                .arg(this->rattachment1)
                .arg(this->rattachment2)
                .arg(this->rattachment3)
                .arg(this->rattachment4));
}

void Recognizer::syncActiveWeapon()
{
    const bool firstSlot = this->currentweapon == 1;
    const QString &weapon = firstSlot ? this->weapon1 : this->weapon2;
    const int scope = firstSlot ? this->w1scope : this->w2scope;
    const int a1 = firstSlot ? this->w1a1 : this->w2a1;
    const int a2 = firstSlot ? this->w1a2 : this->w2a2;
    const int a4 = firstSlot ? this->w1a4 : this->w2a4;
    if (this->rweapon != weapon || this->rscope != scope || this->rattachment1 != a1
        || this->rattachment2 != a2 || this->rattachment4 != a4) {
        this->rweapon = weapon;
        this->rscope = scope;
        this->rattachment1 = a1;
        this->rattachment2 = a2;
        this->rattachment4 = a4;
        this->needupdate = true;
    }
}

void Recognizer::selectWeapon(int slot)
{
    this->currentweapon = slot;
    this->syncActiveWeapon();
}

void Recognizer::setPose(Pose pose)
{
    if (this->rpose != pose) {
        this->rpose = pose;
        this->needupdate = true;
    }
}

void Recognizer::publishState()
{
    if (this->needupdate && this->saveLua())
        this->needupdate = false;

    emit updateView(this->w1_img, this->w1scope, this->w1a1, this->w1a2, this->w1a4,
                    this->w2_img, this->w2scope, this->w2a1, this->w2a2, this->w2a4,
                    this->rpose, this->currentweapon);
}

void Recognizer::clearInventoryConfirmation()
{
    this->previousInventoryWeapon1 = -1;
    this->previousInventoryWeapon2 = -1;
}

bool Recognizer::doRecognize(cv::Mat &screen)
{
    if (!this->isBagOpen(screen)) {
        this->clearInventoryConfirmation();
        return false;
    }

    const int w1 = this->bag1
        ? weaponNameRecognize(screen, this->w1_x, this->w1_y, this->w1_width, this->w1_height)
        : -1;
    const int w2 = this->bag2
        ? weaponNameRecognize(screen, this->w2_x, this->w2_y, this->w2_width, this->w2_height)
        : -1;

    // Confirm each weapon slot on two consecutive inventory frames.
    const bool updateSlot1 = w1 >= 0 && w1 == this->previousInventoryWeapon1;
    const bool updateSlot2 = w2 >= 0 && w2 == this->previousInventoryWeapon2;
    this->previousInventoryWeapon1 = w1;
    this->previousInventoryWeapon2 = w2;

    if (updateSlot1) {
        this->w1_img = this->weapons.at(w1).gray_img;
        this->weapon1 = this->weapons.at(w1).name;
    }

    if (updateSlot2) {
        this->w2_img = this->weapons.at(w2).gray_img;
        this->weapon2 = this->weapons.at(w2).name;
    }

    if (updateSlot1 || updateSlot2) {
        scopeRecognize(screen, updateSlot1, updateSlot2);
        attachRecognize(screen, updateSlot1, updateSlot2);
        this->syncActiveWeapon();
    }

    return w1 >= 0 || w2 >= 0 || (this->bag1 && this->bag2);
}

namespace {
constexpr int keyboardPollMs = 10;
constexpr int inventoryTimeoutMs = 1200;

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

void Recognizer::postGameKey(unsigned virtualKey, bool released)
{
    if (!this->isrunning)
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
        this->heldGameKeys &= ~key;
        return;
    }
    if (this->heldGameKeys & key)
        return;
    this->heldGameKeys |= key;

    if ((key & (AltKey | ShiftKey))
        || (key == InventoryKey && (this->heldGameKeys & (AltKey | ShiftKey)))
        || (key == CrouchKey && (this->heldGameKeys & AltKey)))
        return;

    const auto window = reinterpret_cast<quintptr>(GetForegroundWindow());
    QMutexLocker lock(&this->pressesMutex);
    this->gamePresses.append({window, key});
}

void Recognizer::setInputStatus(const QString &status)
{
    if (this->inputStatus != status) {
        this->inputStatus = status;
        emit inputStatusChanged(status);
    }
}

void Recognizer::stopInventoryScan()
{
    this->inventoryDeadline = 0;
    this->clearInventoryConfirmation();
}

void Recognizer::applyGameKeys(unsigned pressed, qint64 now)
{
    if (pressed & EscapeKey) {
        if (this->inventoryDeadline)
            this->setInputStatus(tr("背包截图已停止"));
        this->stopInventoryScan();
    } else if (pressed & InventoryKey) {
        if (this->inventoryDeadline > now) {
            this->stopInventoryScan();
            this->setInputStatus(tr("背包截图已停止"));
        } else {
            this->clearInventoryConfirmation();
            this->inventoryDeadline = now + inventoryTimeoutMs;
            this->nextCapture = now;
            this->setInputStatus(tr("收到 Tab，正在截图"));
        }
    }

    if (pressed & CrouchKey)
        this->setPose(this->rpose == Crouching ? Standing : Crouching);
    if (pressed & ProneKey)
        this->setPose(this->rpose == Prone ? Standing : Prone);
    if (pressed & FirstWeaponKey)
        this->selectWeapon(1);
    if (pressed & SecondWeaponKey)
        this->selectWeapon(2);
}

void Recognizer::recognizeLoop()
{
    this->stopInventoryScan();
    this->publishState();
    this->inputStatus.clear();
    this->setInputStatus(tr("等待 PUBG 切到前台"));
    QElapsedTimer clock;
    clock.start();

    qint64 nextLuaRetry = 0;
    HWND lastWindow = nullptr;
    bool pubgForeground = false;
    while (this->isrunning) {
        const qint64 now = clock.elapsed();
        const HWND window = GetForegroundWindow();

        if (this->resetPoseRequested.exchange(false)) {
            this->setPose(Standing);
            this->publishState();
        }

        if (window != lastWindow) {
            this->stopInventoryScan();
            lastWindow = window;
            pubgForeground = window && isPubgWindow(window);
            this->setInputStatus(pubgForeground ? tr("已连接 PUBG，按 Tab 识别背包")
                                               : tr("等待 PUBG 切到前台"));
        }

        QVector<GamePress> presses;
        {
            QMutexLocker lock(&this->pressesMutex);
            presses.swap(this->gamePresses);
        }
        for (const GamePress &press : presses) {
            if (pubgForeground && press.window == reinterpret_cast<quintptr>(window)) {
                this->applyGameKeys(press.key, now);
                this->publishState();
            }
        }

        if (this->inventoryDeadline && now >= this->inventoryDeadline) {
            this->stopInventoryScan();
            this->setInputStatus(tr("背包截图已停止"));
        }

        if (pubgForeground && this->inventoryDeadline && now >= this->nextCapture) {
            this->nextCapture = now + 1000 / qMax(1, this->fps.load());
            cv::Mat screen = CVUtils::screenShot();
            if (GetForegroundWindow() != window) {
                this->stopInventoryScan();
            } else if (!screen.empty()) {
                if (this->screen_width == screen.cols && this->screen_height == screen.rows) {
                    if (this->doRecognize(screen)) {
                        this->inventoryDeadline = clock.elapsed() + inventoryTimeoutMs;
                        this->setInputStatus(tr("已匹配背包"));
                    } else {
                        this->setInputStatus(tr("正在截图，等待匹配背包"));
                    }
                    this->publishState();
                } else {
                    this->clearInventoryConfirmation();
                    this->setInputStatus(tr("截图分辨率 %1×%2，识别模板 %3×%4")
                                         .arg(screen.cols).arg(screen.rows)
                                         .arg(this->screen_width).arg(this->screen_height));
                }
            }
        }

        if (this->needupdate && now >= nextLuaRetry) {
            nextLuaRetry = now + 100;
            this->needupdate = !this->saveLua();
        }
        QThread::msleep(keyboardPollMs);
    }
}

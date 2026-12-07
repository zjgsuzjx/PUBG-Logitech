#ifndef RECOGNIZEOBJECT_H
#define RECOGNIZEOBJECT_H

#include <QString>
#include <opencv2/core.hpp>

class RecognizeObject
{
public:
    RecognizeObject(const QString &name, cv::Mat &image, int id);

    QString name;
    QString phash;
    int id;
};

#endif

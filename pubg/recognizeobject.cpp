#include "recognizeobject.h"
#include "cvutils.h"

RecognizeObject::RecognizeObject(const QString &name, cv::Mat &image, int id)
    : name(name), phash(CVUtils::pHash(image)), id(id)
{
}

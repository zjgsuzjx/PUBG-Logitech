#ifndef APPFILES_H
#define APPFILES_H

#include <QJsonObject>
#include <QString>

namespace AppFiles {
QString resource(const QString &name);
QString temporary(const QString &name);
QByteArray read(const QString &path);
QJsonObject readJson(const QString &path, QString *error = nullptr);
QString write(const QString &path, const QByteArray &data);
QString writeJson(const QString &path, const QJsonObject &object);
}

#endif

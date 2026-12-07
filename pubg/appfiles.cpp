#include "appfiles.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

QString AppFiles::resource(const QString &name)
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("resource/") + name);
}

QString AppFiles::temporary(const QString &name)
{
    return QDir::temp().filePath(name);
}

QByteArray AppFiles::read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

QJsonObject AppFiles::readJson(const QString &path, QString *error)
{
    if (error)
        error->clear();

    QFile file(path);
    if (!file.exists())
        return {};
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return {};
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (error && !document.isObject()) {
        *error = parseError.error != QJsonParseError::NoError
            ? parseError.errorString() : QCoreApplication::translate("AppFiles", "需要 JSON 对象");
    }
    return document.object();
}

QString AppFiles::write(const QString &path, const QByteArray &data)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit())
        return file.errorString();
    return {};
}

QString AppFiles::writeJson(const QString &path, const QJsonObject &object)
{
    return write(path, QJsonDocument(object).toJson());
}

#ifndef WEAPONCONFIG_H
#define WEAPONCONFIG_H

#include "componentlabels.h"

#include <QJsonObject>
#include <QList>
#include <QStringList>

class WeaponConfig
{
public:
    explicit WeaponConfig(const QJsonObject &values = {});

    QString multiplier(Component component, int id) const;
    void setMultiplier(Component component, int id, const QString &value);
    void clear();

    QString validationError() const;
    QString toLuaCode(const QString &name, const QString &luaTemplate) const;
    QJsonObject toJsonObject() const;

    QString speed;
    QString max;
    QString ballistic;

private:
    QJsonObject source;
    QList<QStringList> multipliers;
};

#endif

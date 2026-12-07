#include "weaponconfig.h"

#include "utils.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QRegularExpression>
#include <QtMath>

namespace {
const Component components[] = {Component::Scope, Component::Muzzle, Component::Grip, Component::Stock, Component::Pose};
const char *keys[] = {"scope_sensitive", "a1_sensitive", "a2_sensitive", "a4_sensitive", "pose_sensitive"};

QString numberText(const QJsonValue &value)
{
    return value.isDouble() ? QString::number(value.toDouble(), 'g', 16) : value.toString().trimmed();
}

QString tr(const char *message)
{
    return QCoreApplication::translate("WeaponConfig", message);
}

bool positiveInteger(const QString &text)
{
    bool ok;
    const int value = text.toInt(&ok);
    return ok && value > 0;
}

bool parseBallistic(const QString &text, QStringList *normalized = nullptr)
{
    // Older profiles can include extra numeric columns and trailing commas in each row.
    static const QRegularExpression row(QStringLiteral(
        R"(\s*\{\s*(\d+)\s*,\s*([+-]?(?:\d+(?:\.\d*)?|\.\d+))(?:\s*,\s*[+-]?(?:\d+(?:\.\d*)?|\.\d+))*\s*,?\s*\}\s*)"));
    int previous = 0;
    int offset = 0;
    while (offset < text.size()) {
        const auto match = row.match(text, offset, QRegularExpression::NormalMatch,
                                     QRegularExpression::AnchoredMatchOption);
        if (!match.hasMatch())
            return false;
        bool ok;
        const int bullet = match.captured(1).toInt(&ok);
        if (!ok || bullet <= previous)
            return false;
        const double displacement = match.captured(2).toDouble(&ok);
        if (!ok || !qIsFinite(displacement))
            return false;
        if (normalized)
            normalized->append(QStringLiteral("{%1,%2}").arg(bullet).arg(displacement, 0, 'g', 16));
        previous = bullet;
        offset = match.capturedEnd();
        if (offset < text.size() && text.at(offset++) != QLatin1Char(','))
            return false;
    }
    return previous > 0;
}
}

WeaponConfig::WeaponConfig(const QJsonObject &values) : source(values)
{
    for (const auto component : components) {
        const auto array = values.value(QLatin1String(keys[static_cast<int>(component)])).toArray();
        QStringList entries;
        for (int index = 0; index < componentCount(component); ++index) {
            const auto text = numberText(array.at(index));
            entries.append(text.isEmpty() ? QStringLiteral("1.0") : text);
        }
        multipliers.append(entries);
    }
    speed = numberText(values.value(QStringLiteral("speed")));
    max = numberText(values.value(QStringLiteral("max")));
    ballistic = values.value(QStringLiteral("ballistic")).toString().trimmed();
}

QString WeaponConfig::multiplier(Component component, int id) const
{
    return multipliers.at(static_cast<int>(component)).value(id - firstComponentId(component));
}

void WeaponConfig::setMultiplier(Component component, int id, const QString &text)
{
    auto &entries = multipliers[static_cast<int>(component)];
    const int index = id - firstComponentId(component);
    if (index >= 0 && index < entries.size())
        entries[index] = text.trimmed().isEmpty() ? QStringLiteral("1.0") : text.trimmed();
}

void WeaponConfig::clear()
{
    speed.clear();
    max.clear();
    ballistic.clear();
    for (auto &entries : multipliers)
        for (auto &entry : entries)
            entry = QStringLiteral("1.0");
}

QString WeaponConfig::validationError() const
{
    for (const auto component : components) {
        const auto &entries = multipliers.at(static_cast<int>(component));
        for (int index = 0; index < entries.size(); ++index) {
            bool ok;
            const double value = entries.at(index).toDouble(&ok);
            if (!ok || !qIsFinite(value) || value < 0)
                return tr("「%1」的倍率必须是非负数字。").arg(componentLabel(component, index + firstComponentId(component)));
        }
    }
    if (speed.isEmpty() && max.isEmpty() && ballistic.isEmpty())
        return {};
    if (!positiveInteger(speed) || !positiveInteger(max))
        return tr("射击间隔和最大弹量必须是正整数。");
    if (!parseBallistic(ballistic))
        return tr("弹道应填写为 {起始弹序, 位移}，各段用逗号分隔，起始弹序须递增。");
    return {};
}

QString WeaponConfig::toLuaCode(const QString &name, const QString &luaTemplate) const
{
    if (ballistic.isEmpty() || !validationError().isEmpty())
        return {};
    const auto values = [this](Component component) {
        QStringList normalized;
        for (const auto &text : multipliers.at(static_cast<int>(component)))
            normalized.append(QString::number(text.toDouble(), 'g', 16));
        return normalized.join(QLatin1Char(','));
    };
    QStringList rows;
    parseBallistic(ballistic, &rows);
    return luaTemplate.arg(Utils::toLuaUnicode(name), values(Component::Pose), values(Component::Scope),
                           values(Component::Muzzle), values(Component::Grip), values(Component::Stock),
                           QString::number(speed.toInt()), QString::number(max.toInt()), rows.join(QStringLiteral(",\n")));
}

QJsonObject WeaponConfig::toJsonObject() const
{
    auto object = source;
    for (const auto component : components) {
        const auto index = static_cast<int>(component);
        object.insert(QLatin1String(keys[index]), QJsonArray::fromStringList(multipliers.at(index)));
    }
    object.insert(QStringLiteral("speed"), speed);
    object.insert(QStringLiteral("max"), max);
    object.insert(QStringLiteral("ballistic"), ballistic);
    return object;
}

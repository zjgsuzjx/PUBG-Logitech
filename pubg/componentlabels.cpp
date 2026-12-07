#include "componentlabels.h"

#include <QCoreApplication>
#include <QStringList>

namespace {
QStringList labels(Component component)
{
    const auto tr = [](const char *text) { return QCoreApplication::translate("Components", text); };
    switch (component) {
    case Component::Scope:
        return {tr("无"), tr("红点"), tr("全息"), tr("二倍镜"), tr("三倍镜"), tr("四倍镜"), tr("六倍镜")};
    case Component::Muzzle:
        return {tr("无"), tr("补偿器"), tr("消焰器"), tr("消音器"), tr("制退器")};
    case Component::Grip:
        return {tr("无"), tr("垂直"), tr("三角"), tr("轻型"), tr("激光"), tr("拇指"), tr("半截")};
    case Component::Stock:
        return {tr("无"), tr("枪托"), tr("重型枪托")};
    case Component::Pose:
        return {tr("蹲姿"), tr("站姿"), tr("趴姿")};
    }
    return {};
}
}

int firstComponentId(Component component)
{
    return component == Component::Pose ? 1 : 0;
}

int componentCount(Component component)
{
    return labels(component).size();
}

QString componentLabel(Component component, int id)
{
    return labels(component).value(id - firstComponentId(component), QStringLiteral("—"));
}

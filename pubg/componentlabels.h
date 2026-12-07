#ifndef COMPONENTLABELS_H
#define COMPONENTLABELS_H

#include <QString>

enum class Component { Scope, Muzzle, Grip, Stock, Pose };

QString componentLabel(Component component, int id);
int componentCount(Component component);
int firstComponentId(Component component);

#endif

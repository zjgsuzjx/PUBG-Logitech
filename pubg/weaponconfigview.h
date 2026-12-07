#ifndef WEAPONCONFIGVIEW_H
#define WEAPONCONFIGVIEW_H

#include "weaponconfig.h"

#include <QMap>
#include <QWidget>

class QComboBox;
class QLineEdit;

namespace Ui { class WeaponConfigView; }

class WeaponConfigView : public QWidget
{
    Q_OBJECT

public:
    explicit WeaponConfigView(QWidget *parent = nullptr);
    ~WeaponConfigView() override;

private:
    struct MultiplierEditor {
        Component component;
        QComboBox *choice;
        QLineEdit *field;
        int id;
    };

    void selectWeapon(int index);
    void showWeapon();
    void saveEditor();
    void saveProfiles();
    QString writeLua() const;

    Ui::WeaponConfigView *ui;
    QMap<QString, WeaponConfig> profiles;
    QList<MultiplierEditor> editors;
    QJsonObject configuration;
    QString currentWeapon;
    QString luaTemplate;
};

#endif

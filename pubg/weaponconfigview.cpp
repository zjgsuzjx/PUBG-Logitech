#include "weaponconfigview.h"
#include "ui_weaponconfigview.h"

#include "appfiles.h"
#include "globalstatic.h"

#include <QDir>
#include <QFileInfo>
#include <QIntValidator>
#include <QSet>

WeaponConfigView::WeaponConfigView(QWidget *parent)
    : QWidget(parent), ui(new Ui::WeaponConfigView)
{
    ui->setupUi(this);
    ui->lineEdit_speed->setValidator(new QIntValidator(1, INT_MAX, this));
    ui->lineEdit_max->setValidator(new QIntValidator(1, INT_MAX, this));

    QString loadError;
    configuration = AppFiles::readJson(AppFiles::resource(QStringLiteral("weapon.json")), &loadError);
    luaTemplate = QString::fromUtf8(AppFiles::read(QStringLiteral(":/weapon.lua")));
    QSet<QString> names;
    const QDir resourceDir(AppFiles::resource(QString()));
    for (const auto &resolution : resourceDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QDir guns(resourceDir.filePath(resolution + QStringLiteral("/gun")));
        for (const auto &file : guns.entryInfoList({QStringLiteral("*.png")}, QDir::Files))
            names.insert(file.completeBaseName());
    }
    for (auto entry = configuration.constBegin(); entry != configuration.constEnd(); ++entry) {
        if (entry.value().isObject())
            names.insert(entry.key());
    }
    names.remove(QStringLiteral("none"));
    QStringList sortedNames = names.values();
    sortedNames.sort(Qt::CaseInsensitive);
    for (const auto &name : sortedNames) {
        profiles.insert(name, WeaponConfig(configuration.value(name).toObject()));
        ui->comboBox_weapon->addItem(name.toUpper(), name);
    }

    editors = {
        {Component::Scope, ui->comboBox_scope, ui->lineEdit_scope, 0},
        {Component::Muzzle, ui->comboBox_attach1, ui->lineEdit_attach1, 0},
        {Component::Grip, ui->comboBox_attach2, ui->lineEdit_attach2, 0},
        {Component::Stock, ui->comboBox_attach4, ui->lineEdit_attach4, 0},
        {Component::Pose, ui->comboBox_pose, ui->lineEdit_pose, 1}
    };
    for (int index = 0; index < editors.size(); ++index) {
        auto &editor = editors[index];
        const int end = editor.id + componentCount(editor.component);
        for (int id = editor.id; id < end; ++id)
            editor.choice->addItem(componentLabel(editor.component, id), id);

        connect(editor.choice, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this, index](int choice) {
            auto selected = profiles.find(currentWeapon);
            if (choice < 0 || selected == profiles.end())
                return;

            auto &editor = editors[index];
            selected.value().setMultiplier(editor.component, editor.id, editor.field->text());
            editor.id = editor.choice->itemData(choice).toInt();
            editor.field->setText(selected.value().multiplier(editor.component, editor.id));
        });
    }

    connect(ui->comboBox_weapon, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &WeaponConfigView::selectWeapon);
    connect(ui->pushButton_save, &QPushButton::clicked, this, &WeaponConfigView::saveProfiles);
    connect(ui->pushButton_delete, &QPushButton::clicked, this, [this] {
        auto weapon = profiles.find(currentWeapon);
        if (weapon == profiles.end())
            return;
        weapon.value().clear();
        showWeapon();
        ui->weaponStatus->setText(tr("已清空 %1，保存后生效。").arg(currentWeapon));
    });

    if (profiles.isEmpty()) {
        ui->weaponSelectCard->setEnabled(false);
        ui->attachmentCard->setEnabled(false);
        ui->ballisticCard->setEnabled(false);
        ui->pushButton_save->setEnabled(false);
        ui->pushButton_delete->setEnabled(false);
    }
    selectWeapon(ui->comboBox_weapon->currentIndex());
    if (!loadError.isEmpty()) {
        ui->weaponStatus->setText(tr("读取武器配置失败：%1").arg(loadError));
        return;
    }
    if (profiles.isEmpty()) {
        ui->weaponStatus->setText(tr("未找到武器配置，请检查 resource 目录。"));
        return;
    }
    const auto error = writeLua();
    if (!error.isEmpty())
        ui->weaponStatus->setText(tr("生成脚本失败：%1").arg(error));
}

WeaponConfigView::~WeaponConfigView()
{
    delete ui;
}

void WeaponConfigView::selectWeapon(int index)
{
    saveEditor();
    currentWeapon = ui->comboBox_weapon->itemData(index).toString();
    showWeapon();
}

void WeaponConfigView::showWeapon()
{
    const auto weapon = profiles.constFind(currentWeapon);
    if (weapon == profiles.cend())
        return;

    for (const auto &editor : editors)
        editor.field->setText(weapon.value().multiplier(editor.component, editor.id));
    ui->lineEdit_speed->setText(weapon.value().speed);
    ui->lineEdit_max->setText(weapon.value().max);
    ui->textEdit_ballistic->setPlainText(weapon.value().ballistic);
}

void WeaponConfigView::saveEditor()
{
    auto weapon = profiles.find(currentWeapon);
    if (weapon == profiles.end())
        return;

    for (const auto &editor : editors)
        weapon.value().setMultiplier(editor.component, editor.id, editor.field->text());
    weapon.value().speed = ui->lineEdit_speed->text().trimmed();
    weapon.value().max = ui->lineEdit_max->text().trimmed();
    weapon.value().ballistic = ui->textEdit_ballistic->toPlainText().trimmed();
}

QString WeaponConfigView::writeLua() const
{
    if (luaTemplate.isEmpty())
        return tr("找不到武器脚本模板。");

    QString script;
    for (auto weapon = profiles.constBegin(); weapon != profiles.constEnd(); ++weapon)
        script += weapon.value().toLuaCode(weapon.key(), luaTemplate);
    return AppFiles::write(AppFiles::temporary(GlobalStatic::weapon_name), script.toUtf8());
}

void WeaponConfigView::saveProfiles()
{
    saveEditor();
    auto updated = configuration;
    for (auto weapon = profiles.constBegin(); weapon != profiles.constEnd(); ++weapon) {
        const auto error = weapon.value().validationError();
        if (!error.isEmpty()) {
            ui->weaponStatus->setText(tr("%1：%2").arg(weapon.key(), error));
            const int index = ui->comboBox_weapon->findData(weapon.key());
            if (index >= 0)
                ui->comboBox_weapon->setCurrentIndex(index);
            return;
        }
        updated.insert(weapon.key(), weapon.value().toJsonObject());
    }
    const auto error = AppFiles::writeJson(AppFiles::resource(QStringLiteral("weapon.json")), updated);
    if (!error.isEmpty()) {
        ui->weaponStatus->setText(tr("保存失败：%1").arg(error));
        return;
    }
    configuration = updated;
    const auto scriptError = writeLua();
    ui->weaponStatus->setText(scriptError.isEmpty() ? tr("武器参数已保存。")
        : tr("参数已保存，生成脚本失败：%1。可再次保存以重试。").arg(scriptError));
}

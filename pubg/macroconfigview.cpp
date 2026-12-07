#include "macroconfigview.h"
#include "ui_macroconfigview.h"

#include "appfiles.h"
#include "globalstatic.h"
#include "loginet.h"
#include "utils.h"

#include <QFileDialog>
#include <QIntValidator>
#include <QLocale>

namespace {
QLocale numericLocale()
{
    auto locale = QLocale::c();
    locale.setNumberOptions(QLocale::RejectGroupSeparator);
    return locale;
}

QIntValidator *integerValidator(int minimum, int maximum, QObject *owner)
{
    auto *validator = new QIntValidator(minimum, maximum, owner);
    validator->setLocale(numericLocale());
    return validator;
}

QDoubleValidator *decimalValidator(double minimum, double maximum, int decimals, QObject *owner)
{
    auto *validator = new QDoubleValidator(minimum, maximum, decimals, owner);
    validator->setNotation(QDoubleValidator::StandardNotation);
    validator->setLocale(numericLocale());
    return validator;
}

QString luaPath(const QString &file)
{
    return Utils::toLuaUnicode(AppFiles::temporary(file));
}
}

MacroConfigView::MacroConfigView(QWidget *parent)
    : QWidget(parent), ui(new Ui::MacroConfigView), logiNet(new LogiNet(this))
{
    ui->setupUi(this);
    ui->lineEdit_offset->setValidator(integerValidator(-999, 999, this));
    ui->lineEdit_sleeptime->setValidator(integerValidator(1, 999, this));
    ui->lineEdit_ysensitive->setValidator(decimalValidator(0.01, 2.0, 2, this));
    ui->lineEdit_scopesensitive->setValidator(decimalValidator(0, 100.0, 1, this));
    ui->lineEdit_loginet->setValidator(integerValidator(1000, 65535, this));
    ui->lineEdit_scopesensitive->setToolTip(tr("此值仅记录游戏设置。使用垂直灵敏度调整实际效果。"));
    loadSettings();

    connect(ui->pushButton_apply, &QPushButton::clicked, this, &MacroConfigView::applySettings);
    connect(ui->pushButton_downloadmacro, &QPushButton::clicked, this, &MacroConfigView::exportScript);
    connect(ui->checkBox_loginet, &QCheckBox::clicked, this, &MacroConfigView::toggleNetwork);
}

MacroConfigView::~MacroConfigView()
{
    delete ui;
}

void MacroConfigView::loadSettings()
{
    QString loadError;
    settings = AppFiles::readJson(AppFiles::resource(QStringLiteral("config.json")), &loadError);
    const auto intSetting = [this](const char *key, int fallback, int low, int high) {
        return qBound(low, settings.value(QLatin1String(key)).toInt(fallback), high);
    };
    const int mode = intSetting("adsmode", 0, 0, 1);
    const int offset = intSetting("xbase", 0, -999, 999);
    const int sleep = intSetting("sleep", 10, 1, 999);
    const double scope = qBound(0.0, settings.value("scope_sensitive").toDouble(50.0), 100.0);
    const double storedSensitivity = settings.value("y_sensitive").toDouble(1.0);
    const double sensitivity = storedSensitivity <= 0 ? 1.0 : qBound(0.01, storedSensitivity, 2.0);
    const bool debug = settings.value("debug").toBool(false);
    settings.insert("adsmode", mode);
    settings.insert("xbase", offset);
    settings.insert("sleep", sleep);
    settings.insert("scope_sensitive", scope);
    settings.insert("y_sensitive", sensitivity);
    settings.insert("debug", debug);

    ui->comboBox_adsmode->setCurrentIndex(mode);
    ui->lineEdit_offset->setText(QString::number(offset));
    ui->lineEdit_sleeptime->setText(QString::number(sleep));
    ui->lineEdit_scopesensitive->setText(QString::number(scope, 'f', 1));
    ui->lineEdit_ysensitive->setText(QString::number(sensitivity, 'f', 2));
    ui->checkBox_debug->setChecked(debug);
    ui->lineEdit_sender->setText(settings.value("loginet_sender").toString(QStringLiteral("127.0.0.1")));
    ui->lineEdit_loginet->setText(QString::number(intSetting("loginet_port", 8787, 1000, 65535)));

    if (!loadError.isEmpty()) {
        ui->macroStatus->setText(tr("读取宏配置失败：%1").arg(loadError));
        return;
    }
    const auto scriptError = writeLua(settings);
    if (!scriptError.isEmpty())
        ui->macroStatus->setText(tr("生成配置脚本失败：%1").arg(scriptError));
}

QString MacroConfigView::writeLua(const QJsonObject &values) const
{
    const auto lua = QString::fromUtf8(AppFiles::read(QStringLiteral(":/configc_ghub.lua")));
    if (lua.isEmpty())
        return tr("找不到宏配置模板。");

    const auto script = lua.arg(
        luaPath(GlobalStatic::configc_name), luaPath(GlobalStatic::rec_name), luaPath(GlobalStatic::weapon_name),
        QString::number(values.value("sleep").toInt()),
        values.value("adsmode").toInt() == 0 ? QStringLiteral("HOLD") : QStringLiteral("CLICK"),
        QString::number(values.value("scope_sensitive").toDouble()),
        QString::number(values.value("y_sensitive").toDouble()),
        values.value("debug").toBool() ? QStringLiteral("true") : QStringLiteral("false"),
        QString::number(values.value("xbase").toInt()));
    return AppFiles::write(AppFiles::temporary(GlobalStatic::configc_name), script.toUtf8());
}

void MacroConfigView::applySettings()
{
    const auto fields = {ui->lineEdit_sleeptime, ui->lineEdit_scopesensitive,
                         ui->lineEdit_ysensitive, ui->lineEdit_offset};
    for (auto *field : fields) {
        if (!field->hasAcceptableInput()) {
            ui->macroStatus->setText(tr("请检查「%1」的数值。").arg(field->accessibleName()));
            field->setFocus();
            return;
        }
    }
    auto updated = settings;
    updated.insert("adsmode", ui->comboBox_adsmode->currentIndex());
    updated.insert("debug", ui->checkBox_debug->isChecked());
    updated.insert("xbase", ui->lineEdit_offset->text().toInt());
    updated.insert("scope_sensitive", ui->lineEdit_scopesensitive->text().toDouble());
    updated.insert("y_sensitive", ui->lineEdit_ysensitive->text().toDouble());
    updated.insert("sleep", ui->lineEdit_sleeptime->text().toInt());

    QHostAddress sender(ui->lineEdit_sender->text().trimmed());
    if (sender.protocol() != QAbstractSocket::IPv4Protocol || sender == QHostAddress::AnyIPv4
        || sender.isMulticast() || sender == QHostAddress::Broadcast
        || !ui->lineEdit_loginet->hasAcceptableInput()) {
        ui->macroStatus->setText(tr("请填写 LogiNet 来源 IPv4 地址和有效端口。"));
        return;
    }
    updated.insert("loginet_sender", sender.toString());
    updated.insert("loginet_port", ui->lineEdit_loginet->text().toInt());
    const auto error = AppFiles::writeJson(AppFiles::resource(QStringLiteral("config.json")), updated);
    if (!error.isEmpty()) {
        ui->macroStatus->setText(tr("保存失败：%1").arg(error));
        return;
    }
    settings = updated;
    const auto scriptError = writeLua(settings);
    ui->macroStatus->setText(scriptError.isEmpty() ? tr("设置已保存。重新激活 G HUB 配置后生效。")
        : tr("设置已保存，生成脚本失败：%1。可再次应用以重试。").arg(scriptError));
}

void MacroConfigView::exportScript()
{
    QFileDialog dialog(this, tr("导出脚本"), QString(), tr("Lua 脚本 (*.lua)"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix(QStringLiteral("lua"));
    dialog.selectFile(QStringLiteral("macro.lua"));
    if (dialog.exec() != QDialog::Accepted)
        return;

    const auto lua = QString::fromUtf8(AppFiles::read(QStringLiteral(":/macro_ghub.lua")));
    const auto error = lua.isEmpty() ? tr("找不到启动脚本模板。")
        : AppFiles::write(dialog.selectedFiles().constFirst(), lua.arg(luaPath(GlobalStatic::configc_name)).toUtf8());
    ui->macroStatus->setText(error.isEmpty() ? tr("启动脚本已导出。") : tr("导出失败：%1").arg(error));
}

void MacroConfigView::toggleNetwork(bool enabled)
{
    if (!enabled) {
        logiNet->stop();
        ui->lineEdit_loginet->setEnabled(true);
        ui->lineEdit_sender->setEnabled(true);
        ui->networkStatus->setText(tr("监听未启用"));
        return;
    }

    const QHostAddress sender(ui->lineEdit_sender->text().trimmed());
    if (sender.protocol() != QAbstractSocket::IPv4Protocol || sender == QHostAddress::AnyIPv4
        || sender.isMulticast() || sender == QHostAddress::Broadcast
        || !ui->lineEdit_loginet->hasAcceptableInput()) {
        ui->checkBox_loginet->setChecked(false);
        ui->networkStatus->setText(tr("请填写来源 IPv4 地址和有效端口。"));
        return;
    }
    const auto port = ui->lineEdit_loginet->text().toUShort();
    const auto error = logiNet->start(port, sender);
    ui->checkBox_loginet->setChecked(error.isEmpty());
    ui->lineEdit_loginet->setEnabled(!error.isEmpty());
    ui->lineEdit_sender->setEnabled(!error.isEmpty());
    ui->networkStatus->setText(error.isEmpty()
        ? tr("监听 UDP %1，只接收 %2").arg(port).arg(sender.toString())
        : tr("监听启动失败：%1").arg(error));
}

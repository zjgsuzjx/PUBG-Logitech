#ifndef MACROCONFIGVIEW_H
#define MACROCONFIGVIEW_H

#include <QJsonObject>
#include <QWidget>

class LogiNet;
namespace Ui { class MacroConfigView; }

class MacroConfigView : public QWidget
{
    Q_OBJECT

public:
    explicit MacroConfigView(QWidget *parent = nullptr);
    ~MacroConfigView() override;

private:
    void loadSettings();
    void applySettings();
    void exportScript();
    void toggleNetwork(bool enabled);
    QString writeLua(const QJsonObject &settings) const;

    Ui::MacroConfigView *ui;
    LogiNet *logiNet;
    QJsonObject settings;
};

#endif

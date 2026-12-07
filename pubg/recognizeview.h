#ifndef RECOGNIZEVIEW_H
#define RECOGNIZEVIEW_H

#include <QJsonObject>
#include <QTimer>
#include <QWidget>

class Recognizer;
struct RecognitionState;
namespace Ui { class RecognizeView; }

class RecognizeView : public QWidget
{
    Q_OBJECT

public:
    explicit RecognizeView(QWidget *parent = nullptr);
    ~RecognizeView() override;

signals:
    void alwaysOnTopChanged(bool enabled);

private:
    void toggleRecognition(bool enabled);
    void setCaptureMode(int index);
    void updateRate(int rate);
    void updateView(const RecognitionState &state);
    void saveSettings();

    Ui::RecognizeView *ui;
    Recognizer *recognizer;
    QJsonObject settings;
    QString captureWarning;
    QTimer saveTimer;
    quintptr keyboardWindow = 0;
    bool settingsChanged = false;
};

#endif

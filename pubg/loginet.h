#ifndef LOGINET_H
#define LOGINET_H

#include <QHostAddress>
#include <QObject>

class QUdpSocket;

class LogiNet : public QObject
{
    Q_OBJECT

public:
    explicit LogiNet(QObject *parent = nullptr);
    ~LogiNet() override;

    QString start(quint16 port, const QHostAddress &sender);
    void stop();

private:
    void readPending();
    QUdpSocket *socket = nullptr;
    QHostAddress allowedSender;
};

#endif

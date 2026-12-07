#include "loginet.h"
#include "logitech_driver.h"

#include <QNetworkDatagram>
#include <QTimer>
#include <QUdpSocket>
#include <QtEndian>

LogiNet::LogiNet(QObject *parent) : QObject(parent)
{
}

LogiNet::~LogiNet()
{
    stop();
}

QString LogiNet::start(quint16 port, const QHostAddress &sender)
{
    stop();
    auto *listener = new QUdpSocket(this);
    const auto localAddress = sender.isLoopback() ? QHostAddress(QHostAddress::LocalHost)
                                                 : QHostAddress(QHostAddress::AnyIPv4);
    if (!listener->bind(localAddress, port, QUdpSocket::DontShareAddress)) {
        const auto error = listener->errorString();
        delete listener;
        return error;
    }
    if (!mouse_open()) {
        delete listener;
        return tr("无法打开罗技鼠标驱动。");
    }
    socket = listener;
    allowedSender = sender;
    connect(socket, &QUdpSocket::readyRead, this, &LogiNet::readPending);
    return {};
}

void LogiNet::stop()
{
    if (!socket)
        return;
    delete socket;
    socket = nullptr;
    mouse_close();
}

void LogiNet::readPending()
{
    constexpr int packetSize = 32;
    constexpr int maxPerBatch = 16;
    constexpr int maxDelta = 4096;

    auto *listener = socket;
    for (int index = 0; listener && listener->hasPendingDatagrams() && index < maxPerBatch; ++index) {
        const auto datagram = listener->receiveDatagram(packetSize + 1);
        const auto data = datagram.data();
        if (data.size() != packetSize || datagram.senderAddress() != allowedSender)
            continue;

        const quint32 xorKey = qFromLittleEndian<quint32>(data.constData() + 28) ^ 0xdeadbeaf;
        const auto decode = [&data, xorKey](int offset) {
            return qFromLittleEndian<quint32>(data.constData() + offset) ^ xorKey;
        };
        if (decode(0) != 0x6c6f6769 || decode(8) != 1)
            continue;

        const auto x = static_cast<qint32>(decode(16));
        const auto y = static_cast<qint32>(decode(20));
        if (x >= -maxDelta && x <= maxDelta && y >= -maxDelta && y <= maxDelta
            && (x != 0 || y != 0)) {
            moveR(x, y);
        }
    }
    if (listener && listener->hasPendingDatagrams()) {
        QTimer::singleShot(0, listener, [this] { readPending(); });
    }
}

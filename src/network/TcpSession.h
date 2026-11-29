#pragma once

#include "protocol/ProtocolCodec.h"

#include <QAbstractSocket>
#include <QObject>
#include <QString>

class QTcpSocket;

class TcpSession : public QObject
{
    Q_OBJECT

public:
    enum class State { Disconnected, Connecting, Connected, Disconnecting };
    Q_ENUM(State)

    explicit TcpSession(QObject *parent = nullptr);

public slots:
    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    void setProtocolMode(ProtocolCodec::Mode mode);
    void sendRaw(const QByteArray &bytes);
    void sendFrame(ProtocolCodec::Command command, const QByteArray &payload);

signals:
    void rawDataReceived(const QByteArray &bytes);
    void frameReceived(ProtocolCodec::Command command, const QByteArray &payload);
    void errorOccurred(const int &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);
    void onHeartbeatTimeout();

    QTcpSocket *socket=nullptr;
    QString ipaddr_;
    quint16 port_;
    State state_;
    ProtocolCodec::Mode mode_;
};

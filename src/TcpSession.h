#pragma once

#include "ProtocolCodec.h"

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
    inline ProtocolCodec::Mode GetMode() const
    {
        return mode_;
    }

public slots:
    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    void setProtocolMode(ProtocolCodec::Mode mode);
    void sendRaw(const QByteArray &bytes);
    void sendFrame(ProtocolCodec::Command command, const QByteArray &payload);

signals:
    void writeLog(const QString &bytes);
    void frameReceived(ProtocolCodec::Command command, const QByteArray &payload);
    void stateChanged(TcpSession::State state);
    void errorOccurred(const QString &message);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    // 有新数据可以接收了，调用此函数。
    void onSocketError(QAbstractSocket::SocketError error);
    void onHeartbeatTimeout();

private:
    QByteArray receiveBuffer_;
    QTcpSocket *socket_=nullptr;
    QString ipaddr_="127.0.0.1";
    quint16 port_=8080;
    State state_=State::Disconnected;
    ProtocolCodec::Mode mode_= ProtocolCodec::Mode::Raw;
};

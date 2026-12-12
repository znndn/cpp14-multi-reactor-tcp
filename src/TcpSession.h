#pragma once

#include "ProtocolCodec.h"

#include <QAbstractSocket>
#include <QObject>
#include <QString>

class QTcpSocket;
class TcpSession;

class TcpSession : public QObject
{
    Q_OBJECT

public:
    enum class State { Disconnected, Connecting, Connected, Disconnecting };
    Q_ENUM(State)

    explicit TcpSession(QObject *parent = nullptr);
    void changeHexState();
    inline ProtocolCodec::Mode GetMode() const
    {
        return mode_;
    }
    void changeMode(int modeIndex)
    {
        const auto oldMode = mode_;
        switch (modeIndex)
        {
        case(0):
            mode_=ProtocolCodec::Mode::Raw;
            break;
        case(1):
            mode_=ProtocolCodec::Mode::Frame;
            break;
        default:
            emit errorOccurred("选择了无法识别的传输模式");
            break;
        }
        if (mode_ != oldMode)
            receiveBuffer_.clear();
    }

signals:
    void writeLog(const QString &bytes);
    void frameReceived(ProtocolCodec::Command command, const QByteArray &payload);
    void stateChanged(TcpSession::State state);
    void errorOccurred(const QString &message);

public slots:
    void connectToServer(const QString &host, quint16 port);
    void disconnectFromServer();
    void setProtocol(int ProtIndex);
    void sendRaw(const QByteArray &bytes);
    void sendFrame(const QByteArray &payload);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    // 有新数据可以接收了，调用此函数。
    void onSocketError();
    void onHeartbeatTimeout();

private:
    QByteArray receiveBuffer_;
    QTcpSocket *socket_=nullptr;
    QString ipaddr_="127.0.0.1";
    quint16 port_=8080;
    State state_=State::Disconnected;
    ProtocolCodec::Mode mode_= ProtocolCodec::Mode::Raw;
    ProtocolCodec::Command cmd=ProtocolCodec::Command::Echo;
    bool hexON=false;
};

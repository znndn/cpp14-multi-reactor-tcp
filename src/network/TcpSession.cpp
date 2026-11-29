#include "network/TcpSession.h"
#include <QTcpSocket>

TcpSession::TcpSession(QObject *parent): QObject(parent)
{
    // TODO
    socket_=new QTcpSocket(this);

    // 监听连接成功
    connect(socket_, &QTcpSocket::connected,
            this, &TcpSession::onConnected);

    // 监听断开
    connect(socket_, &QTcpSocket::disconnected,
            this, &TcpSession::onDisconnected);

    // 监听接收数据,这回是相当于读关注，有可以读的事件的时候，就调用onreadyread函数。
    connect(socket_, &QTcpSocket::readyRead,
            this, &TcpSession::onReadyRead);

    // 监听错误
    connect(socket_, &QTcpSocket::errorOccurred,
            this, &TcpSession::onSocketError);
    // 一次性创建并绑定这些信号和槽，QTcpSocket 会在出现对应问题的时候自动调用这些信号，引发后续的行为。
}

void TcpSession::connectToServer(const QString &ipaddr, quint16 port)
{
    ipaddr_=ipaddr;
    port_=port;
    state_=State::Connecting;
    emit stateChanged(state_);

    socket_->connectToHost(ipaddr, port);
}

void TcpSession::disconnectFromServer()
{
    // TODO 处理主动断开和连接中的取消请求。
    state_=State::Disconnecting;
    emit stateChanged(state_);
    socket_->disconnectFromHost();
}

void TcpSession::setProtocolMode(ProtocolCodec::Mode mode)
{
    // TODO 处理 Raw 与 Frame 模式的切换。
    mode_=mode;
}

void TcpSession::sendRaw(const QByteArray & message)
{
    // TODO 发送原始字节。
    if (state_!=State::Connected) return;
    qint64 result=socket_->write(message);
    if (result==-1)
    {

    }
}

void TcpSession::sendFrame(ProtocolCodec::Command, const QByteArray &)
{
    // TODO 发送指定命令的协议帧。

}

void TcpSession::onConnected()
{
    // TODO 处理建连成功后的状态和心跳。
    state_=State::Connected;
    emit stateChanged(state_);

}

void TcpSession::onDisconnected()
{
    // TODO 处理断开后的状态、心跳和本次连接的数据。
    state_=State::Disconnected;
    emit stateChanged(state_);
}

void TcpSession::onReadyRead()
{
    // TODO 接收 Raw 数据或按 Frame 协议处理接收缓冲区中的粘包、半包及非法帧。
    if (mode_==ProtocolCodec::Mode::Raw)
    {

    }

}

void TcpSession::onSocketError(QAbstractSocket::SocketError)
{
    // TODO 处理 QTcpSocket 的 errorOccurred 通知并报告错误。

}

void TcpSession::onHeartbeatTimeout()
{
    // TODO 实现心跳及超时处理。
}

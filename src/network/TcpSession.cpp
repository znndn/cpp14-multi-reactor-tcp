#include "network/TcpSession.h"
#include "string.h"
#include "ui/MainWindow.h"
#include <QTcpSocket>
#include <errno.h>

TcpSession::TcpSession(QObject *parent): QObject(parent)
{
    // TODO 设置 QTcpSocket、心跳 QTimer 及其信号绑定。
    socket=new QTcpSocket(this);

}

void TcpSession::connectToServer(const QString &ipaddr, quint16 port)
{
    // TODO 发起连接并管理连接状态。
    ipaddr_=ipaddr;
    port_=port;
    state_=State::Connecting;

    //监听连接成功
    connect(socket, &QTcpSocket::connected, this, [=]()
    {
        // TODO 写入日志
    });

    //监听接收数据
    connect(socket, &QTcpSocket::readyRead, this, [=]()
    {
        QString receivedData = socket->readAll();
        // TODO 写入日志
    });

    //监听错误
    connect(socket, &QTcpSocket::errorOccurred, this, [=](QAbstractSocket::SocketError)
    {
        // TODO 写入日志
        errorOccurred(errno);
    });

    socket->connectToHost("127.0.0.1", 8080);

}

void TcpSession::disconnectFromServer()
{
    state_=State::Disconnecting;
    // TODO 处理主动断开和连接中的取消请求。
    // 发送完所有字节之后断开。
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
    qint64 result=socket->write(message);
    if (result==-1)
    {
        //写发送失败的日志
        errorOccurred(errno);
    }
}

void TcpSession::sendFrame(ProtocolCodec::Command, const QByteArray &)
{
    // TODO 发送指定命令的协议帧。


}

void TcpSession::onConnected()
{
    // TODO 处理建连成功后的状态和心跳。
}

void TcpSession::onDisconnected()
{
    // TODO 处理断开后的状态、心跳和本次连接的数据。
}

void TcpSession::onReadyRead()
{
    // TODO 接收 Raw 数据或按 Frame 协议处理接收缓冲区中的粘包、半包及非法帧。
}

void TcpSession::onSocketError(QAbstractSocket::SocketError)
{
    // TODO 处理 QTcpSocket 的 errorOccurred 通知并报告错误。
}

void TcpSession::onHeartbeatTimeout()
{
    // TODO 实现心跳及超时处理。
}

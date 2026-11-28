#include "network/TcpSession.h"

TcpSession::TcpSession(QObject *parent)
    : QObject(parent)
{
    // TODO 设置 QTcpSocket、心跳 QTimer 及其信号绑定。
}

void TcpSession::connectToServer(const QString &, quint16)
{
    // TODO 发起连接并管理连接状态。
}

void TcpSession::disconnectFromServer()
{
    // TODO 处理主动断开和连接中的取消请求。
}

void TcpSession::setProtocolMode(ProtocolCodec::Mode)
{
    // TODO 处理 Raw 与 Frame 模式的切换。
}

void TcpSession::sendRaw(const QByteArray &)
{
    // TODO 发送原始字节。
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

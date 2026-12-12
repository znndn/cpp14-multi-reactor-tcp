#include "TcpSession.h"
#include "HexCodec.h"
#include "ProtocolCodec.h"
#include <QTcpSocket>
#include <QCoreApplication>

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
    receiveBuffer_.clear();
    state_=State::Connecting;
    emit stateChanged(state_);

    socket_->connectToHost(ipaddr, port);
}

void TcpSession::disconnectFromServer()
{
    // TODO 处理主动断开和连接中的取消请求。
    state_=State::Disconnecting;
    receiveBuffer_.clear();
    emit stateChanged(state_);
    socket_->disconnectFromHost();

}

void TcpSession::setProtocol(int ProtIndex)
{
    // TODO 处理 Raw 与 Frame 模式的切换。 ProtocolCodec::Mode mode
    switch (ProtIndex)
    {
    case(0):
        cmd = ProtocolCodec::Command::Echo;
        break;
    case(1):
        cmd = ProtocolCodec::Command::Ping;
        break;
    case(2):
        cmd = ProtocolCodec::Command::Stats;
        break;
    default:
        emit errorOccurred("选择了无法识别的传输模式");
        break;
    }
}

// 发送和接收统一用QByteArray，而非string等其他格式，实际传输的永远是字节（实际上是一串 0x00~0xFF 的字节）
void TcpSession::sendRaw(const QByteArray & message)
{
    // TODO 发送原始字节。
    if (state_!=State::Connected)
    {
        QString msg="在没建立连接时尝试sendRaw";
        emit errorOccurred(msg);
        return;
    }
    QByteArray toSend;
    if (hexON)
    {
        QString temp = QString::fromUtf8(message);
        QStringView view(temp); 
        auto result=HexCodec::fromHex(view);
        if (result==std::nullopt)
        {
            emit errorOccurred("发送的Hex格式有误，该信息未发送");
            return;
        }
        toSend=*result;
    }
    else toSend=message;
    qint64 result=socket_->write(toSend);
    if (result==-1)
    {
        QString msg="传入raw文本失败："+socket_->errorString();
        emit errorOccurred(msg);
    }
}

void TcpSession::sendFrame(const QByteArray & payload)
{
    // TODO 发送指定命令的协议帧。

    if (state_!=State::Connected)
    {
        QString msg="在没建立连接时尝试sendFrame";
        emit errorOccurred(msg);
        return;
    }

    QByteArray HexPayload;
    if (hexON)
    {
        QString temp = QString::fromUtf8(payload);
        QStringView view(temp); 
        auto result=HexCodec::fromHex(view);
        if (result==std::nullopt)
        {
            emit errorOccurred("发送的Hex格式有误");
            return;
        }
        HexPayload=*result;
    }
    else HexPayload=payload;

    QByteArray toSend = ProtocolCodec::encodeFrame(cmd,HexPayload);
    if (toSend.size()==0) 
    {
        emit errorOccurred("发送长度超出限制,未发送");
        return;
    }

    qint64 result=socket_->write(toSend);
    if (result==-1)
    {
        QString msg="发送frame文本失败："+socket_->errorString();
        emit errorOccurred(msg);
    }
    else if (result==0)
    {
        QString msg=""+socket_->errorString();
        emit errorOccurred(msg);
    }
}

void TcpSession::onConnected()
{
    // TODO 处理建连成功后的状态和心跳。
    state_=State::Connected;
    emit stateChanged(state_);

}

void TcpSession::onDisconnected()
{
    receiveBuffer_.clear();
    state_=State::Disconnected;
    emit stateChanged(state_);
    emit writeLog("已成功断开连接");
}

void TcpSession::onReadyRead()
{
    // TODO 接收 Raw 数据或按 Frame 协议处理接收缓冲区中的粘包、半包及非法帧。
    QByteArray inputContent = socket_->readAll();

    if (mode_==ProtocolCodec::Mode::Raw)
    {
        if (hexON)
        {
            emit writeLog("RECV_RAW:"+HexCodec::toHex(inputContent));
        }
        else emit writeLog("RECV_RAW:"+inputContent);
    }
    // frame状态下发送接收格式：
    // 后续长度（int）+命令类型（0x 1字节）+实际数据
    else
    {
        ProtocolCodec::Command cmd=ProtocolCodec::Command::Echo;
        QByteArray payload;
        qsizetype frameBytes;

        receiveBuffer_.append(inputContent);

        while (true)
        {
            ProtocolCodec::DecodeStatus result = ProtocolCodec::decodeFrame
                (QByteArrayView(receiveBuffer_),cmd,payload,frameBytes);

            if (result==ProtocolCodec::DecodeStatus::Complete)
            {
                receiveBuffer_.remove(0,frameBytes);
                QString signal_type;
                switch (cmd)
                {
                case(ProtocolCodec::Command::Echo):  signal_type="echo"; break;
                case(ProtocolCodec::Command::Ping):  signal_type="ping"; break;
                case(ProtocolCodec::Command::Stats):  signal_type="stats"; break;
                default:
                    emit errorOccurred("使用frame接收时出错");
                    continue;
                }
                
                if (hexON)
                {
                    emit writeLog("RECV_FRAME:"+HexCodec::toHex(payload)+"("+signal_type+")");
                }
                else emit writeLog("RECV_FRAME:"+payload+"("+signal_type+")");

                // TODO 实现对应的测试更新逻辑

            }
            else if (result==ProtocolCodec::DecodeStatus::Invalid)
            {
                if (frameBytes > 0)
                {
                    receiveBuffer_.remove(0, frameBytes);
                    emit errorOccurred("收到未知命令，已丢弃该帧");
                    continue;
                }
                receiveBuffer_.clear();
                socket_->abort();
                emit errorOccurred("帧长度非法，已断开连接，请重新连接");
                return;
            }
            else
            {
                break;
            }
        }
    }
}

void TcpSession::onSocketError()
{
    // TODO 处理 QTcpSocket 的 errorOccurred 通知并报告错误。
    // 传入参数留作针对不同错误类型做不同处理
    QString msg=socket_->errorString();
    if (state_==State::Disconnected || state_==State::Disconnecting)
    {
        msg+=",且当前连接已断开";
    }
    emit writeLog(msg);
}

void TcpSession::onHeartbeatTimeout()
{
    // TODO 实现心跳及超时处理。
}

void TcpSession::changeHexState()
{
    hexON=!hexON;
}





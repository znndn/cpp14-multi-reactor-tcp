#include "BenchmarkWorker.h"
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>

namespace
{
constexpr int requestTimeoutMs = 3000;
constexpr int timeoutCheckIntervalMs = 100;
}

BenchmarkWorker::BenchmarkWorker(QObject *parent): QObject(parent)
{
    timeoutTimer_ = new QTimer(this);
    timeoutTimer_->setInterval(timeoutCheckIntervalMs);
    connect(timeoutTimer_, &QTimer::timeout, this, [this]()
    {
        const qint64 now = getCurrentMSec();
        for (auto it = pendingRequests_.begin(); it != pendingRequests_.end();)
        {
            if (now - it->second >= requestTimeoutMs)
            {
                it = pendingRequests_.erase(it);
                testStats.failureCount++;
            }
            else
            {
                it++;
            }
        }

        if (pendingRequests_.empty())
        {
            timeoutTimer_->stop();
        }
    });
}

void BenchmarkWorker::initialize()
{
    socket_=new QTcpSocket(this); 
    timerToCountQPS=new QTimer(this);

    if (cfg_.payloadBytes%4!=0 || cfg_.payloadBytes<8) 
    {
        emit writeLog("传输字节数不合法");
        return;
    }
    else if (cfg_.connectionCount<=0 || cfg_.roundsPerConnection<=0)
    {
        emit writeLog("连接设置不合法");
        return;
    }

    randomBytes(testPayload, cfg_.payloadBytes);

    connect(socket_, &QTcpSocket::errorOccurred, 
        this, [this](QAbstractSocket::SocketError) 
    {
            emit errorOccurred(socket_->errorString());
    });
    connect(socket_, &QTcpSocket::connected, this,[this]()
    {
        connected=true;
    });
    connect(socket_, &QTcpSocket::readyRead,
            this, &BenchmarkWorker::ReadAndUpdateStats);
}

void BenchmarkWorker::start(const BenchmarkConfig & cfg)
{
    cfg_=cfg;

    initialize();

    socket_->connectToHost(cfg_.host, cfg_.port);
    QTimer::singleShot(5000, this, [this]() 
    {
        if (connected==false)
        {
            emit writeLog("连接服务器超时");
            return;
        }
    });

    if (connected)
    {
        for (int i=0;i<cfg.roundsPerConnection;i++)
        {
            requestID++;
            QByteArray testMsg;
            
            qint64 requestIDBigEndian = qToBigEndian(requestID);
            testMsg.append(reinterpret_cast<const char*>(&requestIDBigEndian), sizeof(requestIDBigEndian));
            testMsg.append(testPayload, sizeof(testPayload));

            qint64 result=socket_->write(testMsg);
            if (result==-1)
            {
                testStats.failureCount++;
            }
            else 
            {
                pendingRequests_[requestID] = getCurrentMSec();
                if (!timeoutTimer_->isActive())
                {
                    timeoutTimer_->start();
                }
            }
        }
    }

}

void BenchmarkWorker::stop()
{
    // TODO 处理正常完成和中途停止时的资源清理及最终统计。
}

// size 单位字节,输入一定要是4的倍数，可以从前端实现并保证这点
void BenchmarkWorker::randomBytes(QByteArray& msg, qsizetype size) 
{
    if (size < 8)  return;
    QByteArray data(size, Qt::Uninitialized);

    qsizetype wordCount = (size-8) / sizeof(quint32);
    
    QRandomGenerator::global()->fillRange
    (
        reinterpret_cast<quint32 *>(data.data()),
        wordCount
    ); 

    msg=data;

    return;
}

qint64 BenchmarkWorker::getCurrentMSec()
{
    return QDateTime::currentMSecsSinceEpoch();
}

void BenchmarkWorker::ReadAndUpdateStats()
{
    // TODO 接收 Raw 数据或按 Frame 协议处理接收缓冲区中的粘包、半包及非法帧。
    QByteArray inputContent = socket_->readAll();
    if (inputContent.size() < static_cast<qsizetype>(sizeof(qint64)))
    {
        return;
    }

    const qint64 EchoRequestID = qFromBigEndian<qint64>(inputContent.constData());
    const auto it = pendingRequests_.find(EchoRequestID);
    if (it == pendingRequests_.end())
    {
        emit writeLog("无法识别收到的请求ID"+ QString::number(EchoRequestID));
        return;
    }

    testStats.RTTSumMs += getCurrentMSec() - it->second;
    pendingRequests_.erase(it);
    testStats.successCount++;
    testStats.averageRttMs = testStats.RTTSumMs / testStats.successCount;

    if (pendingRequests_.empty())
    {
        timeoutTimer_->stop();
    }
}

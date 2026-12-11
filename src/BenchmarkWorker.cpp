#include "BenchmarkWorker.h"
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>
#include <QElapsedTimer>

namespace
{
    constexpr int requestTimeoutMs = 3000;  // 连接服务器和信息发送后的超时时长
    constexpr int timeoutCheckIntervalMs = 100; // 每隔100ms检查是否过期
}

BenchmarkWorker::BenchmarkWorker(QObject *parent): QObject(parent)
{
    timeoutTimer_ = new QTimer(this);
    timeoutTimer_->setInterval(timeoutCheckIntervalMs);
    clock_.start();

    connect(timeoutTimer_, &QTimer::timeout, this, [this]()
    {
        const qint64 now = getCurrentMSec();
        for (auto it = pendingRequests_.begin(); it != pendingRequests_.end();)
        {
            if (now - it->second >= requestTimeoutMs)
            {
                it = pendingRequests_.erase(it);
                testStats.failureCount++;
                if (pendingRequests_.size()<64) emit OKtoSend();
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

}

void BenchmarkWorker::initialize()
{
    socket_=new QTcpSocket(this); 
    timerToCountQPS_=new QTimer(this);
    timerToCountQPS_->setInterval(1000);
    startTime=getCurrentMSec();

    connect(timerToCountQPS_, &QTimer::timeout, this, [this]()
    {
        testStats.qps =testStats.successCount * 1000.0 /(getCurrentMSec() - startTime);
    });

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

    connect(socket_, &QTcpSocket::connected,
            this,&BenchmarkWorker::doTest);
}

void BenchmarkWorker::doTest()
{
    emit writeLog("已连接，开始测试");
    
    BenchmarkReceiveBuffer_.clear();

    connect(this, &BenchmarkWorker::OKtoSend, this, [this]() 
    {
        SendOnce();
    });

    const int firstPatch=64>cfg_.roundsPerConnection?cfg_.roundsPerConnection:64;
    for (int i=0;i<firstPatch;i++)
    {
        SendOnce();
    }
}

void BenchmarkWorker::SendOnce()
{
    
    if (wantToStop || messageSent >= cfg_.roundsPerConnection)
        return; // 避免单个连接发送数量超出限制之后，直接调用 stop。

    requestID++;

    QByteArray testMsg;
    qint64 requestIDBigEndian = qToBigEndian(requestID);

    testMsg.append
        (reinterpret_cast<const char*>(&requestIDBigEndian), 
        sizeof(requestIDBigEndian));
    testMsg.append(testPayload);

    qint64 result=socket_->write(testMsg);
    if (result!=testMsg.size())
    {
        testStats.failureCount++;
        emit writeLog("发送测试信息不完整，测试停止");
        stop();
        return;
    }
    else 
    {
        messageSent++;
        pendingRequests_[requestID] = getCurrentMSec();
        if (timeoutTimer_->isActive()==false)
        {
            timeoutTimer_->start();
        }
    }
}

void BenchmarkWorker::stop()
{
    // TODO 处理正常完成和中途停止时的资源清理及最终统计。
    wantToStop=true;
    testStats.qps=testStats.successCount*1000.0/(getCurrentMSec()-startTime);
    QTimer::singleShot(requestTimeoutMs, this, [this]() 
    {
        testStats.failureCount+=pendingRequests_.size();
        emit updateStats(testStats);

        timeoutTimer_->stop();
        timerToCountQPS_->stop();
        socket_->close();
        BenchmarkReceiveBuffer_.clear();
        requestID=0;
        testStats = {};
    });
}

// size 单位字节,输入一定要是4的倍数，可以从前端实现并保证这点
void BenchmarkWorker::randomBytes(QByteArray& msg, qsizetype size) 
{
    if (size < 8)  return;
    QByteArray data(size, Qt::Uninitialized);

    qsizetype wordCount = size / sizeof(quint32);
    // 已添加requestID，这里无须再减8
    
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
    return clock_.elapsed();
}

void BenchmarkWorker::ReadAndUpdateStats()
{
    // TODO 接收 Raw 数据或按 Frame 协议处理接收缓冲区中的粘包、半包及非法帧。
    QByteArray inputContent = socket_->readAll();

    BenchmarkReceiveBuffer_.append(inputContent);

    while(true)
    {
        QByteArray completeMsg;
        bool result=bufferHasCompleteMsg(completeMsg);
        if (result==true)
        {
            handleCompleteMsg(completeMsg);
        }
        else 
        {
            break;
        }
    }
}

bool BenchmarkWorker::bufferHasCompleteMsg(QByteArray& completeMsg)
{
    if (BenchmarkReceiveBuffer_.size()<cfg_.payloadBytes+8) return false;
    else
    {
        completeMsg=BenchmarkReceiveBuffer_.first(cfg_.payloadBytes+8);
        BenchmarkReceiveBuffer_.remove(0, cfg_.payloadBytes+8);
        return true;
    };
}

void BenchmarkWorker::handleCompleteMsg(QByteArray& msg)
{
    const qint64 EchoRequestID = qFromBigEndian<qint64>(msg.constData());
    const auto it = pendingRequests_.find(EchoRequestID);
    if (it == pendingRequests_.end())
    {
        emit writeLog("无法识别收到的请求ID"+ QString::number(EchoRequestID));
        return;
    }

    testStats.RTTSumMs += getCurrentMSec() - it->second;
    pendingRequests_.erase(it);
    testStats.successCount++;

    if (pendingRequests_.size()<64) emit OKtoSend();
    testStats.averageRttMs = testStats.RTTSumMs / testStats.successCount;

    if (pendingRequests_.empty())
    {
        timeoutTimer_->stop();
        stop();
    }
}

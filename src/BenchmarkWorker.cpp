#include "BenchmarkWorker.h"
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>
#include <QElapsedTimer>

constexpr qint64 maxInFlightBytes = 0.8 * 1024 * 1024;

namespace
{
    constexpr int requestTimeoutMs = 3000;
    constexpr qint64 requestTimeoutNs = requestTimeoutMs * 1'000'000LL;
    constexpr int timeoutCheckIntervalMs = 100; // 每隔100ms检查是否过期
}

QString BenchmarkConfig::validationError() const
{
    if (host.trimmed().isEmpty() || port == 0)
        return QStringLiteral("服务器地址不能为空，端口不能为 0");
    if (connectionCount <= 0 || roundsPerConnection <= 0)
        return QStringLiteral("并发连接数和单连接轮数必须大于 0");
    if (payloadBytes < kMinPayloadBytes || payloadBytes > kMaxPayloadBytes || payloadBytes % kPayloadStep != 0)
        return QStringLiteral("载荷大小须在 %1 到 %2 字节之间，且为 %3 的倍数")
            .arg(kMinPayloadBytes).arg(kMaxPayloadBytes).arg(kPayloadStep);
    return {};
}

BenchmarkWorker::BenchmarkWorker(QObject *parent): QObject(parent)
{
    timeoutTimer_ = new QTimer(this);
    timeoutTimer_->setInterval(timeoutCheckIntervalMs);
}
void BenchmarkWorker::start(const BenchmarkConfig & cfg)
{
    clock_.start();
    cfg_=cfg;

    testStats.workerID=workerID;

    if (!initialize())
    {
        stopWithoutWaiting();
        return;
    }

    maxInFlight = std::min
    (512,
     std::max(1, static_cast<int>(maxInFlightBytes / (cfg_.payloadBytes + 8)/cfg_.connectionCount))
    );
    // 为了防止单次发送的报文体积过大，导致固定的512位置滑动窗口出现积压，
    // 需要结合实际发生的报文体积来考虑滑动窗口的大小。

    if (workerID==1)
    {
        emit writeLog(" 最大在途报文数："+QString::number(maxInFlight));
    }

    connect(timeoutTimer_, &QTimer::timeout, this, [this]()
    {
        if (finished_==true) return;

        const qint64 nowNs = clock_.nsecsElapsed();
        for (auto it = pendingRequests_.begin(); it != pendingRequests_.end();)
        {
            if (nowNs - it->second >= requestTimeoutNs)
            {
                timedOutRequestIds_.insert(it->first);
                it = pendingRequests_.erase(it);
                testStats.failureCount++;
                if (pendingRequests_.size()<maxInFlight) emit OKtoSend();
            }
            else 
            {
                it++;
            }
        }

        if (pendingRequests_.empty())
        {
            timeoutTimer_->stop();
            stop();
        }
    });
    
    socket_->connectToHost(cfg_.host, cfg_.port);
    QTimer::singleShot(5000, this, [this]() 
    {
        if (!finished_ && !connected)
        {
            emit writeLog("连接服务器超时");
            socket_->abort();
            stopWithoutWaiting();
            return;
        }
    });

}

bool BenchmarkWorker::initialize()
{
    const QString error = cfg_.validationError();
    if (!error.isEmpty())
    {
        emit writeLog(error);
        return false;
    }

    socket_=new QTcpSocket(this);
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

    return true;
}

void BenchmarkWorker::doTest()
{    
    if (finished_) return;

    BenchmarkReceiveBuffer_.clear();

    connect(this, &BenchmarkWorker::OKtoSend, this, [this]() 
    {
        SendOnce();
    });

    const int firstPatch=maxInFlight>cfg_.roundsPerConnection?cfg_.roundsPerConnection:maxInFlight;
    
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
        pendingRequests_[requestID] = clock_.nsecsElapsed();
        if (timeoutTimer_->isActive()==false)
        {
            timeoutTimer_->start();
        }
    }
}

void BenchmarkWorker::stop()
{
    if (finished_) return;

    if (pendingRequests_.empty())
    {
        stopWithoutWaiting();
        return;
    }

    if (wantToStop) return;

    wantToStop = true;

    QTimer::singleShot(requestTimeoutMs, this, [this]()
    {
        stopWithoutWaiting();
    });
}

void BenchmarkWorker::stopWithoutWaiting()
{
    if (finished_) return;

    finished_ = true;
    wantToStop = true;
    connected = false;

    testStats.updateQps(clock_.nsecsElapsed());

    testStats.failureCount += pendingRequests_.size();

    timeoutTimer_->stop();

    if (socket_)
    {
        socket_->abort();
    }

    pendingRequests_.clear();
    BenchmarkReceiveBuffer_.clear();
    timedOutRequestIds_.clear();

    emit updateStats(testStats);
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

void BenchmarkWorker::ReadAndUpdateStats()
{
    if (finished_) return;
    // 总是在等待3秒完成后才修改finish，因此如果finish为真则不能再接收数据

    QByteArray inputContent = socket_->readAll();

    BenchmarkReceiveBuffer_.append(inputContent);

    while(!finished_)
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
        if (timedOutRequestIds_.find(EchoRequestID)==timedOutRequestIds_.end())
        {
            emit writeLog("无法识别收到的请求ID,ID:"+ QString::number(EchoRequestID));
        }
        else
        {
            emit writeLog("接收到超时请求，ID："+QString::number(EchoRequestID));
        }
        return;
    }

    testStats.RTTSumMs += (clock_.nsecsElapsed() - it->second) / 1'000'000.0;
    pendingRequests_.erase(it);
    testStats.successCount++;

    if (pendingRequests_.size()<maxInFlight) emit OKtoSend();
    testStats.averageRttMs = testStats.RTTSumMs / testStats.successCount;

    if (pendingRequests_.empty())
    {
        timeoutTimer_->stop();
        stop();
    }
}

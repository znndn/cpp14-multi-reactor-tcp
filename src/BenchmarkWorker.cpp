#include "BenchmarkWorker.h"
#include <QObject>
#include <QString>
#include <QTimer>
#include <QDateTime>
#include <QRandomGenerator>

BenchmarkWorker::BenchmarkWorker(QObject *parent): QObject(parent){};

void BenchmarkWorker::start(const BenchmarkConfig & cfg)
{
    // TODO 实现多 QTcpSocket 的异步并发请求及每条连接的轮次管理。
    // TODO 使用 QElapsedTimer 统计 RTT，并报告成功数、失败数、QPS 和平均 RTT。
    socket_=new QTcpSocket(this); 
    timer=new QTimer(this);

    cfg_=cfg;

    if (cfg.payloadBytes%4!=0 || cfg.payloadBytes<=0) 
    {
        emit writeLog("传输字节数不合法");
        return;
    }
    else if (cfg.connectionCount<=0 || cfg.roundsPerConnection<=0)
    {
        emit writeLog("连接设置不合法");
        return;
    }
    randomBytes(testMsg, cfg.payloadBytes);

    connect(socket_, &QTcpSocket::errorOccurred, 
        this, [this](QAbstractSocket::SocketError) 
        {
                emit errorOccurred(socket_->errorString());
        });

    socket_->connectToHost(cfg_.host, cfg_.port);

    for (int i=0;i<cfg.roundsPerConnection;i++)
    {
        qint64 result=socket_->write(testMsg);
        if (result==-1)
        {
            failureCount++;
            
        }
        else 
        {
            successCount++;
            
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
    if (size <= 0)  return;
    QByteArray data(size, Qt::Uninitialized);
    
    QRandomGenerator::global()->fillRange
    (
        reinterpret_cast<quint32 *>(data.data()),
        size
    ); 
    return;
}

qint64 BenchmarkWorker::getCurrentMSec()
{
    return QDateTime::currentMSecsSinceEpoch();
}



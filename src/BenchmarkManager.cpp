
#include <QObject>
#include <QString>
#include <QTimer>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>
#include <QElapsedTimer>
#include "BenchmarkManager.h"

BenchmarkManager::BenchmarkManager(QObject*)
{

}

void BenchmarkManager::start(const BenchmarkConfig& cfg)
{ 
    cfg_ = cfg;
    
    for (int i = 0; i < cfg.connectionCount; ++i)
    {
        auto* worker = new BenchmarkWorker(this);

        workers_.push_back(worker);

        //worker日志转发
        connect(worker, &BenchmarkWorker::writeLog,
                this, &BenchmarkManager::writeLog);

        // 连接统计信号
        connect(worker,&BenchmarkWorker::updateStats,
                this,&BenchmarkManager::OneWorkerFinished);


        worker->start(cfg);
    }
}

void BenchmarkManager::stop()
{
    for (auto* worker : workers_)
    {
        worker->stop();
    }
}

void BenchmarkManager::OneWorkerFinished(const BenchmarkStats &stats)
{
    totalStats_.successCount += stats.successCount;
    totalStats_.failureCount += stats.failureCount;
    totalStats_.RTTSumMs += stats.RTTSumMs;
    totalStats_.qps += stats.qps;

    finishedWorkerCount_++;

    if (finishedWorkerCount_ == cfg_.connectionCount)
    {
        if (totalStats_.successCount > 0)
        {
            totalStats_.averageRttMs =
                totalStats_.RTTSumMs / totalStats_.successCount;
        }

        emit updateStats(totalStats_);
        emit writeLog
        (
    QString("压测完成：成功 %1，失败 %2，QPS %3，平均 RTT %4 ms")
        .arg(totalStats_.successCount)
        .arg(totalStats_.failureCount)
        .arg(totalStats_.qps, 0, 'f', 2)
        .arg(totalStats_.averageRttMs, 0, 'f', 2)
        );
    }
}

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>
#include <QElapsedTimer>
#include "BenchmarkManager.h"

BenchmarkManager::BenchmarkManager(QObject*){};

void BenchmarkManager::start(const BenchmarkConfig& cfg)
{ 
    if (running_)
        return;

    cfg_ = cfg;
    totalStats_={};
    running_=true;

    emit runningChanged(true);

    emit writeLog("开始测试");
    for (int i = 0; i < cfg.connectionCount; ++i)
    {
        auto* worker = new BenchmarkWorker(this);

        workers_.push_back(worker);

        worker->workerID=i+1;

        //worker日志转发
        connect(worker, &BenchmarkWorker::writeLog,
                this, &BenchmarkManager::writeLog);

        // worker错误转发
        connect(worker, &BenchmarkWorker::errorOccurred,
                this, &BenchmarkManager::writeLog);

        // 连接统计信号
        connect(worker,&BenchmarkWorker::updateStats,
                this,&BenchmarkManager::OneWorkerFinished);

        connect(worker, &BenchmarkWorker::WorkerStopped,
                this, &BenchmarkManager::RecordWorkerStopped);

        worker->start(cfg);
    }

    clock_.start();

    if (statsTimer_ == nullptr)
    {
        statsTimer_ = new QTimer(this);

        connect(statsTimer_, &QTimer::timeout,
                this, &BenchmarkManager::refreshStats);
    }

    statsTimer_->start(500);
}

void BenchmarkManager::stop()
// 适用于主动点击停止按钮的状况
{
    for (auto* worker : workers_)
    {
        worker->stop();
    }
}

void BenchmarkManager::refreshStats()
{
    BenchmarkStats stats{};

    for (auto* worker : workers_)
    {
        const auto& workerStats = worker->getStats();

        stats.successCount += workerStats.successCount;
        stats.failureCount += workerStats.failureCount;
        stats.RTTSumMs += workerStats.RTTSumMs;
    }

    if (stats.successCount > 0)
    {
        stats.averageRttMs =
            stats.RTTSumMs / stats.successCount;
    }

    qint64 elapsed = clock_.elapsed();

    if (elapsed > 0)
    {
        stats.qps = stats.successCount * 1000.0 / elapsed;
    }

    emit updateStats(stats);
}

void BenchmarkManager::OneWorkerFinished(const BenchmarkStats &stats)
{
    if (stoppedWorkers.find(stats.workerID)!=stoppedWorkers.end())
    {
        return;
    }
    else RecordWorkerStopped(stats.workerID);

    totalStats_.successCount += stats.successCount;
    totalStats_.failureCount += stats.failureCount;
    totalStats_.RTTSumMs += stats.RTTSumMs;

    finishedWorkerCount_++;

    if (finishedWorkerCount_ == cfg_.connectionCount)
    {
        qint64 elapsed = clock_.elapsed();
        totalStats_.qps = totalStats_.successCount * 1000.0 / elapsed;
        
        statsTimer_->stop();
        emit runningChanged(false);

        if (totalStats_.successCount != 0)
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

        for (auto it=workers_.begin();it!=workers_.end();)
        {
            delete *it;
            *it = nullptr;
            workers_.erase(it);
        }
        workers_.clear();
        finishedWorkerCount_=0;
        stoppedWorkers.clear();
        running_=false;
    }
}

void BenchmarkManager::RecordWorkerStopped(int workerID)
{
    stoppedWorkers.insert(workerID);
}
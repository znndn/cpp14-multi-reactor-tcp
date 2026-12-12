
#include <QObject>
#include <QString>
#include <QTimer>
#include <QThread>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>
#include <QElapsedTimer>
#include "BenchmarkManager.h"

BenchmarkManager::BenchmarkManager(QObject*){};

void BenchmarkManager::start(const BenchmarkConfig& cfg)
{ 
    if (running_ || shuttingDown_)
        return;

    const QString error = cfg.validationError();
    if (!error.isEmpty())
    {
        emit errorOccurred(error);
        return;
    }

    cfg_ = cfg;
    totalStats_={};
    running_=true;

    // Worker 初始化失败时可能同步上报完成，须先准备好计时器。
    clock_.start();
    if (statsTimer_ == nullptr)
    {
        statsTimer_ = new QTimer(this);
        connect(statsTimer_, &QTimer::timeout,
                this, &BenchmarkManager::refreshStats);
    }
    statsTimer_->start(500);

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
}

void BenchmarkManager::stop()
// 适用于主动点击停止按钮的状况
{
    // stop() 可能同步触发最后一次完成通知，清空 workers_。对象由 deleteLater() 延迟销毁。
    const auto workers = workers_;
    for (auto* worker : workers)
    {
        worker->stop();
    }
}

void BenchmarkManager::shutdown()
{
    shuttingDown_ = true;
    if (running_)
        stop(); // 有在途请求时，保留事件循环，等最后一个 Worker 收尾。
    else
        thread()->quit();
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

    stats.updateQps(clock_.nsecsElapsed());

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
        totalStats_.updateQps(clock_.nsecsElapsed());

        statsTimer_->stop();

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
            .arg(totalStats_.averageRttMs, 0, 'f', 3)
        );

        for (auto* worker : workers_)
        {
            worker->deleteLater();
        // deleteLater() 不会立即销毁 Worker，而是将销毁操作交给所属线程的事件循环处理。
        }

        workers_.clear();

        finishedWorkerCount_=0;
        stoppedWorkers.clear();
        running_=false;
        emit runningChanged(false);
        if (shuttingDown_)
            thread()->quit();
    }
}

void BenchmarkManager::RecordWorkerStopped(int workerID)
{
    stoppedWorkers.insert(workerID);
}
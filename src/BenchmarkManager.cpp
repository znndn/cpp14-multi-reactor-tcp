
#pragma once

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
    finishedWorkerCount_++;
    if (finishedWorkerCount_==cfg_.connectionCount)
    {
        updateStats(totalStats_);
        // 执行关闭流程
    }
}

#pragma once

#include <QObject>
#include <vector>

#include "BenchmarkWorker.h"


class BenchmarkManager : public QObject
{
    Q_OBJECT

public:
    explicit BenchmarkManager(QObject* parent = nullptr);

public slots:
    void start(const BenchmarkConfig& cfg);
    void stop();
    void shutdown();
    void OneWorkerFinished(const BenchmarkStats& stats);
    void RecordWorkerStopped(int workerID);

signals:
    void writeLog(const QString& msg);
    void errorOccurred(const QString& msg);
    void updateStats(const BenchmarkStats& stats);
    void runningChanged(bool running);

private:
    BenchmarkConfig cfg_;

    std::vector<BenchmarkWorker*> workers_;

    BenchmarkStats totalStats_;

    int finishedWorkerCount_ = 0;

    std::unordered_set<int> stoppedWorkers;

    QTimer* statsTimer_ = nullptr;
    QElapsedTimer clock_;
    void refreshStats();
    bool running_=false;
    bool shuttingDown_ = false;
};

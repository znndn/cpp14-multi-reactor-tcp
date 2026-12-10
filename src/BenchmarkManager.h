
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
    void OneWorkerFinished(const BenchmarkStats& stats);

signals:
    void writeLog(const QString& msg);
    void errorOccurred(const QString& msg);
    void updateStats(const BenchmarkStats& stats);

private:
    BenchmarkConfig cfg_;

    std::vector<BenchmarkWorker*> workers_;

    BenchmarkStats totalStats_;

    int finishedWorkerCount_ = 0;

    

};

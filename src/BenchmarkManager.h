
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QtEndian>
#include <QDateTime>
#include <QRandomGenerator>
#include <QElapsedTimer>
#include "BenchmarkWorker.h"

class BenchmarkWorker;

class BenchmarkManager: public QObject
{
    public:
    BenchmarkManager();
    void start();
    void stop();
    void startManaging(BenchmarkConfig cfg);

    signals:
    void writeLog(QString msg);
    void errorOccurred(QString msg);

    private:
    BenchmarkConfig cfg_;

};
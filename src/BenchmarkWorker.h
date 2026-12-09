#pragma once

#include "ProtocolCodec.h"

#include <QMetaType>
#include <QObject>
#include <QString>
#include <QDebug>
#include <QTcpSocket>

class QTimer; 

struct BenchmarkConfig
{
    QString host = QStringLiteral("127.0.0.1");
    quint16 port = 8080;
    ProtocolCodec::Mode mode = ProtocolCodec::Mode::Raw;
    ProtocolCodec::Command cmd=ProtocolCodec::Command::Echo;
    int connectionCount = 8;
    int roundsPerConnection = 100;
    int payloadBytes = 64;
};

struct BenchmarkStats
{
    quint64 successCount = 0;
    quint64 failureCount = 0;
    double qps = 0.0;          // 每秒成功完成的请求数。
    double averageRttMs = 0.0; // 成功请求的平均往返时间，单位为毫秒。
};

Q_DECLARE_METATYPE(BenchmarkConfig)
Q_DECLARE_METATYPE(BenchmarkStats)


class BenchmarkWorker : public QObject
{
    Q_OBJECT

public:
    explicit BenchmarkWorker(QObject *parent = nullptr);
    static void randomBytes(QByteArray& msg, qsizetype size); 
    
signals:
    void writeLog(QString msg);

public slots:
    void start(const BenchmarkConfig &config);
    void stop();

signals:
    void runningChanged(bool running);
    void statsUpdated(const BenchmarkStats &stats);
    void finished(const BenchmarkStats &stats);
    void errorOccurred(const QString &message);

private:
    QTcpSocket* socket_=nullptr;
    QByteArray testMsg;
    BenchmarkConfig cfg_;

    uint64_t successCount=0;
    uint64_t failureCount=0;
    uint32_t QPS=0;
    double_t RTT_sum=0;

    qint64 getCurrentMSec();

    QTimer* timer;

};

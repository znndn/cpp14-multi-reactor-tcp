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
    double RTTSumMs=0.0;
};

Q_DECLARE_METATYPE(BenchmarkConfig)
Q_DECLARE_METATYPE(BenchmarkStats)


class BenchmarkWorker : public QObject
{
    Q_OBJECT

public:
    explicit BenchmarkWorker(QObject *parent = nullptr);
    static void randomBytes(QByteArray& msg, qsizetype size); 

public slots:
    void start(const BenchmarkConfig &config);

signals:
    void writeLog(QString msg);
    void runningChanged(bool running);
    void statsUpdated(const BenchmarkStats &stats);
    void finished(const BenchmarkStats &stats);
    void errorOccurred(const QString &message);

private:
    void initialize();

    QTcpSocket* socket_=nullptr;
    QByteArray testPayload;
    BenchmarkConfig cfg_;
    qint64 requestID=-1;// 保证从0开始

    std::unordered_map<int,qint64> pendingRequests_;
    std::vector<bool> requestIDExpire={false};

    qint64 getCurrentMSec();

    QTimer* timeoutTimer_ ;
    QTimer* timerToCountQPS;
    bool connected=false;
    BenchmarkStats testStats;

    void ReadAndUpdateStats();
};

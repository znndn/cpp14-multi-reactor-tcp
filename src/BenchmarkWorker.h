#pragma once

#include "ProtocolCodec.h"

#include <QMetaType>
#include <QObject>
#include <QString>
#include <QDebug>
#include <QTcpSocket>
#include <QElapsedTimer>
#include <unordered_map>
#include <unordered_set>

class QTimer; 

struct BenchmarkConfig
{
    static constexpr int kMinPayloadBytes = 8;
    static constexpr int kPayloadStep = 4;
    static constexpr int kMaxPayloadBytes = ProtocolCodec::kMaxPayloadBytes / kPayloadStep * kPayloadStep;

    QString host = QStringLiteral("127.0.0.1");
    quint16 port = 8080;
    ProtocolCodec::Mode mode = ProtocolCodec::Mode::Raw;
    ProtocolCodec::Command cmd=ProtocolCodec::Command::Echo;
    int connectionCount = 8;
    int roundsPerConnection = 100;
    int payloadBytes = 64;

    QString validationError() const;
};

struct BenchmarkStats
{
    quint64 successCount = 0;
    quint64 failureCount = 0;
    double qps = 0.0;          // 每秒成功完成的请求数。
    double averageRttMs = 0.0; // 成功请求的平均往返时间，单位为毫秒。
    double RTTSumMs=0.0;
    int workerID=-1;

    void updateQps(qint64 elapsedNs)
    {
        qps = elapsedNs > 0 ? successCount * 1'000'000'000.0 / elapsedNs : 0.0;
    }
};


Q_DECLARE_METATYPE(BenchmarkConfig)
Q_DECLARE_METATYPE(BenchmarkStats)

// worker不应知道manager的存在，单向管理，manager用connect转发日志
class BenchmarkWorker: public QObject
{
    Q_OBJECT

public:
    explicit BenchmarkWorker(QObject *parent = nullptr);
    static void randomBytes(QByteArray& msg, qsizetype size); 
    int workerID=-1;
    
    const BenchmarkStats& getStats() const
    {
        return testStats;
    }

public slots:
    void start(const BenchmarkConfig &config);
    void stop();

signals:
    void writeLog(QString msg);
    void OKtoSend();
    void runningChanged(bool running);
    void statsUpdated(const BenchmarkStats &stats);
    void finished(const BenchmarkStats &stats);
    void errorOccurred(const QString &message);
    void updateStats(BenchmarkStats stats);
    void WorkerStopped(int workerID);

private:
    bool initialize();
    void doTest();
    void SendOnce();
    bool bufferHasCompleteMsg(QByteArray& completeMsg);
    void stopWithoutWaiting();

    QTcpSocket* socket_=nullptr;
    int messageSent=0;
    int maxInFlight=-1;

    QByteArray testPayload;
    BenchmarkConfig cfg_;
    qint64 requestID=-1;// 保证从0开始

    // Request ID -> 发送时刻（纳秒）
    std::unordered_map<qint64, qint64> pendingRequests_;

    std::unordered_set<qint64> timedOutRequestIds_;
    // 记录超时的id，而非仅仅是从pendingrequest中移除

    QTimer* timeoutTimer_ ;
    QElapsedTimer clock_;

    bool connected=false; // 主要管理是否连接服务器
    bool finished_=false; // 管理当前woker运行状态

    bool wantToStop=false;
    BenchmarkStats testStats;

    void ReadAndUpdateStats();
    void handleCompleteMsg(QByteArray& msg);
    QByteArray BenchmarkReceiveBuffer_;
    // TCP保证按照请求顺序接收报文到buffer
};

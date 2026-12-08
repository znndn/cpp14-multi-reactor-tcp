#include "BenchmarkWorker.h"
#include <QObject>
#include <QString>

BenchmarkWorker::BenchmarkWorker(QObject *parent): QObject(parent){};

void
 BenchmarkWorker::start(const BenchmarkConfig &)
{
    // TODO 实现多 QTcpSocket 的异步并发请求及每条连接的轮次管理。
    // TODO 使用 QElapsedTimer 统计 RTT，并报告成功数、失败数、QPS 和平均 RTT。
    socket_=new QTcpSocket(this); 

}

void BenchmarkWorker::stop()
{
    // TODO 处理正常完成和中途停止时的资源清理及最终统计。
}

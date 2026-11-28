#include "benchmark/BenchmarkWorker.h"

BenchmarkWorker::BenchmarkWorker(QObject *parent)
    : QObject(parent)
{
    // TODO 补全 QThread 与 moveToThread 的组装，明确工作对象和线程的生命周期。
}

void BenchmarkWorker::start(const BenchmarkConfig &)
{
    // TODO 实现多 QTcpSocket 的异步并发请求及每条连接的轮次管理。
    // TODO 使用 QElapsedTimer 统计 RTT，并报告成功数、失败数、QPS 和平均 RTT。
}

void BenchmarkWorker::stop()
{
    // TODO 处理正常完成和中途停止时的资源清理及最终统计。
}

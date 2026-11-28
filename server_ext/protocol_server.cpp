#include "EventLoop.h"
#include "InetAddress.h"
#include "TcpServer.h"

int main(int argc, char *argv[])
{
    EventLoop loop;
    const InetAddress address(8080, argc > 1 ? argv[1] : "127.0.0.1");
    TcpServer server(&loop, address, "ProtocolServer");
    server.setThreadNum(2);

    // TODO 补充连接建立与断开时的回调。
    // TODO 补充接收回调，处理半包、粘包和非法帧。
    // TODO 实现 Echo、Ping 和 Stats 的响应。

    server.start();
    loop.loop();
    return 0;
}

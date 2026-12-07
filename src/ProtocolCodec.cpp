#include "ProtocolCodec.h"
#include "TcpSession.h"
#include <QtEndian>
constexpr int MaxFrameBytes = 1048576;

namespace ProtocolCodec
{

    QByteArray encodeFrame(Command command, const QByteArray & arr,TcpSession* tcpsession)
    {
        // TODO 实现帧编码，遵守头文件中的长度和命令约定。

        uint8_t hexcmd=0x01;

        switch (command)
        {
            case (Command::Echo):
                hexcmd=0x01;
                break;
            case (Command::Ping):
                hexcmd=0x02;
                break;
            case (Command::Stats):
                hexcmd=0x03;
                break;
            default:
                QString msg="Command未知";
                emit tcpsession->errorOccurred(msg);
                return {};
                break;
        }
            // 只有大于一个字节才需要转换字节序

        const quint32 length = static_cast<quint32>(1 + arr.size());
        if (length+4>MaxFrameBytes)
        {
            return {};
        }
        QByteArray frame;
        frame.reserve(length);
        frame.resize(4);
        qToBigEndian(length, frame.data());
        // 只有frame data才是其数据，不能直接通过他的地址来写入数据

        frame.append(static_cast<char>(hexcmd));                  // 追加 1 字节命令字
        frame.append(arr);
        return frame;

        // 不能直接加，做的是整数加法，而非字节拼接
    }

    DecodeStatus decodeFrame
        (QByteArrayView view, Command &cmd, QByteArray &arr, qsizetype &framebytes)
    {
        // TODO 区分完整帧、残帧与非法帧，并遵守输出参数的约定。
        if (view.size()<5) return DecodeStatus::NeedMoreData;

        // view.constData() 指向第 0 个字节，qFromBigEndian<quint32> 会连续读取前 4 个字节，
        // 自动从大端序（网络字节序）翻回本机字节序，直接得到数值（比如 3）。
        const quint32 read_size = qFromBigEndian<quint32>(view.constData());

        if (read_size<1 || read_size>MaxFrameBytes-4 || static_cast<quint8>(view[4])<0x01 || static_cast<quint8>(view[4])>0x04)
        {
            return DecodeStatus::Invalid;
        }
        else if (view.size()<read_size+4)
        {
            return DecodeStatus::NeedMoreData;
        }
        else
        {
            framebytes=read_size+4;
            const auto Cmdpart = static_cast<quint8>(view[4]);
            cmd = static_cast<Command>(Cmdpart);

            arr=view.sliced(5,read_size-1).toByteArray();
            // 对于接收缓冲区的更新交给 tcpSession
            return DecodeStatus::Complete;
        }
    }
}

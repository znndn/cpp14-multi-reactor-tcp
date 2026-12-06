#include "ProtocolCodec.h"
#include "TcpSession.h"
#include <QtEndian>

namespace ProtocolCodec
{

    QByteArray encodeFrame(Command command, const QByteArray & arr)
    {
        // TODO 实现帧编码，遵守头文件中的长度和命令约定。

        uint8_t hexcmd=0x01;
        int length=1+arr.size();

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
                return {};
                break;
        }
            return {length+hexcmd+arr};
    }

    DecodeStatus decodeFrame
        (QByteArrayView view, Command &cmd, QByteArray &arr, qsizetype &size)
    {
        // TODO 区分完整帧、残帧与非法帧，并遵守输出参数的约定。
        if (view.size()<4) return DecodeStatus::NeedMoreData;

        int read_size=view.mid(0,4).toHex();

        if (read_size<1)
        {
            return DecodeStatus::Invalid;
        }
        else if (view.size()<read_size+4)
        {
            return DecodeStatus::NeedMoreData;
        }
        else
        {
            size=read_size;
            QByteArrayView  Cmdpart = view.sliced(4,1).toByteArray();
            cmd=static_cast<Command>(Cmdpart[0]);
            arr=view.sliced(5).toByteArray();
            // 对于接收缓冲区的更新交给 tcpSession
            return DecodeStatus::Complete;
        }
    }
}

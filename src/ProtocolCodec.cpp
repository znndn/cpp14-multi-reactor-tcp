#include "ProtocolCodec.h"
#include "TcpSession.h"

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
        int read_size=arr.mid(0,4).toInt();
        if (read_size!=arr.size()-4)
        {
            return DecodeStatus::Invalid;
        }

        return DecodeStatus::NeedMoreData;
    }

}

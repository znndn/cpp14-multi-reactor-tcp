#include "ProtocolCodec.h"
#include <QtEndian>

namespace ProtocolCodec
{
    static bool isSupportedCommand(Command command)
    {
        return command == Command::Echo || command == Command::Ping || command == Command::Stats;
    }

    // 协议编解码模块不应该依赖具体的 TCP 会话类，否则压测做不了
    QByteArray encodeFrame(Command command, const QByteArray & arr)
    {
        if (!isSupportedCommand(command) || arr.size() > kMaxPayloadBytes)
            return {};

        const quint32 length = static_cast<quint32>(kCommandBytes + arr.size());
        QByteArray frame;
        frame.reserve(kLengthBytes + length);
        frame.resize(kLengthBytes);
        qToBigEndian(length, frame.data());
        // 只有frame data才是其数据，不能直接通过他的地址来写入数据

        frame.append(static_cast<char>(command)); // 追加 1 字节命令字
        frame.append(arr);
        return frame;

        // 不能直接加，做的是整数加法，而非字节拼接
    }

    DecodeStatus decodeFrame
        (QByteArrayView view, Command &cmd, QByteArray &arr, qsizetype &framebytes)
    {
        if (view.size() < kLengthBytes) return DecodeStatus::NeedMoreData;

        // view.constData() 指向第 0 个字节，qFromBigEndian<quint32> 会连续读取前 4 个字节，
        // 自动从大端序（网络字节序）翻回本机字节序，直接得到数值（比如 3）。
        const quint32 read_size = qFromBigEndian<quint32>(view.constData());

        if (read_size < kCommandBytes || read_size > kMaxFrameBytes - kLengthBytes)
        {
            framebytes = 0;
            return DecodeStatus::Invalid;
        }
        if (view.size() < read_size + kLengthBytes)
            return DecodeStatus::NeedMoreData;

        framebytes = kLengthBytes + read_size;
        const auto command = static_cast<Command>(static_cast<quint8>(view[kLengthBytes]));
        if (!isSupportedCommand(command))
            return DecodeStatus::Invalid;

        cmd = command;
        arr = view.sliced(kLengthBytes + kCommandBytes, read_size - kCommandBytes).toByteArray();
        return DecodeStatus::Complete;
    }
}

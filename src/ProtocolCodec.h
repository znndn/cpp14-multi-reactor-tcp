#pragma once

#include <QByteArray>
#include <QByteArrayView>
#include <QtTypes>

class TcpSession;

namespace ProtocolCodec
{

    enum class Mode { Raw, Frame };
    enum class Command : quint8 { Echo = 0x01, Ping = 0x02, Stats = 0x03, NotFrame = 0x04};
    enum class DecodeStatus { Complete, NeedMoreData, Invalid };

    // 请求和响应使用同一格式。4 字节无符号大端长度，接 1 字节命令字，再接载荷。
    // 长度值包含命令字和载荷。载荷可以为空，整帧（含长度头）最多 1 MiB。
    inline constexpr qsizetype kLengthBytes = 4;
    inline constexpr qsizetype kCommandBytes = 1;
    inline constexpr qsizetype kMaxFrameBytes = 1024 * 1024;
    inline constexpr qsizetype kMaxPayloadBytes = kMaxFrameBytes - kLengthBytes - kCommandBytes;

    // 不支持的命令或超限的载荷返回空字节数组。
    QByteArray encodeFrame(Command command, const QByteArray &payload,TcpSession* tcpsession);

    // 只识别输入开头的一帧。仅 Complete 时写出命令、载荷及该帧占用的总字节数。
    // 残帧返回 NeedMoreData，非法长度或未知命令返回 Invalid。
    DecodeStatus decodeFrame(QByteArrayView input, Command &command, QByteArray &payload,
                             qsizetype &frameBytes);

}

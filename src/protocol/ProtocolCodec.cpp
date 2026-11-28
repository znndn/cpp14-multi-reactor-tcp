#include "protocol/ProtocolCodec.h"

namespace ProtocolCodec {

QByteArray encodeFrame(Command, const QByteArray &)
{
    // TODO 实现帧编码，遵守头文件中的长度和命令约定。
    return {};
}

DecodeStatus decodeFrame(QByteArrayView, Command &, QByteArray &, qsizetype &)
{
    // TODO 区分完整帧、残帧与非法帧，并遵守输出参数的约定。
    return DecodeStatus::NeedMoreData;
}

} // namespace ProtocolCodec

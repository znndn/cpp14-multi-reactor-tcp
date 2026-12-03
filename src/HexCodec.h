#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QStringView>

#include <optional>

namespace HexCodec {

// 返回以空格分隔的大写 HEX，例如 00 7F FF。
QString toHex(const QByteArray &bytes);

// 忽略空白。非法字符或奇数个十六进制数字返回 std::nullopt，空输入有效。
std::optional<QByteArray> fromHex(QStringView text);

QString formatTimestamp(const QDateTime &time);

} // namespace HexCodec

#include "HexCodec.h"

namespace HexCodec
{

    // 	将字节显示为十六进制（QByteArray → HEX）
    QString toHex(const QByteArray &bytes)
    {
        return QString::fromUtf8(bytes.toHex(' ').toUpper());
    }

    // 	将十六进制表示还原为字节（HEX → QByteArray）
    std::optional<QByteArray> fromHex(QStringView text)
    {
        QByteArray digits;
        digits.reserve(text.size());
        for (const QChar ch : text)
        {
            if (ch.isSpace())
                continue;

            const char16_t c = ch.unicode();
            const bool isHexDigit = (c >= u'0' && c <= u'9')
                                 || (c >= u'A' && c <= u'F')
                                 || (c >= u'a' && c <= u'f');
            if (!isHexDigit)
                return std::nullopt;

            digits.append(static_cast<char>(c));
        }

        if (digits.size() % 2 != 0)
            return std::nullopt;

        return QByteArray::fromHex(digits);
    }

    QString formatTimestamp(const QDateTime &time)
    {
        return time.toString(QStringLiteral("HH:mm:ss.zzz"));
    }

} // namespace HexCodec

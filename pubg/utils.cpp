#include "utils.h"

QString Utils::toLuaUnicode(const QString &text)
{
    QString result;
    for (const char byte : text.toLocal8Bit()) {
        const auto value = static_cast<unsigned char>(byte);
        if (value < 32 || value >= 127 || byte == '"' || byte == '\\')
            result += QStringLiteral("\\%1").arg(value, 3, 10, QLatin1Char('0'));
        else
            result += QLatin1Char(byte);
    }
    return result;
}

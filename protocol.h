#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <QString>
#include <QLatin1String>

namespace Protocol
{
    //Steuerbefehle
    inline constexpr QLatin1StringView Ping {"PING"};

    inline constexpr QLatin1StringView Pong {"PONG"};

    //Antwort-Präfixe
    inline constexpr QLatin1StringView OkPrefix {"OK:"};

    inline constexpr QLatin1StringView ErrorPrefix {"ERROR:"};

    //Fehlercodes vom PC
    inline constexpr QLatin1StringView ErrorTimeout {"TIMEOUT"};

    inline constexpr QLatin1StringView ErrorreservedWord {"RESERVED_WORD"};

    struct Response
    {
        enum class Type {Pong, Ok, Error, Unknown};

        Type type = Type::Unknown;

        QString payload;
    };

    Response parseLine(const QString &line);

    bool isReservedWord(const QString &text);
}

#endif // PROTOCOL_H

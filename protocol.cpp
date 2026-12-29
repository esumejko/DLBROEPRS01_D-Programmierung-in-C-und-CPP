#include "protocol.h"

namespace Protocol
{
    Response parseLine(const QString &line)
    {
        Response response;

        if (line == Pong)
        {
            response.type = Response::Type::Pong;
        }
        else if (line.startsWith(OkPrefix))
        {
            response.type = Response::Type::Ok;
            response.payload = line.mid(OkPrefix.size());
        }
        else if (line.startsWith(ErrorPrefix))
        {
            response.type = Response::Type::Error;
            response.payload = line.mid(ErrorPrefix.size());
        }

        return response;
    }

    bool isReservedWord(const QString &text)
    {
        const QString trimmed = text.trimmed();

        return trimmed == Ping || trimmed == Pong;
    }
}
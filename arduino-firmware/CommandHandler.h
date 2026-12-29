#pragma once

#ifndef COMMAND_HANDLER_H
#define COMMAND_HANDLER_H

#include <stddef.h>
#include "SerialManager.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    COMMAND_RESULT_PONG,    // Antwort auf PING
    COMMAND_RESULT_OK,      // Rechnung erfolgreich
    COMMAND_RESULT_ERROR    // Fehlermeldung erzeugt
} CommandResult;

// Verarbeitet eine empfangene Zeile und schreibt die Antwort nach response.
CommandResult command_handler_process(const char *line, char *response, size_t response_size);

// Fallback für Empfangfehler
CommandResult command_handler_receive_error(SerialManagerReadStatus status, char *response, size_t response_size);

#ifdef __cplusplus
}
#endif

#endif

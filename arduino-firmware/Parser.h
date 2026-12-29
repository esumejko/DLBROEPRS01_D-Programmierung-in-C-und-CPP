#pragma once

#ifndef PARSER_H
#define PARSER_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

    typedef struct
    {
        double op1;
        char operation;
        double op2;

    } CalculationRequest;

    typedef enum
    {
        PARSER_OK = 0,
        PARSER_INVALID_ARGUMENT,
        PARSER_EMPTY_INPUT,
        PARSER_INVALID_CHARACTER,
        PARSER_INVALID_NUMBER,
        PARSER_MISSING_OPERATOR,
        PARSER_INVALID_OPERATOR,
        PARSER_MISSING_OPERAND,
        PARSER_MULTIPLE_OPERATORS,
        PARSER_INVALID_BUFFER

    } ParserStatus;

	// Eingabe normalisieren (Leerzeichen entfernen, Kommas durch Punkte ersetzen)
    ParserStatus parser_normalize(char* input, size_t buffer_size);

	// Eingabe parsen
    ParserStatus parser_parse(const char* input, CalculationRequest* request);

#ifdef __cplusplus
}
#endif

#endif

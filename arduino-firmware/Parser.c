#include "Parser.h"
#include <ctype.h>
#include <stdlib.h>
#include <math.h>


static int is_operator(char character)
{
    return (character == '+' || character == '-' || character == '*' || character == '/');
}

static int parse_number(const char** position, double* value)
{
    const char* start = *position;
    const char* cursor = start;

    if (*cursor == '-')
    {
        cursor++;
    }

    // Mindestens eine Ziffer vor dem Dezimalpunkt
    if (!isdigit((unsigned char)*cursor))
    {
        return 0;
    }

    while (isdigit((unsigned char)*cursor))
    {
        cursor++;
    }

    // Optionaler Dezimalpunkt
    if (*cursor == '.')
    {
        cursor++;

        // Mindestens eine Ziffer nach dem Punkt
        if (!isdigit((unsigned char)*cursor))
        {
            return 0;
        }

        while (isdigit((unsigned char)*cursor))
        {
            cursor++;
        }
    }

    // Zahl in einen double umwandeln
    char* end_pointer;

    double result = strtod(start, &end_pointer);

    if (end_pointer != cursor || !isfinite(result))
    {
        return 0;
    }

    *value = result;
    *position = cursor;

    return 1;
}

ParserStatus parser_normalize(char* input, size_t buffer_size)
{
    if (input == NULL || buffer_size == 0)
    {
        return PARSER_INVALID_ARGUMENT;
    }

    // Prüfen, ob ein Nullterminator vorhanden ist
    size_t length = 0;

    while (length < buffer_size && input[length] != '\0')
    {
        length++;
    }

    if (length == buffer_size)
    {
        return PARSER_INVALID_BUFFER;
    }

    // Anfang und Ende der Eingabe bestimmen
    size_t start = 0;
    size_t end = length;

    while (start < end && isspace((unsigned char)input[start]))
    {
        start++;
    }

    while (end > start && isspace((unsigned char)input[end - 1]))
    {
        end--;
    }

    size_t write_index = 0;

    for (size_t read_index = start; read_index < end; read_index++)
    {
        char current = input[read_index];

        // Dezimalkomma durch Punkt ersetzen
        if (current == ',')
        {
            current = '.';
        }

        // Leerzeichen behandeln
        if (isspace((unsigned char)current))
        {
            size_t previous = read_index;
            size_t next = read_index + 1;

            // Vorheriges Nicht-Leerzeichen suchen
            while (previous > start)
            {
                previous--;

                if (!isspace((unsigned char)input[previous]))
                {
                    break;
                }
            }

            // Nächstes Nicht-Leerzeichen suchen
            while (next < end &&isspace((unsigned char)input[next]))
            {
                next++;
            }

            int previous_is_operator = is_operator(input[previous]);

            int next_is_operator = (next < end && is_operator(input[next]));

            // Leerzeichen direkt an Operatoren werden entfernt
            if (previous_is_operator || next_is_operator)
            {
                continue;
            }
        }

        input[write_index++] = current;
    }

    input[write_index] = '\0';

    if (write_index == 0)
    {
        return PARSER_EMPTY_INPUT;
    }

    return PARSER_OK;
}


// Rechenausdruck analysieren
ParserStatus parser_parse(const char* input, CalculationRequest* request)
{
    if (input == NULL || request == NULL)
    {
        return PARSER_INVALID_ARGUMENT;
    }

    if (*input == '\0')
    {
        return PARSER_EMPTY_INPUT;
    }

    const char* position = input;

    // Erste Zahl lesen
    if (!parse_number(&position, &request->op1))
    {
        return PARSER_INVALID_NUMBER;
    }

    // Prüfen, ob ein Operator folgt
    if (*position == '\0')
    {
        return PARSER_MISSING_OPERATOR;
    }

    if (!is_operator(*position))
    {
        return PARSER_INVALID_OPERATOR;
    }

    request->operation = *position;

    position++;

    // Prüfen, ob die zweite Zahl vorhanden ist
    if (*position == '\0')
    {
        return PARSER_MISSING_OPERAND;
    }

    // Zweite Zahl lesen
    if (!parse_number(&position, &request->op2))
    {
        return PARSER_INVALID_NUMBER;
    }

    // Prüfen, ob der Ausdruck vollständig verarbeitet wurde
    if (*position != '\0')
    {
        if (is_operator(*position))
        {
            return PARSER_MULTIPLE_OPERATORS;
        }

        return PARSER_INVALID_CHARACTER;
    }

    return PARSER_OK;
}


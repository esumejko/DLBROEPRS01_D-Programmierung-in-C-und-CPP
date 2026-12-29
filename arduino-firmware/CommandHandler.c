#include "CommandHandler.h"
#include "Protocol.h"
#include "Parser.h"
#include "Calculator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
 
// Parser-Fehler in Protokoll-Fehlercodes umwandeln
static const char *parser_error_code(ParserStatus status)
{
    switch (status)
    {
        case PARSER_INVALID_ARGUMENT:   return PROTOCOL_ERR_INVALID_ARGUMENT;
        case PARSER_EMPTY_INPUT:        return PROTOCOL_ERR_EMPTY_INPUT;
        case PARSER_INVALID_CHARACTER:  return PROTOCOL_ERR_INVALID_CHARACTER;
        case PARSER_INVALID_NUMBER:     return PROTOCOL_ERR_INVALID_NUMBER;
        case PARSER_MISSING_OPERATOR:   return PROTOCOL_ERR_MISSING_OPERATOR;
        case PARSER_INVALID_OPERATOR:   return PROTOCOL_ERR_INVALID_OPERATOR;
        case PARSER_MISSING_OPERAND:    return PROTOCOL_ERR_MISSING_OPERAND;
        case PARSER_MULTIPLE_OPERATORS: return PROTOCOL_ERR_MULTIPLE_OPERATORS;
        case PARSER_INVALID_BUFFER:     return PROTOCOL_ERR_INVALID_BUFFER;
        default:                        return PROTOCOL_ERR_PARSER;
    }
}
 
// Calculator-Fehler in Protokoll-Fehlercodes umwandeln (frueher in der .ino)
static const char *calculator_error_code(CalculatorStatus status)
{
    switch (status)
    {
        case CALCULATOR_INVALID_ARGUMENT:    return PROTOCOL_ERR_INVALID_ARGUMENT;
        case CALCULATOR_INVALID_OPERATOR:    return PROTOCOL_ERR_INVALID_OPERATOR;
        case CALCULATOR_DIVISION_BY_ZERO:    return PROTOCOL_ERR_DIVISION_BY_ZERO;
        case CALCULATOR_RESULT_OUT_OF_RANGE: return PROTOCOL_ERR_RESULT_OUT_OF_RANGE;
        default:                             return PROTOCOL_ERR_CALCULATION;
    }
}
 
static CommandResult write_error(const char *code, char *response, size_t response_size)
{
    snprintf(response, response_size, "%s%s", PROTOCOL_ERROR_PREFIX, code);
    return COMMAND_RESULT_ERROR;
}

#if defined(__AVR__)
static void remove_trailing_zeros(char *number)
{
    char *dot = strchr(number, '.');
    if (dot == NULL)
    {
        return;
    }

    char *end = number + strlen(number) - 1;
    while (end > dot && *end == '0')
    {
        *end = '\0';
        end--;
    }

    if (end == dot)
    {
        *dot = '\0';
    }
}
#endif

static void  format_result(double value, char *number, size_t number_size)
{
    #if defined(__AVR__)
    double magnitude = fabs(value);

    //Für sehr grosse und sehr kleine Zahlen, passend für 16 Zeichen
    if (magnitude != 0.0 && (magnitude >= 1e7 || magnitude < 1e-4))
    {
        dtostre(value, number, PROTOCOL_RESULT_DIGITS - 1 , 0);
        return;
    }

    int digits_before_point = (magnitude >= 1.0) ? (int)floor(log10(magnitude)) + 1 : 0;
    int decimals = PROTOCOL_RESULT_DIGITS - digits_before_point;

    if (magnitude > 0.0 && magnitude < 1.0)
    {
        decimals += -(int)floor(log10(magnitude)) - 1;
    }

    if (decimals < 0)
    {
        decimals = 0;
    }

    if (decimals > 10)
    {
        decimals = 10;
    }

    dtostrf(value, 1, (unsigned char)decimals, number);
    remove_trailing_zeros(number);
    (void)number_size;
    #else
    snprintf(number, number_size, "%.*g", PROTOCOL_RESULT_DIGITS, value);
    #endif
}
 
CommandResult command_handler_process(const char *line, char *response, size_t response_size)
{
    if (line == NULL || response == NULL || response_size == 0)
    {
        return COMMAND_RESULT_ERROR;
    }
 
    //Lebenszeichen
    if (strcmp(line, PROTOCOL_PING) == 0)
    {
        snprintf(response, response_size, "%s", PROTOCOL_PONG);
        return COMMAND_RESULT_PONG;
    }
 
    // Kopie anlegen, weil parser_normalize den Text verändert
    char input[SERIAL_MANAGER_BUFFER_SIZE];
    snprintf(input, sizeof(input), "%s", line);
 
    CalculationRequest request;
    ParserStatus parser_status = parser_normalize(input, sizeof(input));
 
    if (parser_status == PARSER_OK)
    {
        parser_status = parser_parse(input, &request);
    }
 
    if (parser_status != PARSER_OK)
    {
        return write_error(parser_error_code(parser_status), response, response_size);
    }
 
    double result = 0.0;
    CalculatorStatus calculator_status = calculator_calculate(&request, &result);
 
    if (calculator_status != CALCULATOR_OK)
    {
        return write_error(calculator_error_code(calculator_status), response, response_size);
    }

    char number [32];
    format_result(result, number, sizeof(number));
 
    snprintf(response, response_size, "%s%s", PROTOCOL_OK_PREFIX, number);
    return COMMAND_RESULT_OK;
}
 
CommandResult command_handler_receive_error(SerialManagerReadStatus status, char *response, size_t response_size)
{
    if (status == SERIAL_MANAGER_MESSAGE_TOO_LONG)
    {
        return write_error(PROTOCOL_ERR_MESSAGE_TOO_LONG, response, response_size);
    }
 
    return write_error(PROTOCOL_ERR_RECEIVE, response, response_size);
}
 
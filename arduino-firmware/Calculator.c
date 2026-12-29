#include "Calculator.h"
#include <math.h>


CalculatorStatus calculator_calculate(const CalculationRequest* request, double* result)
{
    // Parameter überprüfen
    if (request == NULL || result == NULL)
    {
        return CALCULATOR_INVALID_ARGUMENT;
    }

    // Rechenoperation auswählen
    switch (request->operation)
    {
        case '+':
            *result = request->op1 + request->op2;
            break;

        case '-':
            *result = request->op1 - request->op2;
            break;

        case '*':
            *result = request->op1 * request->op2;
            break;

        case '/':
            // Division durch null abfangen
            if (request->op2 == 0.0)
            {
                return CALCULATOR_DIVISION_BY_ZERO;
            }

            *result = request->op1 / request->op2;
            break;

    default:
        return CALCULATOR_INVALID_OPERATOR;
    }

    // Überlauf oder ungültiges Ergebnis erkennen
    if (!isfinite(*result))
    {
        return CALCULATOR_RESULT_OUT_OF_RANGE;
    }

    if (*result == 0.0)
    {
        *result = 0.0;
    }

    return CALCULATOR_OK;
}

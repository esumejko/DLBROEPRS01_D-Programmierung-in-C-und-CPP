#pragma once

#ifndef CALCULATOR_H
#define CALCULATOR_H

#include "Parser.h"

#ifdef __cplusplus
extern "C" {
#endif

    typedef enum
    {
        CALCULATOR_OK = 0,
        CALCULATOR_INVALID_ARGUMENT,
        CALCULATOR_INVALID_OPERATOR,
        CALCULATOR_DIVISION_BY_ZERO,
        CALCULATOR_RESULT_OUT_OF_RANGE

    } CalculatorStatus;

    CalculatorStatus calculator_calculate(const CalculationRequest* request, double* result);

#ifdef __cplusplus
}
#endif

#endif

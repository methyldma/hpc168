#ifndef IO_LIB
#define IO_LIB

#include "io.h"

readInputPin(pinNum, &value)
{
    if ((pinNum < 0) || (pinNum >= INPUT_PINS_MAX))
        return false;

    value = GetVar(inputPinsAddr[pinNum]);

    return true;
}

#endif // IO_LIB
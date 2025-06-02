#ifndef IO_H
#define IO_H

#define INPUT_PINS_MAX 9

new inputPinsAddr[INPUT_PINS_MAX] = [
    GetVarAddr(STATUS_OF_IN0), GetVarAddr(STATUS_OF_IN1), GetVarAddr(STATUS_OF_IN2),
    GetVarAddr(STATUS_OF_IN3), GetVarAddr(STATUS_OF_IN4), GetVarAddr(STATUS_OF_IN5),
    GetVarAddr(STATUS_OF_IN6), GetVarAddr(STATUS_OF_IN7), GetVarAddr(STATUS_OF_IN8)
];

#endif // IO_H
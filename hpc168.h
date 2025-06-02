#ifndef HPC168_H
#define HPC168_H
//!{ ===========================================================================
//!{ Заголовок драйвера HPC168 =================================================
//!{ ===========================================================================

// HPC168 Profile and Protocol.pdf
// HPC168 Installation and Adjustment.pdf

// Режим отладки
//#define HPC168_DEBUG

// Общие
//! Флаг статуса функций HPC168 
#define HPC168_OK true // успешный результат операции
#define HPC168_ERROR false // общая ошибка

#define QUANTITY_ATTEMPTS_REQUEST_DEFAULT 3
#define HPC168_WAIT_TIME_MS 50

// Параметры порта
#define HPC168_PORT_NUMBER 2
#define HPC168_PORT_TIMEOUT 1000
#define HPC168_PORT_STOPBITS_ONE 0
#define HPC168_PORT_PARITY_NONE 0 
#define HPC168_PORT_BUFFER_SIZE 50
#define HPC168_PORT_AVAILABLE_SPEED_NUMS 7
#define HPC168_SPEED_2400 2400
#define HPC168_SPEED_4800 4800
#define HPC168_SPEED_9600 9600
#define HPC168_SPEED_19200 19200
#define HPC168_SPEED_38400 38400
#define HPC168_SPEED_57600 57600
#define HPC168_SPEED_115200 115200

#define HPC168_ADDRESS_MIN 1
#define HPC168_ADDRESS_MAX 247

// Команды датчика hpc168 - запрос
#define HPC168_REQUEST_COMMAND_RESET 0x12
#define HPC168_REQUEST_COMMAND_GET_PASSENGERS 0x13

// Команды датчика hpc168 - ответ
#define HPC168_RESPONSE_COMMAND_RESET 0x92
#define HPC168_RESPONSE_COMMAND_GET_PASSENGERS 0x93

#define HPC168_RESPONSE_RESET_OK 0x06
#define HPC168_RESPONSE_RESET_ERROR 0x15

// Параметры asciiHex
#define HPC168_ASCII_START_SYMBOL 0x02
#define HPC168_ASCII_END_SYMBOL 0x03
#define HPC168_ASCII_DATA_POS 1

// adu
#define HPC168_ADU_REQUEST_SIZE 5
#define HPC168_ADU_PDU_POS 2 
#define HPC168_ADU_ADDRESS_POS 0
#define HPC168_ADU_ADDRESS_LEN 2
#define HPC168_ADU_COMMAND_POS 2
#define HPC168_ADU_COMMAND_LEN 1
#define HPC168_ADU_DATA_POS 4
#define HPC168_ADU_STATUS_RESET_POS HPC168_ADU_DATA_POS
#define HPC168_ADU_DATA_PASSENGERS_IN_POS HPC168_ADU_DATA_POS
#define HPC168_ADU_DATA_PASSENGERS_OUT_POS HPC168_ADU_DATA_PASSENGERS_IN_POS + 4 
#define HPC168_ADU_DATA_SIZE HPC168_PORT_BUFFER_SIZE
#define HPC168_ADU_RESPONSE_DATA_SIZE_MIN 6
#define HPC168_ADU_RESPONSE_DATA_SIZE_MAX 21

#define HPC168_TRANSCEIVER_DATA [ \
            .buf{HPC168_PORT_BUFFER_SIZE}, \
            .bufSize, \
            .data{HPC168_ADU_DATA_SIZE}, \
            .dataSize, \
]

// Публичные функции
hpc168init(baudrate=HPC168_SPEED_9600);
hpc168reset(address);
hpc168resetAndWait(address, waitTime=HPC168_WAIT_TIME_MS);
hpc168resetWithRetries(address, waitTime=HPC168_WAIT_TIME_MS, quantityAttempts=QUANTITY_ATTEMPTS_REQUEST_DEFAULT);
hpc168getPassengers(address, &passengersIn, &passengersOut, swapPassengers=false);
hpc168getPassengersAndWait(address, &passengersIn, &passengersOut, swapPassengers=false, waitTime=HPC168_WAIT_TIME_MS);
hpc168getPassengersWithRetries(address, &passengersIn, &passengersOut, swapPassengers=false, waitTime=HPC168_WAIT_TIME_MS, quantityAttempts=QUANTITY_ATTEMPTS_REQUEST_DEFAULT);
hpc168isBaudRateValid(baudrate);
hpc168isAddrValid(addr);

// Приватные функции
hpc168getResponseToRequest(obj[HPC168_TRANSCEIVER_DATA], address, command);
hpc168sendCommand(obj[HPC168_TRANSCEIVER_DATA], address, command);
hpc168readBuf(obj[HPC168_TRANSCEIVER_DATA]);
hpc168checksumCalc(const data{}, dataSize, &checksum);
hpc168isDataValid(const obj[HPC168_TRANSCEIVER_DATA]);
hpc168getCommandFromResponse(const obj[HPC168_TRANSCEIVER_DATA], &command);
hpc168getStatusResetFromResponse(const obj[HPC168_TRANSCEIVER_DATA], &statusReset);
hpc168getPassengersFromResponse(const obj[HPC168_TRANSCEIVER_DATA], &passengersIn, &passengersOut);
hpc168viewDiagRcvBuf(const obj[HPC168_TRANSCEIVER_DATA]);
hpc168viewDiagRqBuf(const obj[HPC168_TRANSCEIVER_DATA]);
hpc168viewDiagRcvData(const obj[HPC168_TRANSCEIVER_DATA]);
hpc168viewDiagRqData(const obj[HPC168_TRANSCEIVER_DATA]);

#endif // HPC168_H
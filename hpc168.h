#ifndef HPC168_H
#define HPC168_H

//! Общие
//! Флаг статуса функций HPC168 
#define HPC168_OK true // успешный результат операции
#define HPC168_ERROR false // общая ошибка

#define HPC168_QUANTITY_ATTEMPTS_REQ_DEF 3
#define HPC168_WAIT_TIME_MS 1000


#define HPC168_SPEED_2400 2400
#define HPC168_SPEED_4800 4800
#define HPC168_SPEED_9600 9600
#define HPC168_SPEED_19200 19200
#define HPC168_SPEED_38400 38400
#define HPC168_SPEED_57600 57600
#define HPC168_SPEED_115200 115200

#define HPC168_ADDRESS_MIN 1
#define HPC168_ADDRESS_MAX 247

//! Команды датчика hpc168 - запрос
#define HPC168_REQUEST_COMMAND_RESET 0x12
#define HPC168_REQUEST_COMMAND_GET_PASSENGERS 0x13

//! Команды датчика hpc168 - ответ
#define HPC168_RESPONSE_COMMAND_RESET 0x92
#define HPC168_RESPONSE_COMMAND_GET_PASSENGERS 0x93

#define HPC168_RESPONSE_RESET_OK 0x06

//! Параметры asciiHex
#define HPC168_ASCII_START_SYMBOL 0x02
#define HPC168_ASCII_START_SYMBOL_POS 0
#define HPC168_ASCII_START_SYMBOL_LEN 1
#define HPC168_ASCII_FRAME_START_POS (HPC168_ASCII_START_SYMBOL_POS + HPC168_ASCII_START_SYMBOL_LEN)
#define HPC168_ASCII_END_SYMBOL 0x03
#define HPC168_ASCII_END_SYMBOL_POS 0
#define HPC168_ASCII_END_SYMBOL_LEN 1
#define HPC168_ASCII_START_PLUS_END_SIZE (HPC168_ASCII_START_SYMBOL_LEN + HPC168_ASCII_END_SYMBOL_LEN)
#define HPC168_ASCII_DATA_POS 1
#define HPC168_1BYTE_IN_ASCII_SIZE 2

//! frame data
#define HPC168_FRAME_ADDRESS_POS 0
#define HPC168_FRAME_ADDRESS_LEN 2
#define HPC168_FRAME_COMMAND_POS (HPC168_FRAME_ADDRESS_POS + HPC168_FRAME_ADDRESS_LEN)
#define HPC168_FRAME_COMMAND_LEN 1
#define HPC168_FRAME_LEN_POS (HPC168_FRAME_COMMAND_POS + HPC168_FRAME_COMMAND_LEN)
#define HPC168_FRAME_LEN_LEN 1
#define HPC168_FRAME_DATA_POS (HPC168_FRAME_LEN_POS + HPC168_FRAME_LEN_LEN)
#define HPC168_FRAME_STATUS_RESET_POS HPC168_FRAME_DATA_POS
#define HPC168_FRAME_STATUS_RESET_LEN 1
#define HPC168_FRAME_DATA_PASSENGERS_IN_POS HPC168_FRAME_DATA_POS
#define HPC168_FRAME_DATA_PASSENGERS_IN_LEN 4
#define HPC168_FRAME_DATA_PASSENGERS_OUT_POS (HPC168_FRAME_DATA_PASSENGERS_IN_POS + HPC168_FRAME_DATA_PASSENGERS_IN_LEN)
#define HPC168_FRAME_DATA_PASSENGERS_OUT_LEN 4
#define HPC168_FRAME_DATA_DATE_POS (HPC168_FRAME_DATA_PASSENGERS_OUT_POS + HPC168_FRAME_DATA_PASSENGERS_OUT_LEN)
#define HPC168_FRAME_DATA_DATE_LEN 8
#define HPC168_FRAME_DATA_CHECKSUM_POS (HPC168_FRAME_DATA_DATE_POS + HPC168_FRAME_DATA_DATE_LEN)
#define HPC168_FRAME_DATA_CHECKSUM_LEN 1
#define HPC168_FRAME_REQUEST_SIZE (HPC168_FRAME_ADDRESS_LEN + HPC168_FRAME_COMMAND_LEN + HPC168_FRAME_LEN_LEN + HPC168_FRAME_DATA_CHECKSUM_LEN)
#define HPC168_ASCII_FRAME_REQUEST_SIZE (HPC168_FRAME_REQUEST_SIZE * HPC168_1BYTE_IN_ASCII_SIZE + HPC168_ASCII_START_PLUS_END_SIZE)
#define HPC168_FRAME_DATA_SIZE (HPC168_FRAME_ADDRESS_LEN + HPC168_FRAME_COMMAND_LEN + HPC168_FRAME_LEN_LEN + HPC168_FRAME_DATA_PASSENGERS_IN_LEN + HPC168_FRAME_DATA_PASSENGERS_OUT_LEN + HPC168_FRAME_DATA_DATE_LEN + HPC168_FRAME_DATA_CHECKSUM_LEN)
#define HPC168_ASCII_FRAME_DATA_SIZE (HPC168_FRAME_DATA_SIZE * HPC168_1BYTE_IN_ASCII_SIZE + HPC168_ASCII_START_PLUS_END_SIZE)


#define HPC168_RESPONSE_RESET_DATA_SIZE (HPC168_FRAME_REQUEST_SIZE + HPC168_FRAME_STATUS_RESET_LEN)
#define HPC168_RESPONSE_GET_PAS_DATA_SIZE HPC168_FRAME_DATA_SIZE

//! Параметры порта
#define HPC168_PORT_NUMBER 2
#define HPC168_PORT_TIMEOUT 1000
#define HPC168_PORT_STOPBITS 0
#define HPC168_PORT_PARITY 0 
#define HPC168_PORT_BUFFER_SIZE HPC168_ASCII_FRAME_DATA_SIZE

#define HPC168_TRANSCEIVER_DATA [ \
            .data{HPC168_ASCII_FRAME_DATA_SIZE}, \
            .dataSize, \
]

new const g_hpc168portSpeed[] = [
    HPC168_SPEED_2400, HPC168_SPEED_4800,
    HPC168_SPEED_9600, HPC168_SPEED_19200,
    HPC168_SPEED_38400, HPC168_SPEED_57600,
    HPC168_SPEED_115200
];

/**
 * @brief Инициализировать порт для работы с HPC168
 * @param[in] baudrate установленная скорость обмена данными
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
forward stock hpc168init(baudrate);

/**
 * @brief Многократная попытка очистить регистры датчика
 * @param[in] address Адрес датчика
 * @param[in] quantityAttempts Количество попыток
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
forward stock hpc168reset(address, quantityAttempts = HPC168_QUANTITY_ATTEMPTS_REQ_DEF);

/**
 * @brief Многократная попытка получить данные о пассажирах с датчика
 * @param[in] address Адрес датчика
 * @param[out] passengersIn Количество вошедших пассажиров
 * @param[out] passengersOut Количество вышедших пассажиров
 * @param[in] quantityAttempts Количество попыток
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
forward stock hpc168requestPassAmount(address, &passengersIn, &passengersOut, quantityAttempts = HPC168_QUANTITY_ATTEMPTS_REQ_DEF);

/**
 * @brief Проверить baudRate на корректность
 * @param[in] baudRate Скорость обмена данными, бит/с
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
forward stock hpc168isBaudRateValid(baudrate);

/**
 * @brief Проверить адрес датчика на принадлежность к допустимому диапазону
 * @param[in] addr Адрес датчика
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
forward stock hpc168isAddrValid(addr);

#endif //!< HPC168_H
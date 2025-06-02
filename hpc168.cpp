#ifndef HPC168_LIB
#define HPC168_LIB
//!{ ===========================================================================
//!{ Драйвер HPC168 ============================================================
//!{ ===========================================================================

#include "hpc168.h"
#include "gs_el_lib\numeric\numeric.h"
#include "gs_el_lib\numeric\numeric.cpp"
#include "gs_el_lib\array\array.h"
#include "gs_el_lib\array\array.cpp"
#include "gs_el_lib\string\string.h"
#include "gs_el_lib\string\string.cpp"
#include "gs_el_lib\diag\diag.h"
#include "gs_el_lib\diag\diag.cpp"

new client[HPC168_TRANSCEIVER_DATA];

// Публичные функции
/**
 * @brief Инициализировать порт для работы с HPC168
 * @param[in] baudrate Индекс открываемого порта
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168init(baudrate = HPC168_SPEED_9600)
{
    if (!hpc168isBaudRateValid(baudrate))
        return HPC168_ERROR;

    return PortInit(HPC168_PORT_NUMBER, baudrate, HPC168_PORT_BUFFER_SIZE, HPC168_PORT_STOPBITS_ONE, HPC168_PORT_PARITY_NONE);
}

/**
 * @brief Очистить регистры данных датчика
 * @param[in] address Адрес датчика
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168reset(address)
{
    if (!hpc168isAddrValid(address))
    {
#ifdef HPC168_DEBUG
        Diagnostics("hpc168: invalid address %d", address);
#endif

        return HPC168_ERROR;
    }

    if (!hpc168getResponseToRequest(client, address, HPC168_REQUEST_COMMAND_RESET))
        return HPC168_ERROR;

    new valueReset;
    if (!hpc168getStatusResetFromResponse(client, valueReset))
        return HPC168_ERROR;

    if (valueReset == HPC168_RESPONSE_RESET_OK)
    {
#ifdef HPC168_DEBUG
        Diagnostics("hpc168: %d reset - ok", client);
#endif

        return HPC168_OK;
    }

    return HPC168_ERROR;
}

/**
 * @brief Очистить регистры данных датчика с последующим ожиданием
 * @param[in] address Адрес датчика
 * @param[in] waitTime Время ожидания в мс
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168resetAndWait(address, waitTime = HPC168_WAIT_TIME_MS)
{
    if (!hpc168reset(address))
        return HPC168_ERROR;

    Delay(waitTime);

    return HPC168_OK;
}

/**
 * @brief Многократная попытка очистить регистры датчика
 * @param[in] address Адрес датчика
 * @param[in] waitTime Время ожидания в мс
 * @param[in] quantityAttempts Количество попыток
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168resetWithRetries(address, waitTime = HPC168_WAIT_TIME_MS, quantityAttempts = QUANTITY_ATTEMPTS_REQUEST_DEFAULT)
{
    for (new i = 0; i < quantityAttempts; i++)
    {
        if (!hpc168resetAndWait(address, waitTime))
            continue;
        else
            return HPC168_OK;
    }

    return HPC168_ERROR;
}

/**
 * @brief Получить данные о пассажирах с датчика
 * @param[in] address Адрес датчика
 * @param[out] passengersIn Значение вошедших пассажиров
 * @param[out] passengersOut Значение вышедших пассажиров
 * @param[in] swapPassengers Признак необходимости поменять местами значения вошедших/вышедших пассажиров
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getPassengers(address, &passengersIn, &passengersOut, swapPassengers = false)
{
    if (!hpc168isAddrValid(address))
    {
#ifdef HPC168_DEBUG
        Diagnostics("hpc168: invalid address %d", address);
#endif

        return HPC168_ERROR;
    }

    if (!hpc168getResponseToRequest(client, address, HPC168_REQUEST_COMMAND_GET_PASSENGERS))
        return HPC168_ERROR;

    if (!hpc168getPassengersFromResponse(client, passengersIn, passengersOut))
        return HPC168_ERROR;

    if (swapPassengers)
    {
        new tmp;
        tmp = passengersIn;
        passengersIn = passengersOut;
        passengersOut = tmp;
    }

#ifdef HPC168_DEBUG
    Diagnostics("hpc168: %d", address);
    Diagnostics("hpc168: passengersIn = %d, passengersOut = %d", passengersIn, passengersOut);
#endif

    return HPC168_OK;
}

/**
 * @brief Получить данные о пассажирах с датчика с последующим ожиданием
 * @param[in] address Адрес датчика
 * @param[out] passengersIn Значение вошедших пассажиров
 * @param[out] passengersOut Значение вышедших пассажиров
 * @param[in] swapPassengers Признак необходимости поменять местами значения вошедших/вышедших пассажиров
 * @param[in] waitTime Время ожидания в мс
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getPassengersAndWait(address, &passengersIn, &passengersOut, swapPassengers = false, waitTime = HPC168_WAIT_TIME_MS)
{
    if (!hpc168getPassengers(address, passengersIn, passengersOut, swapPassengers))
        return HPC168_ERROR;

    Delay(HPC168_WAIT_TIME_MS);

    return HPC168_OK;
}

/**
 * @brief Многократная попытка получить данные о пассажирах с датчика
 * @param[in] address Адрес датчика
 * @param[out] passengersIn Значение вошедших пассажиров
 * @param[out] passengersOut Значение вышедших пассажиров
 * @param[in] swapPassengers Признак необходимости поменять местами значения вошедших/вышедших пассажиров
 * @param[in] waitTime Время ожидания в мс
 * @param[in] quantityAttempts Количество попыток
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getPassengersWithRetries(address, &passengersIn, &passengersOut, swapPassengers = false, waitTime = HPC168_WAIT_TIME_MS, quantityAttempts = QUANTITY_ATTEMPTS_REQUEST_DEFAULT)
{
    for (new i = 0; i < quantityAttempts; i++)
    {
        if (!hpc168getPassengersAndWait(address, passengersIn, passengersOut, swapPassengers, waitTime))
            continue;
        else
            return HPC168_OK;
    }

    return HPC168_ERROR;
}

/**
 * @brief Проверить baudRate на корректность
 * @param[in] baudRate Скорость обмена данными, бит/с
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168isBaudRateValid(baudrate)
{
    new portSpeed[HPC168_PORT_AVAILABLE_SPEED_NUMS] = [
        HPC168_SPEED_2400, HPC168_SPEED_4800,
        HPC168_SPEED_9600, HPC168_SPEED_19200,
        HPC168_SPEED_38400, HPC168_SPEED_57600,
        HPC168_SPEED_115200
    ];

    for (new i; i < HPC168_PORT_AVAILABLE_SPEED_NUMS; i++)
    {
        if (baudrate == portSpeed[i])
            return HPC168_OK;
    }

    return HPC168_ERROR;
}

/**
 * @brief Проверить адрес датчика на принадлежность к допустимому диапазону
 * @param[in] addr Адрес датчика
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168isAddrValid(addr)
{
    return (addr >= HPC168_ADDRESS_MIN) && (addr <= HPC168_ADDRESS_MAX);
}

// Приватные функции

/**
 * @brief Получить ответ датчика на отправленную команду
 * @param[inout] obj Объект приемопередатчика
 * @param[in] address Адрес датчика
 * @param[in] command Команда датчику
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getResponseToRequest(obj[HPC168_TRANSCEIVER_DATA], address, command)
{
    hpc168sendCommand(obj, address, command);

    if (!hpc168readBuf(obj))
        return HPC168_ERROR;

    obj.dataSize = asciiHexStr2array(obj.buf, obj.bufSize, HPC168_ASCII_DATA_POS, obj.data, HPC168_ADU_DATA_SIZE);

    if (!hpc168isDataValid(obj))
    {
#ifdef HPC168_DEBUG
        Diagnostics("hpc168: %d incorrect checksum", address);
#endif

        return HPC168_ERROR;
    }

#ifdef HPC168_DEBUG
    hpc168viewDiagRcvData(obj);
#endif

    return HPC168_OK;
}

/**
 * @brief Сформировать и отправить запрос датчику
 * @param[inout] obj Объект приемопередатчика
 * @param[in] address Адрес датчика
 * @param[in] command Команда датчику
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168sendCommand(obj[HPC168_TRANSCEIVER_DATA], address, command)
{
    new len = 0;
    obj.dataSize = 0;

    obj.data{obj.dataSize++} = address >> 8;
    obj.data{obj.dataSize++} = address & 0xFF;
    obj.data{obj.dataSize++} = command & 0xFF;
    obj.data{obj.dataSize++} = len & 0xFF;

    new checksum;
    if (!hpc168checksumCalc(obj.data, obj.dataSize, checksum))
        return HPC168_ERROR;

    obj.data{obj.dataSize++} = checksum;

    if (!toAsciiHex(obj.data, HPC168_ADU_DATA_SIZE, obj.dataSize))
        return HPC168_ERROR;

    obj.dataSize += obj.dataSize;

    obj.bufSize = 0;

    obj.buf{obj.bufSize++} = HPC168_ASCII_START_SYMBOL;
    obj.bufSize += insertArrayStr(obj.buf, HPC168_ASCII_DATA_POS, HPC168_PORT_BUFFER_SIZE, obj.data, obj.dataSize);
    obj.buf{obj.bufSize++} = HPC168_ASCII_END_SYMBOL;

#ifdef HPC168_DEBUG
    hpc168viewDiagRqBuf(obj);
#endif

    PortWrite(HPC168_PORT_NUMBER, obj.buf, obj.bufSize);

    return HPC168_OK;
}

/**
 * @brief Получить от датчика данные в буфер
 * @param[inout] obj Объект приемопередатчика
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168readBuf(obj[HPC168_TRANSCEIVER_DATA])
{
    new byte;
    obj.bufSize = 0;

    if (!PortRead(HPC168_PORT_NUMBER, byte, HPC168_PORT_TIMEOUT))
        return HPC168_ERROR;

    if ((byte & 0xFF) != HPC168_ASCII_START_SYMBOL)
        return HPC168_ERROR;

    obj.buf{obj.bufSize++} = byte & 0xFF;

    for (; (obj.bufSize < HPC168_PORT_BUFFER_SIZE) || (obj.buf{obj.bufSize} != HPC168_ASCII_END_SYMBOL); obj.bufSize++)
    {
        if (PortRead(HPC168_PORT_NUMBER, byte, HPC168_PORT_TIMEOUT))
            obj.buf{obj.bufSize} = byte & 0xFF;
        else
            break;
    }

    if (obj.bufSize == 0)
        return HPC168_ERROR;

#ifdef HPC168_DEBUG
    hpc168viewDiagRcvBuf(obj);
#endif

    return HPC168_OK;
}

/**
 * @brief Вычислить контрольную сумму принятого пакета данных от датчика
 * @param[in] data Массив с пакетом данных
 * @param[in] dataSize Размер массива с пакетом данных
 * @return checksum Контрольная сумма
 */
hpc168checksumCalc(const data{}, dataSize, &checksum)
{
    if ((dataSize == 0) || (dataSize > HPC168_ADU_DATA_SIZE))
        return HPC168_ERROR;

    checksum = arrayPlusStr(data, dataSize - 1) & 0xFF;

    return HPC168_OK;
}

/**
 * @brief Проверить пакет данных от датчика на корректность
 * @param[in] obj Объект приемопередатчика
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168isDataValid(const obj[HPC168_TRANSCEIVER_DATA])
{
    if ((obj.dataSize != HPC168_ADU_RESPONSE_DATA_SIZE_MIN) && (obj.dataSize != HPC168_ADU_RESPONSE_DATA_SIZE_MAX))
        return HPC168_ERROR;

    new checksum;
    if (!hpc168checksumCalc(obj.data, obj.dataSize, checksum))
        return HPC168_ERROR;

    return (checksum == obj.data{obj.dataSize - 1}) ? HPC168_OK : HPC168_ERROR;
}

/**
 * @brief Получить код команды из принятого пакета данных датчика
 * @param[in] obj Объект приемопередатчика
 * @param[out] command Код команды при успешном возврате
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getCommandFromResponse(const obj[HPC168_TRANSCEIVER_DATA], &command)
{
    return array2num8unSign(obj.data, HPC168_ADU_COMMAND_POS, obj.dataSize, command);
}

/**
 * @brief Получить статус сброса из принятого пакета данных датчика
 * @param[in] obj Объект приемопередатчика
 * @param[out] statusReset Статус сброса
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getStatusResetFromResponse(const obj[HPC168_TRANSCEIVER_DATA], &statusReset)
{
    new command;
    if (!hpc168getCommandFromResponse(obj, command))
        return HPC168_ERROR;

    if (command != HPC168_RESPONSE_COMMAND_RESET)
        return HPC168_ERROR;

    return array2num8unSign(obj.data, HPC168_ADU_STATUS_RESET_POS, obj.dataSize, statusReset)
}

/**
 * @brief Получить значения вошедших/вышедших пассажиров из принятого пакета данных датчика
 * @param[in] obj Объект приемопередатчика
 * @param[out] passengersIn Вошедшие пассажиры
 * @param[out] passengersOut Вышедшие пассажиры
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
hpc168getPassengersFromResponse(const obj[HPC168_TRANSCEIVER_DATA], &passengersIn, &passengersOut)
{
    new command;
    if (!hpc168getCommandFromResponse(obj, command))
        return HPC168_ERROR;

    if (command != HPC168_RESPONSE_COMMAND_GET_PASSENGERS)
        return HPC168_ERROR;

    return (array2num32beSign(obj.data, HPC168_ADU_DATA_PASSENGERS_IN_POS, obj.dataSize, passengersIn)) &&
           (array2num32beSign(obj.data, HPC168_ADU_DATA_PASSENGERS_OUT_POS, obj.dataSize, passengersOut))
}

/**
 * @brief Отобразить принятый буфер в диагностику
 * @param[in] obj Объект приемопередатчика
 */
hpc168viewDiagRcvBuf(const obj[HPC168_TRANSCEIVER_DATA])
{
    diagAr(obj.buf, obj.bufSize, "hpc168: rxBuf", false);
}

/**
 * @brief Отобразить отправляемый буфер в диагностику
 * @param[in] obj Объект приемопередатчика
 */
hpc168viewDiagRqBuf(const obj[HPC168_TRANSCEIVER_DATA])
{
    diagAr(obj.buf, obj.bufSize, "hpc168: txBuf", false);
}

/**
 * @brief Отобразить принятые данные в диагностику
 * @param[in] obj Объект приемопередатчика
 */
hpc168viewDiagRcvData(const obj[HPC168_TRANSCEIVER_DATA])
{
    diagAr(obj.data, obj.dataSize, "hpc168: rxData", false);
}

/**
 * @brief Отобразить отправляемые данные в диагностику
 * @param[in] obj Объект приемопередатчика
 */
hpc168viewDiagRqData(const obj[HPC168_TRANSCEIVER_DATA])
{
    diagAr(obj.data, obj.dataSize, "hpc168_txData", false);
}

//!} Конец драйвера HPC168_LIB =================================================
//!} ===========================================================================
#endif // HPC168_LIB

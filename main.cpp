//! Включить режим отладки
//#define DEBUG

#ifdef DEBUG
#define HPC168_DEBUG
#endif

//! Версии алгоритма:
//! Если не определено - алгоритм подсчета количества пассажиров и запись данных нарастающим итогом
//! Если определено - алгоритм подсчета количества пассажиров и запись данных в виде разницы между двумя циклами опроса датчика
//#define ALGORITHM_DIFFERENCE

#include "gs_el_lib\numeric\numeric.h"
#include "gs_el_lib\numeric\numeric.cpp"
#include "gs_el_lib\array\array.h"
#include "gs_el_lib\array\array.cpp"
#include "gs_el_lib\string\string.h"
#include "gs_el_lib\string\string.cpp"
#include "gs_el_lib\devinfo\devinfo.h"
#include "gs_el_lib\devinfo\devinfo.cpp"

//! Настройки порта 
#define HPC168_BAUD_RATE                9600
#define HPC168_PORT_INDEX               2
#define HPC168_STOP_BITS                0
#define HPC168_PARITY                   0
#define HPC168_BUF_SIZE                 44  
#define HPC168_TIMEOUT                  500        

//! Флаг статуса функций HPC168 
#define HPC168_OK                       true
#define HPC168_ERR                      false

//! Структурные единицы команд протокола обмена с HPC168
#define HPC168_START_SYMBOL             0x02
#define HPC168_END_SYMBOL               0x03
#define HPC168_COMMAND_RESET            0x12
#define HPC168_COMMAND_REQUEST          0x13
#define HPC168_ASCII_ZERO               0x30
//! Датчик корректно отработал команду Очистка счетчика
#define HPC168_DATA_OK                  0x06     
//! Датчик в ответном пакете на команду Очистка счетчика отправил ошибку   
#define HPC168_DATA_ERR                 0x0F    

//! Структура пакета данных запроса/ответа от датчика HPC168
#define HPC168_RX_HEAD_POS                  1
#define HPC168_RX_HEAD_LEN                  8
#define HPC168_RX_PASSENGERS_IN_POS         9
#define HPC168_RX_PASSENGERS_OUT_POS        17
#define HPC168_RX_PASSENGERS_LEN            8
#define HPC168_RX_DATA_RESET_POS            9
#define HPC168_RX_DATA_RESET_LEN            2

#define HPC168_RX_CHK_POS                   41
#define HPC168_RX_CHK_RESET_POS             11
#define HPC168_RX_CHK_LEN                   2

//! Длина команды для датчика HPC168
#define HPC168_COMMAND_LEN                  12
//! Длина полезных данных в ответе по команде "Запрос данных" без префикса, суффикса, CRC
#define HPC168_RX_DATA_LEN                  40
//! Длина полезных данных в ответе по команде "Очистка счетчиков" без префикса, суффикса, CRC
#define HPC168_RX_RESET_LEN                 10

//! Адрес первого датчика 
#define HPC168_ADDRESS_1                21
// Смещение для вычисления максимального адреса
#define HPC168_ADDRESS_POINT     (HPC168_ADDRESS_1 - 1)
//! Максимальное возможное количество датчиков HPC168 для подключения
#define HPC168_MAX_NUMBER_SENSORS       8 
//! Максимальный размер данных от датчиков для отправки на сервер в байтах 
#define HPC168_SIZE_DATA_PACKAGE        65     
//! Размер в байтах данных в пакете от одного датчика
#define HPC168_SIZE_DATA                8      

#define SET_NUM_SENSORS_OK              true
#define SET_NUM_SENSORS_WAIT            false 

#define RESET_DONE                      2
#define RESET_IN_PROCESS                1
#define RESET_WAIT                      0

#define START_DEVICE_OK                 2
#define START_DEVICE_IN_PROCESS         1
#define START_DEVICE_NONE               0

#define ROM_KEY                         2
#define ROM_BUF_SIZE                    1
#define ROM_NUM_SENSORS_POSITION        0

//! Время между опросами группы датчиков HPC168 в миллисекундах
#define DURATION_CYCLE_TIME                60000
//! Время после запуска алгоритма и до первого опроса датчиков в миллисекундах
#define START_WAIT_TIME_PAUSE               5000
//! Таймаут между между опросами датчиков
#define TIMEOUT_SENS                        20

#define MAX_INT32                          2147483647

/*! \brief Функция чтения пакетов из порта
    \param[in]  portIndex Индекс порта: 2 - RS485
    \param[out] ioBuf Указатель на буфер под принимаемый пакет
    \param[in]  bufSize Размер буфера
    \param[in]  byteTimeout Время ожидания первого байта
    \return     Количество принятых байт   
*/
portReadDataPackage(portIndex, ioBuf{}, bufSize, byteTimeout) 
{
    new count = 0
    new byteBuf
    
    while (PortRead(portIndex, byteBuf, byteTimeout)) 
    {
        if (bufSize == count) 
            return count

        ioBuf{count++} = byteBuf
    }
    return count
}

/*!  \brief Функция отправки команды датчику HPC168
        \param[in] portIndex Индекс порта: 0 - RS232_0, 1 - RS232_1, 2 - RS485
        \param[in] bufTx Указатель на буфер отправляемых данных
        \param[in]  bufTxSize Размер буфера
        \param[in]  address Адрес датчика
        \param[in]  command Команда
        \return     true - успешно, false - ошибка (некорректные входные данные)
*/
sendCommand(portIndex, bufTx{}, bufTxSize, address, command)
{
    if (bufTxSize < HPC168_COMMAND_LEN)
        return HPC168_ERR

    //! Формируем команду на чтение данных
    bufTx{0} = HPC168_START_SYMBOL
    bufTx{1} = HPC168_ASCII_ZERO
    bufTx{2} = HPC168_ASCII_ZERO
    bufTx{3} = num2asciiHexHalfByte(address >> 4)
    bufTx{4} = num2asciiHexHalfByte(address) 

    bufTx{5} = num2asciiHexHalfByte(command >> 4)
    bufTx{6} = num2asciiHexHalfByte(command)
    bufTx{7} = HPC168_ASCII_ZERO
    bufTx{8} = HPC168_ASCII_ZERO

    new crcCalc = (address + command) & 0xFF

    bufTx{9} = num2asciiHexHalfByte(crcCalc >> 4)
    bufTx{10} = num2asciiHexHalfByte(crcCalc)

    bufTx{11} = HPC168_END_SYMBOL

    PortWrite(portIndex, bufTx, HPC168_COMMAND_LEN)

    return HPC168_OK
}

/*!  \brief Функция значение регистра данных с датчика HPC168
        \param[in] bufRx Указатель на строку
        \param[in]  bufSize Размер строки
        \param[in]  start Позиция начала в строке
        \return полученое значение   
*/
getRegisterValue(const bufRx{}, bufSize, start)
{
    new bufNum{4}
    new reg

    if (asciiHexStr2array(bufRx, bufSize, start, bufNum, 4) > 0)
    {
        if (array2num32beSign(bufNum, 0, 4, reg) > 0)
            return reg
    }

    return 0
}

/*! \brief Функция суммирует числовые значения ASCIIhex представления подстроки
        \param[in] bufRx Указатель на строку
        \param[in]  bufSize Размер строки
        \param[in]  start Позиция начала в строке
        \param[in]  len Длина подстроки 
        \return полученное crc   
*/
crcCalculate(const bufRx{}, bufSize, start, len) 
{
    if ((start + len > bufSize) || (start < 0))
        return false

    new crc
    for (new i; i < len - 1; i += 2)
        crc += (asciiHex2num(bufRx{start + i}) << 4) + asciiHex2num(bufRx{start + i + 1})

    crc &= 0xFF

    return crc
}

/*! \brief Функция получения результата корректности принятого ответа от датчика HPC168
        \param[in] bufRx Указатель на строку
        \param[in]  bufSize Размер строки
        \param[in]  start Позиция начала в строке
        \param[in]  len Длина подстроки
        \param[out] crcPos Позиция crc в пакете 
        \return     true - успешно, false - ошибка (некорректные входные данные)   
*/
isCrcEqual(const bufRx{}, bufSize, start, len, crcPos)
{
    new crcCalc = crcCalculate(bufRx, bufSize, start, len) 
    new crcRx = ((asciiHex2num(bufRx{crcPos}) << 4) + asciiHex2num(bufRx{crcPos + 1})) & 0xFF
    
    return crcCalc == crcRx ? true : false
}

/*! \bief Функция инициализации порта для работы с HPC168
    \param[out] rs485Buf  Указатель на буфер для работы с HPC168
    \param[in] bufSize      Размер буфера
    \param[in] portIndex    Индекс порта: 2 - RS485
    \param[in] speed        Скорость порта
    \param[in] stopBits     Количество стоп-бит: 0 - 1; 1 - 2
    \param[in] parity       Четность: 0 - нет (по умолчанию); 1 - ODD; 2 - EVEN
    \return true - успешно, false - ошибка
*/
hpc168Init(rs485Buf{}, bufSize, portIndex, speed, stopBits, parity) 
{
    clearArrayStr(rs485Buf, bufSize)

    return PortInit(portIndex, speed, bufSize, stopBits, parity)
}

/*! \brief Функция очистки данных в HPC168 о входящих/выходящих пассажирах
    \param[in] portIndex    Индекс порта
    \param[in] address      Адрес датчика
    \param[in] rs485Buf     Указатель на буфер для работы с HPC168
    \param[in] bufSize      Размер буфера  
    \return true - успешно, false - ошибка 
*/
hpc168Reset(portIndex, address, rs485Buf{}, bufSize) 
{
    if (sendCommand(portIndex, rs485Buf, HPC168_BUF_SIZE, address, HPC168_COMMAND_RESET) == HPC168_ERR)
        return HPC168_ERR

    if (!portReadDataPackage(portIndex, rs485Buf, HPC168_BUF_SIZE, HPC168_TIMEOUT))
        return HPC168_ERR

    #ifdef HPC168_DEBUG
    Diagnostics("bufRx Reset:")
    DiagnosticsHex(rs485Buf, HPC168_BUF_SIZE)
    #endif

    //! Расшифровываем данные из принятого пакета
    new dataRx = getRegisterValue(rs485Buf, HPC168_BUF_SIZE, HPC168_RX_DATA_RESET_POS)

    #ifdef HPC168_DEBUG
    Diagnostics("HPC168-%d reset. Data %d", address, dataRx)
    #endif

    // Если полученное CRC совпадает с вычисленным и, если датчик HPC168 корректно отработал команду "Очистка данных" - возвращаем HPC168_OK
    return (isCrcEqual(rs485Buf, HPC168_BUF_SIZE, HPC168_RX_HEAD_POS, HPC168_RX_RESET_LEN, HPC168_RX_CHK_RESET_POS) && (dataRx == HPC168_DATA_OK)) ? HPC168_OK : HPC168_ERR
}

/*! \brief Функция получения данных о входящих/выходящих пассажирах с датчика
    \param[in] portIndex    Индекс порта
    \param[in] address      Адрес датчика
    \param[in] rs485Buf     Указатель на буфер для работы с HPC168
    \param[in] bufSize      Размер буфера   
    \param[out] inPassengers Указатель на переменную, где хранится количество вошедших пассажиров
    \param[out] outPassengers  Указатель на переменную, где хранится количество вышедших пассажиров
    \return true - успешно, false - ошибка
*/
hpc168RequestDataPassengers(portIndex, address, rs485Buf{}, bufSize, &inPassengers, &outPassengers) 
{
    if (sendCommand(portIndex, rs485Buf, HPC168_BUF_SIZE, address, HPC168_COMMAND_REQUEST) == HPC168_ERR)
        return 0

    if (!portReadDataPackage(portIndex, rs485Buf, HPC168_BUF_SIZE, HPC168_TIMEOUT)) 
        return HPC168_ERR

    #ifdef HPC168_DEBUG
    Diagnostics("bufRx RequestDataPassengers:")
    DiagnosticsHex(rs485Buf, HPC168_BUF_SIZE)
    #endif

    inPassengers = getRegisterValue(rs485Buf, HPC168_BUF_SIZE, HPC168_RX_PASSENGERS_IN_POS)
    outPassengers = getRegisterValue(rs485Buf, HPC168_BUF_SIZE, HPC168_RX_PASSENGERS_OUT_POS)

    #ifdef HPC168_DEBUG
    Diagnostics("HPC168-%d get passengers", address)
    Diagnostics("inPassengersRx %d, outPassengersRx %d", inPassengers, outPassengers) 
    #endif

    //! Проверяем crc пакета
    if (!isCrcEqual(rs485Buf, HPC168_BUF_SIZE, HPC168_RX_HEAD_POS, HPC168_RX_DATA_LEN, HPC168_RX_CHK_POS)) 
    {
        #ifdef HPC168_DEBUG
        Diagnostics("crc err")
        #endif

        return HPC168_ERR
    }

    return HPC168_OK
}

/*! \brief Функция проверяет поддерживает ли терминал функции для работы с ROM 
    \return true - поддерживает, false - поддержка отсутствует 
*/
romAvailable() 
{
    new softMaj, softMin

    getSoftVersion(softMaj, softMin)
    
    #ifdef HPC168_DEBUG
    Diagnostics("maj = %d, min = %d", softMaj, softMin)
    #endif

    return isRomAvailable(getModel(), softMaj, softMin)
}

/*! \brief Функция возвращает максимальный адрес датчика, в соответствии с принятой командой "Установить количество датчиков"
    \return максимальный адрес датчика 
*/
getMaxAddressSensors()
{
    return GetVar(glNUMBER_SENSORS) + HPC168_ADDRESS_POINT    
}

/*! \brief Функция очистки данных группы датчиков HPC168 и отправки данных на сервер
    \param[in] rs485Buf    Буфер датчика 
    \param[in] bufRomSize  Размер буфера
    \param[in] bufSendServer Буфер данных для отправки на сервер
    \param[in] bufSendServerSize Размер буфера для отправки на сервер
    \return true - успешно, false - ошибка записи в ROM
*/
groupResetSensors(rs485Buf{}, bufSensSize, bufSendServer{}, bufSendServerSize) 
{
    #ifdef HPC168_DEBUG
    Delay(3000)
    #endif

    if (bufSendServerSize < HPC168_SIZE_DATA_PACKAGE)
        return HPC168_ERR

    if (hpc168Init(rs485Buf, HPC168_BUF_SIZE, HPC168_PORT_INDEX, HPC168_BAUD_RATE, HPC168_STOP_BITS, HPC168_PARITY))
            Diagnostics("p%d Init!", HPC168_PORT_INDEX)
    else
    {
        Diagnostics("p%d Init?", HPC168_PORT_INDEX)
        return HPC168_ERR
    }  

    clearArrayStr(bufSendServer, bufSendServerSize)
    TagWriteArray(0x6A, HPC168_SIZE_DATA_PACKAGE, bufSendServer)
    bufSendServer{0} = 0x0A

    //! Цикл очистки датчиков
    new statusGroupReset{HPC168_MAX_NUMBER_SENSORS}
    new hpc168Address
    new pointer = 0
    for (hpc168Address = HPC168_ADDRESS_1; hpc168Address <= getMaxAddressSensors(); hpc168Address++)
    {
        Delay(TIMEOUT_SENS)

        new hpc168Status = hpc168Reset(HPC168_PORT_INDEX, hpc168Address, rs485Buf, bufSensSize)

        Diagnostics("HPC168 %d Reset %s", hpc168Address, (hpc168Status) ? "ok" : "err")

        statusGroupReset{hpc168Address - HPC168_ADDRESS_1} = hpc168Status

        //! Формируем данные опрошенного датчика в массив отправки на сервер  
        if (pointer <= HPC168_SIZE_DATA_PACKAGE - HPC168_SIZE_DATA - 1)
        {
            bufSendServer{pointer + 1} = hpc168Address                                                              
            bufSendServer{pointer + 4} = hpc168Status      
        }                       
    
        //! Смещение на начало данных следующего датчика в массиве
        pointer += HPC168_SIZE_DATA
    }

    SetVar(glSTATUS_RESET_SENS1, statusGroupReset{0})
    SetVar(glSTATUS_RESET_SENS2, statusGroupReset{1})
    SetVar(glSTATUS_RESET_SENS3, statusGroupReset{2})
    SetVar(glSTATUS_RESET_SENS4, statusGroupReset{3})
    SetVar(glSTATUS_RESET_SENS5, statusGroupReset{4})
    SetVar(glSTATUS_RESET_SENS6, statusGroupReset{5})
    SetVar(glSTATUS_RESET_SENS7, statusGroupReset{6})
    SetVar(glSTATUS_RESET_SENS8, statusGroupReset{7})

    TagWriteArray(0x6A, HPC168_SIZE_DATA_PACKAGE, bufSendServer)

    return HPC168_OK
}

/*! \brief Функция запроса данных о пассажирах с датчиков HPC168 и отправки на сервер
    \param[in] rs485Buf    Буфер датчика 
    \param[in] bufRomSize  Размер буфера
    \param[in] bufSendServer Буфер данных для отправки на сервер
    \param[in] bufSendServerSize Размер буфера для отправки на сервер
    \return true - успешно, false - ошибка записи в ROM
*/
getDataGroupSensors(rs485Buf{}, bufSensSize, bufSendServer{}, bufSendServerSize)
{
    if (bufSendServerSize < HPC168_SIZE_DATA_PACKAGE)
        return HPC168_ERR

    if (hpc168Init(rs485Buf, HPC168_BUF_SIZE, HPC168_PORT_INDEX, HPC168_BAUD_RATE, HPC168_STOP_BITS, HPC168_PARITY))
        Diagnostics("p%d Init!", HPC168_PORT_INDEX)
    else
    {
        Diagnostics("p%d Init?", HPC168_PORT_INDEX)
        return HPC168_ERR
    }    

    //! Очитска тега-массива перед записью в него новых значений
    clearArrayStr(bufSendServer, bufSendServerSize)
    TagWriteArray(0x6A, HPC168_SIZE_DATA_PACKAGE, bufSendServer)
    bufSendServer{0} = 0x0A 

#ifdef ALGORITHM_DIFFERENCE
    new count 
    new passengersInOld[HPC168_MAX_NUMBER_SENSORS]
    new passengersOutOld[HPC168_MAX_NUMBER_SENSORS]
    new flagSavePoint
    new deltaPassengersIn
    new deltaPassengersOut

    passengersInOld[0] = GetVar(glPASSENGERS_IN1)
    passengersInOld[1] = GetVar(glPASSENGERS_IN2)
    passengersInOld[2] = GetVar(glPASSENGERS_IN3)
    passengersInOld[3] = GetVar(glPASSENGERS_IN4)
    passengersInOld[4] = GetVar(glPASSENGERS_IN5)
    passengersInOld[5] = GetVar(glPASSENGERS_IN6)
    passengersInOld[6] = GetVar(glPASSENGERS_IN7)
    passengersInOld[7] = GetVar(glPASSENGERS_IN8)

    passengersOutOld[0] = GetVar(glPASSENGERS_OUT1)
    passengersOutOld[1] = GetVar(glPASSENGERS_OUT2)
    passengersOutOld[2] = GetVar(glPASSENGERS_OUT3)
    passengersOutOld[3] = GetVar(glPASSENGERS_OUT4)
    passengersOutOld{4} = GetVar(glPASSENGERS_OUT5)
    passengersOutOld[5] = GetVar(glPASSENGERS_OUT6)
    passengersOutOld[6] = GetVar(glPASSENGERS_OUT7)
    passengersOutOld[7] = GetVar(glPASSENGERS_OUT8)
#endif

    //! Текущие данные о пассажирах с датчика
    new hpc168InPassengers                                     
    new hpc168OutPassengers
    new hpc168Address
    new statusGroupReset{HPC168_MAX_NUMBER_SENSORS}
 
    new pointer = 0    
    //! Получаем данные с датчиков и записываем в массив для отправки на сервер
    for (hpc168Address = HPC168_ADDRESS_1; hpc168Address <= getMaxAddressSensors(); hpc168Address++) 
    { 
        Delay(TIMEOUT_SENS)

        new hpc168Status = hpc168RequestDataPassengers(HPC168_PORT_INDEX, hpc168Address, rs485Buf, HPC168_BUF_SIZE, hpc168InPassengers, hpc168OutPassengers)

        Diagnostics("HPC168-%d get passengers %s", hpc168Address, (hpc168Status) ? "ok" : "err")

        if (!hpc168Status)
        {
            hpc168InPassengers = 0
            hpc168OutPassengers = 0
        }

        statusGroupReset{hpc168Address - HPC168_ADDRESS_1} = hpc168Status
        
#ifndef ALGORITHM_DIFFERENCE
        //! Если датчик корректно отработал убираем лишние разряды (в массиве отправки на сервер для данных о вх/вых пассажирах 
        //! выделенно по два байта)
        hpc168InPassengers = hpc168InPassengers & 0xFFFF
        hpc168OutPassengers = hpc168OutPassengers & 0xFFFF

        Diagnostics("passengersIn %d passengersOut %d", hpc168InPassengers, hpc168OutPassengers)
#endif

#ifdef ALGORITHM_DIFFERENCE
        #ifdef HPC168_DEBUG
        Diagnostics("Internal count In %d Out %d", hpc168InPassengers, hpc168OutPassengers)
        #endif

        if (hpc168InPassengers != 0x00 || hpc168OutPassengers != 0x00)
        {
            flagSavePoint = true

            if (hpc168InPassengers > passengersInOld[count])
                deltaPassengersIn = hpc168InPassengers - passengersInOld[count]
            else if (hpc168InPassengers < passengersInOld[count])
            {
                deltaPassengersIn = hpc168InPassengers + (0xFFFFFFFF - passengersInOld[count])
                passengersInOld[count] = 0x00
            }

            if (hpc168OutPassengers > passengersOutOld[count])
                deltaPassengersOut = hpc168OutPassengers - passengersOutOld[count]
            else if (hpc168OutPassengers < passengersOutOld[count])
            {
                deltaPassengersOut = hpc168OutPassengers + (0xFFFFFFFF - passengersOutOld[count])
                passengersOutOld[count] = 0x00
            }
        }
        passengersInOld[count] = hpc168InPassengers
        passengersOutOld[count] = hpc168OutPassengers

        count++

        Diagnostics("deltaPassengersIn %d deltaPassengersOut %d", deltaPassengersIn, deltaPassengersOut)
#endif

        if (pointer <= HPC168_SIZE_DATA_PACKAGE - HPC168_SIZE_DATA - 1)
        {
            //! Формируем данные опрошенного датчика в массив отправки на сервер                  
            bufSendServer{pointer + 1} = hpc168Address
            bufSendServer{pointer + 2} = 0x00
            bufSendServer{pointer + 3} = 0x00                                                               
            bufSendServer{pointer + 4} = hpc168Status
#ifndef ALGORITHM_DIFFERENCE
            bufSendServer{pointer + 5} = hpc168InPassengers                       
            bufSendServer{pointer + 6} = hpc168InPassengers >> 8                  
            bufSendServer{pointer + 7} = hpc168OutPassengers                      
            bufSendServer{pointer + 8} = hpc168OutPassengers >> 8  
#endif
#ifdef ALGORITHM_DIFFERENCE
            bufSendServer{pointer + 5} = deltaPassengersIn                       
            bufSendServer{pointer + 6} = deltaPassengersIn >> 8                  
            bufSendServer{pointer + 7} = deltaPassengersOut                      
            bufSendServer{pointer + 8} = deltaPassengersOut >> 8 
#endif                 
        }

        //! Смещение на начало данных следующего датчика в массиве
        pointer += HPC168_SIZE_DATA
    }

#ifdef ALGORITHM_DIFFERENCE
    SetVar(glPASSENGERS_IN1, passengersInOld[0])
    SetVar(glPASSENGERS_IN2, passengersInOld[1])
    SetVar(glPASSENGERS_IN3, passengersInOld[2])
    SetVar(glPASSENGERS_IN4, passengersInOld[3])
    SetVar(glPASSENGERS_IN5, passengersInOld[4])
    SetVar(glPASSENGERS_IN6, passengersInOld[5])
    SetVar(glPASSENGERS_IN7, passengersInOld[6])
    SetVar(glPASSENGERS_IN8, passengersInOld[7])

    SetVar(glPASSENGERS_OUT1, passengersOutOld[0])
    SetVar(glPASSENGERS_OUT2, passengersOutOld[1])
    SetVar(glPASSENGERS_OUT3, passengersOutOld[2])
    SetVar(glPASSENGERS_OUT4, passengersOutOld[3])
    SetVar(glPASSENGERS_OUT5, passengersOutOld[4])
    SetVar(glPASSENGERS_OUT6, passengersOutOld[5])
    SetVar(glPASSENGERS_OUT7, passengersOutOld[6])
    SetVar(glPASSENGERS_OUT8, passengersOutOld[7])
#endif

    TagWriteArray(0x6A, HPC168_SIZE_DATA_PACKAGE, bufSendServer)
    
    #ifdef HPC168_DEBUG
    Diagnostics("Array to send server:")
    DiagnosticsHex(bufSendServer, HPC168_SIZE_DATA_PACKAGE)
    #endif

#ifdef ALGORITHM_DIFFERENCE
    if (flagSavePoint) 
    {
        SavePoint()
        clearArrayStr(bufSendServer, bufSendServerSize)
        TagWriteArray(0x6A, HPC168_SIZE_DATA_PACKAGE, bufSendServer)
    }
#endif

    return HPC168_OK
}

main() 
{                                                 
    //! Массив  данных на сервер с датчиков HPC168:   
    new arrSendServer{HPC168_SIZE_DATA_PACKAGE} 
    //! Массив для взаимодействия с датчиком
    new hpc168Buf{HPC168_BUF_SIZE}          
    //! Массив для взаимодействия с ROM                                    
    new bufROM[ROM_BUF_SIZE]

    // Начальная инициализация при запуске алгоритма
    if (GetVar(glSTATUS_START_INIT) == START_DEVICE_NONE) 
    {
        // Статус: стартовая инициализация выполняется
        SetVar(glSTATUS_START_INIT, START_DEVICE_IN_PROCESS)

        // Запоминаем время запуска алгоритма
        SetVar(glOLD_TIME, GetVar(UPTIME))

        SetVar(glSTATUS_ROM, romAvailable())
        //! Если функции ROM доступны
        if (GetVar(glSTATUS_ROM) == true)
        {
            //! Считываем данные о количестве датчиков из ROM. Если ошибка чтения, работаем с глобальной переменной
            if (ROMRead(ROM_KEY, bufROM, ROM_BUF_SIZE)) 
            {
                SetVar(glNUMBER_SENSORS, bufROM[ROM_NUM_SENSORS_POSITION])
                Diagnostics("ROM read ok. ROM num sensors %d", bufROM[ROM_NUM_SENSORS_POSITION])
            }
            else    
                Diagnostics("ROM read err. Num sensors 1")
        }
    }

    //! Если поступила команда установить количество датчиков, присваиваем глобальной переменной количество
    //! датчиков из аргумента команды. Если функции ROM доступны, то записываем в ROM значение количества датчиков.
    //! Сбрасываем флаг регистрации команды
    if (GetVar(glSTATUS_EVENT_SET_NUM_SENSORS) == SET_NUM_SENSORS_OK) 
    {   
        #ifdef HPC168_DEBUG
            Diagnostics("Set num sensors %d", GetVar(glNUMBER_SENSORS))
        #endif

        //! Если терминал поддерживает функции ROM
        if (GetVar(glSTATUS_ROM))
        {
            // Записываем в ROM количество датчиков из принятой команды
            bufROM[ROM_NUM_SENSORS_POSITION] = GetVar(glNUMBER_SENSORS)

            if (ROMWrite(ROM_KEY, bufROM, ROM_BUF_SIZE)) 
                Diagnostics("ROM write %d sensors", bufROM[ROM_NUM_SENSORS_POSITION])
            else
                Diagnostics("ROM write sensors err")
        }
        // Сбрасываем флаг команды
        SetVar(glSTATUS_EVENT_SET_NUM_SENSORS, SET_NUM_SENSORS_WAIT)
    }

    //! Если поступила команда очистки датчика, выполняем очистку, статус сброса - сброс завершен
    if (GetVar(glSTATUS_EVENT_RESET) == RESET_IN_PROCESS) 
    {
        groupResetSensors(hpc168Buf, HPC168_BUF_SIZE, arrSendServer, HPC168_SIZE_DATA_PACKAGE) 

        SetVar(glSTATUS_EVENT_RESET, RESET_DONE) 
    }    

    new nowTime = GetVar(UPTIME)
    new oldTime = GetVar(glOLD_TIME)
    //! Если значение текущей временной точки меньше значения предыдущей, то возникло переполнение UPTIME.
    //! Обрабатываем переполнение
    if (nowTime < oldTime) 
    {
        SetVar(glNOW_TIME, MAX_INT32 - oldTime + nowTime)
        SetVar(glOLD_TIME, 0x00)
    }

    //! Если после начала работы алгоритма прошло времени меньше, чем задано в START_WAIT_TIME_PAUSE, выходим из обработчика RS485 
    if (nowTime - oldTime < START_WAIT_TIME_PAUSE)
        return 0

    //! Если мы в режиме стартовой иницализации, запускаем опрос датчиков и заканчиваем ее
    if (GetVar(glSTATUS_START_INIT) == START_DEVICE_IN_PROCESS)
    {
        #ifdef ALGORITHM_DIFFERENCE
        if (!groupResetSensors(hpc168Buf, HPC168_BUF_SIZE, arrSendServer, HPC168_SIZE_DATA_PACKAGE))
            return 0
        #endif
        getDataGroupSensors(hpc168Buf, HPC168_BUF_SIZE, arrSendServer, HPC168_SIZE_DATA_PACKAGE)

        SetVar(glSTATUS_START_INIT, START_DEVICE_OK)
    }

    //! Основной режим работы - опрос датчиков с интервалом времени, определенном в DURATION_CYCLE_TIME 
    if ((nowTime - oldTime <= DURATION_CYCLE_TIME) && (GetVar(glSTATUS_START_INIT) == START_DEVICE_OK))
        return 0
        
    SetVar(glOLD_TIME, nowTime)

    getDataGroupSensors(hpc168Buf, HPC168_BUF_SIZE, arrSendServer, HPC168_SIZE_DATA_PACKAGE)
}




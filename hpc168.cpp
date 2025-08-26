#ifndef HPC168_LIB
#define HPC168_LIB

#include "hpc168.h"
#include "_libs\array\array.h"
#include "_libs\array\array.cpp"
#include "_libs\string\string.h"
#include "_libs\string\string.cpp"

#ifdef HPC168_DEBUG
#include "_libs\diag\diag.h"
#include "_libs\diag\diag.cpp"
#endif

new g_hpc168client[HPC168_TRANSCEIVER_DATA];

stock hpc168init(baudrate)
{
    return PortInit(HPC168_PORT_NUMBER, baudrate, HPC168_PORT_BUFFER_SIZE, HPC168_PORT_STOPBITS, HPC168_PORT_PARITY) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168reset(address,  quantityAttempts = HPC168_QUANTITY_ATTEMPTS_REQ_DEF)
{
    for (new i = 0; i < quantityAttempts; i++)
    {
        if (hpc168_reset(address))
            return HPC168_OK;

        Delay(HPC168_WAIT_TIME_MS);
    }

    return HPC168_ERROR;
}

stock hpc168requestPassAmount(address, &passengersIn, &passengersOut, quantityAttempts = HPC168_QUANTITY_ATTEMPTS_REQ_DEF)
{
    for (new i = 0; i < quantityAttempts; i++)
    {
        if (hpc168_requestPasAmount(address, passengersIn, passengersOut))
            return HPC168_OK;
 
        Delay(HPC168_WAIT_TIME_MS);
    }

    return HPC168_ERROR;
}

stock hpc168isBaudRateValid(baudrate)
{
    return (searchLinear(g_hpc168portSpeed, sizeof(g_hpc168portSpeed), baudrate) >= 0) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168isAddrValid(addr)
{
    return (addr >= HPC168_ADDRESS_MIN) && (addr <= HPC168_ADDRESS_MAX);
}

//! @privatesection

stock hpc168_reset(address)
{
    if (!hpc168isAddrValid(address))
    {
        #ifdef HPC168_DEBUG
        Diagnostics("hpc168: invalid address %d", address);
        #endif

        return HPC168_ERROR;
    }

    if (!hpc168_sendRequestGetResponse(g_hpc168client, address, HPC168_REQUEST_COMMAND_RESET))
        return HPC168_ERROR;

    new valueReset;
    if (!hpc168_getStatResetFromResp(g_hpc168client, valueReset))
        return HPC168_ERROR;

    return (valueReset == HPC168_RESPONSE_RESET_OK) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168_requestPasAmount(address, &passengersIn, &passengersOut)
{
    if (!hpc168isAddrValid(address))
    {
        #ifdef HPC168_DEBUG
        Diagnostics("hpc168: invalid address %d", address);
        #endif

        return HPC168_ERROR;
    }

    if (!hpc168_sendRequestGetResponse(g_hpc168client, address, HPC168_REQUEST_COMMAND_GET_PASSENGERS) ||
        !hpc168_getPasAmountFromResp(g_hpc168client, passengersIn, passengersOut))
        return HPC168_ERROR;

    return HPC168_OK;
}

stock hpc168_sendRequestGetResponse(obj[HPC168_TRANSCEIVER_DATA], address, command)
{
    hpc168_sendCommand(obj, address, command);

    if (!hpc168_readBuf(obj))
        return HPC168_ERROR;

    obj.dataSize = asciiHexStr2array(obj.data, obj.dataSize, HPC168_ASCII_DATA_POS, obj.data, HPC168_FRAME_DATA_SIZE);

    if (!hpc168_isDataValid(obj))
    {
        #ifdef HPC168_DEBUG
        Diagnostics("hpc168: %d incorrect checksum", address);
        #endif
        return HPC168_ERROR;
    }

    #ifdef HPC168_DEBUG
    Diagnostics("hpc168: rxData");
    DiagnosticsHex(obj.data, obj.dataSize);
    #endif
    return HPC168_OK;
}

stock hpc168_sendCommand(obj[HPC168_TRANSCEIVER_DATA], address, command)
{
    new len = 0;
    obj.dataSize = 0;
    if((obj.dataSize + HPC168_ASCII_FRAME_REQUEST_SIZE) > HPC168_ASCII_FRAME_DATA_SIZE)
        return HPC168_ERROR;

    
    obj.data{obj.dataSize++} = HPC168_ASCII_START_SYMBOL;

    num16bit2arrayBe(address, obj.data, obj.dataSize, HPC168_ASCII_FRAME_DATA_SIZE);
    obj.dataSize += HPC168_FRAME_ADDRESS_LEN;
    obj.data{obj.dataSize++} = command & 0xFF;
    obj.data{obj.dataSize++} = len & 0xFF;

    new checksum;
    if (!hpc168_checksumCalc(obj.data, obj.dataSize, checksum, HPC168_ASCII_FRAME_START_POS))
        return HPC168_ERROR;

    if(obj.dataSize >= HPC168_ASCII_FRAME_DATA_SIZE)
        return HPC168_ERROR;

    obj.data{obj.dataSize++} = checksum;

    if (!toAsciiHex(obj.data, HPC168_ASCII_FRAME_DATA_SIZE, HPC168_FRAME_REQUEST_SIZE, HPC168_ASCII_FRAME_START_POS))
        return HPC168_ERROR;

    obj.dataSize = (obj.dataSize - HPC168_ASCII_START_SYMBOL_LEN) * HPC168_1BYTE_IN_ASCII_SIZE + HPC168_ASCII_START_SYMBOL_LEN;
    
    if(obj.dataSize >= HPC168_ASCII_FRAME_DATA_SIZE)
        return HPC168_ERROR;

    obj.data{obj.dataSize++} = HPC168_ASCII_END_SYMBOL;

    #ifdef HPC168_DEBUG
    Diagnostics("hpc168: txBuf");
    DiagnosticsHex(obj.data, obj.dataSize);
    #endif

    if(obj.dataSize != HPC168_ASCII_FRAME_REQUEST_SIZE)
        return HPC168_ERROR;

    return (PortWrite(HPC168_PORT_NUMBER, obj.data, obj.dataSize) == obj.dataSize) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168_readBuf(obj[HPC168_TRANSCEIVER_DATA])
{
    new byte;
    do
    {
        if (!PortRead(HPC168_PORT_NUMBER, byte, HPC168_PORT_TIMEOUT))
            return HPC168_ERROR;

    } while((byte & 0xFF) != HPC168_ASCII_START_SYMBOL);

    obj.dataSize = 0;

    obj.data{obj.dataSize++} = byte & 0xFF;

    for (; (obj.dataSize < HPC168_ASCII_FRAME_DATA_SIZE) && (obj.data{obj.dataSize} != HPC168_ASCII_END_SYMBOL); obj.dataSize++)
    {
        if (!PortRead(HPC168_PORT_NUMBER, byte, HPC168_PORT_TIMEOUT))
            break;

        obj.data{obj.dataSize} = byte & 0xFF;
    }

    #ifdef HPC168_DEBUG
    Diagnostics("hpc168: rxBuf");
    DiagnosticsHex(obj.data, obj.dataSize);
    #endif

    return HPC168_OK;
}

stock hpc168_checksumCalc(const data{}, dataSize, &checksum, start = 0)
{
    if ((dataSize <= 0) || (dataSize > HPC168_ASCII_FRAME_DATA_SIZE))
        return HPC168_ERROR;

    checksum = arrayPlusStr(data, dataSize, start) & 0xFF;

    return HPC168_OK;
}

stock hpc168_isDataValid(const obj[HPC168_TRANSCEIVER_DATA])
{
    if ((obj.dataSize != HPC168_RESPONSE_RESET_DATA_SIZE) && (obj.dataSize != HPC168_RESPONSE_GET_PAS_DATA_SIZE))
        return HPC168_ERROR;

    new checksum;
    if (!hpc168_checksumCalc(obj.data, (obj.dataSize - HPC168_FRAME_DATA_CHECKSUM_LEN), checksum))
        return HPC168_ERROR;

    return (checksum == obj.data{obj.dataSize - HPC168_FRAME_DATA_CHECKSUM_LEN}) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168_getCmdFromResp(const obj[HPC168_TRANSCEIVER_DATA], &command)
{
    return array2num8unSign(obj.data, HPC168_FRAME_COMMAND_POS, obj.dataSize, command) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168_getStatResetFromResp(const obj[HPC168_TRANSCEIVER_DATA], &statusReset)
{
    new command;
    if (!hpc168_getCmdFromResp(obj, command) || (command != HPC168_RESPONSE_COMMAND_RESET))
        return HPC168_ERROR;

    return array2num8unSign(obj.data, HPC168_FRAME_STATUS_RESET_POS, obj.dataSize, statusReset) ? HPC168_OK : HPC168_ERROR;
}

stock hpc168_getPasAmountFromResp(const obj[HPC168_TRANSCEIVER_DATA], &passengersIn, &passengersOut)
{
    new command;
    if (!hpc168_getCmdFromResp(obj, command) || (command != HPC168_RESPONSE_COMMAND_GET_PASSENGERS))
        return HPC168_ERROR;

    return (array2num32beSign(obj.data, HPC168_FRAME_DATA_PASSENGERS_IN_POS, obj.dataSize, passengersIn) &&
           array2num32beSign(obj.data, HPC168_FRAME_DATA_PASSENGERS_OUT_POS, obj.dataSize, passengersOut)) ? HPC168_OK : HPC168_ERROR;
}

#endif // HPC168_LIB

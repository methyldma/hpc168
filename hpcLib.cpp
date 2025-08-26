#ifndef HPC_LIB_LIB
#define HPC_LIB_LIB

#include "_libs\array\array.h"
#include "_libs\array\array.cpp"
#include "_libs\string\string.h"
#include "_libs\string\string.cpp"
#include "_libs\devinfo\devinfo.h"
#include "_libs\devinfo\devinfo.cpp"
#include "hpcLib.h"
#include "hpc168.h"
#include "hpc168.cpp" 

stock hpcLibHasIgnition()
{
    new tagId = GetVar(gIgnitionTagId);
    if (tagId >= 0)
    {
        new value;
        getTagValue(tagId, value);
        return (value & 1) != 0;
    }

    return (isEngineOn(GetVar(STATUS)) != 0);
}

stock hpcLibLoadSensorSettings(sensorsSettings[SENSORS_SETTINGS])
{
    sensorsSettings.baudrate = GetVar(gPortBaudRate);
    if (!hpc168isBaudRateValid(sensorsSettings.baudrate))
        return HPC168_ERROR;

    hpcLib_takeSemaphore();
    num32bit2arrayLe(GetVar(gSensAddrs0), sensorsSettings.addresses, HPC_LIB_SENSOR_ADDRS_FIRST_POS, HPC_LIB_QUANTITY_SENSORS_MAX);
    num32bit2arrayLe(GetVar(gSensAddrs1), sensorsSettings.addresses, HPC_LIB_SENSOR_ADDRS_IN_ONE_VAR, HPC_LIB_QUANTITY_SENSORS_MAX);
    sensorsSettings.inputs = GetVar(gSensorInputs);
    hpcLib_giveSemaphore();
    sensorsSettings.quantitySensors = strLen(sensorsSettings.addresses, HPC_LIB_QUANTITY_SENSORS_MAX);
    return HPC168_OK;
}

stock hpcLibGetAddress(sensorIndex)
{
    coerce(sensorIndex, HPC_LIB_SENSOR_IDX_MIN, HPC_LIB_SENSOR_IDX_MAX);
    hpcLib_takeSemaphore();
    new par = GetVar(hpcLib_getAddressVarAddr(sensorIndex));
    hpcLib_giveSemaphore();
    return getByte(par, (sensorIndex % HPC_LIB_SENSOR_ADDRS_IN_ONE_VAR));
}

stock hpcLibGetGlobalPass(sensorIndex, &sensorPasIn, &sensorPasOut)
{
    coerce(sensorIndex, HPC_LIB_SENSOR_IDX_MIN, HPC_LIB_SENSOR_IDX_MAX);
    new allDataPassIn = GetVar(hpcLib_getGlobalPassInAddr(sensorIndex));
    new allDataPassOut = GetVar(hpcLib_getGlobalPassOutAddr(sensorIndex));
    new byte = sensorIndex % HPC_LIB_SENSOR_PASS_DATA_IN_VAR;
    sensorPasIn = getByte(allDataPassIn, byte);
    sensorPasOut = getByte(allDataPassOut, byte);
}

stock hpcLibSetGlobalPass(sensorIndex, sensorPasIn, sensorPasOut)
{
    coerce(sensorIndex, HPC_LIB_SENSOR_IDX_MIN, HPC_LIB_SENSOR_IDX_MAX);
    new varAddrPassIn = hpcLib_getGlobalPassInAddr(sensorIndex);
    new varAddrPassOut = hpcLib_getGlobalPassOutAddr(sensorIndex);
    new byte = sensorIndex % HPC_LIB_SENSOR_PASS_DATA_IN_VAR;
    SetVar(varAddrPassIn, setByte(GetVar(varAddrPassIn), byte, sensorPasIn));
    SetVar(varAddrPassOut, setByte(GetVar(varAddrPassOut), byte, sensorPasOut));
}

stock hpcLibCheckChangesNoInput(sensorIndex, receivedIncoming, receivedOutgoing)
{
    new sensorPasIn;
    new sensorPasOut;
    hpcLibGetGlobalPass(sensorIndex, sensorPasIn, sensorPasOut);
    if((receivedIncoming != sensorPasIn) || (receivedOutgoing != sensorPasOut))
    {
        sensorPasIn = receivedIncoming;
        sensorPasOut = receivedOutgoing;
        hpcLibSetGlobalPass(sensorIndex, sensorPasIn, sensorPasOut);
        return false;
    }

    if(!sensorPasIn && !sensorPasOut)
        return false;

    sensorPasIn = 0;
    sensorPasOut = 0;
    hpcLibSetGlobalPass(sensorIndex, sensorPasIn, sensorPasOut);

    return true;
} 

stock hpcLibGetDoorIn(sensorInputs, sensorIndex)
{
    return ((sensorInputs >>> (sensorIndex * HPC_LIB_BITS_FOR_ONE_IN)) & 0xF);
}

stock hpcLibGetDoorState(sensorInputs, sensorIndex, &isOpened)
{
    new tagId = GetVar(gDoorsTagId);
    coerce(sensorIndex, HPC_LIB_SENSOR_IDX_MIN, HPC_LIB_SENSOR_IDX_MAX);
    if (tagId >= 0)
    {
        new value;
        getTagValue(tagId, value);
        isOpened = (value >>> (sensorIndex + 1)) & 1;
        return HPC168_OK;
    }
    
    new doorIn = hpcLibGetDoorIn(sensorInputs, sensorIndex);
    if(doorIn == HPC_LIB_DOOR_IN_UNUSED)
    {
        isOpened = HPC_LIB_GS_WITHOUT_INPUTS;
        return HPC168_OK;
    }

    isOpened = getInStatus(doorIn);

    return HPC168_OK
}

stock hpcLibSetDoorIn(sensorIndex, inIndex)
{
    if (inIndex < 0)
        inIndex = HPC_LIB_DOOR_IN_UNUSED;
    else
        coerce(inIndex, ADC_INPUT_IDX_MIN, ADC_INPUT_IDX_MAX);

    coerce(sensorIndex, 0, HPC_LIB_SENSOR_IDX_MAX);
    SetVar(gSensorInputs, GetVar(gSensorInputs) & (~(0xF << (sensorIndex * 4))) | (inIndex << (sensorIndex * 4)));
}

stock hpcLibSetAddress(sensorIndex, addr)
{
    coerce(sensorIndex, HPC_LIB_SENSOR_IDX_MIN, HPC_LIB_SENSOR_IDX_MAX);
    hpcLib_takeSemaphore();
    new varAddr = hpcLib_getAddressVarAddr(sensorIndex);
    new byte = sensorIndex % HPC_LIB_SENSOR_ADDRS_IN_ONE_VAR;
    addr = (addr == HPC_LIB_SENSOR_ADDR_UNUSED) ? 0 : (addr & 0xFF);
    SetVar(varAddr, setByte(GetVar(varAddr), byte, addr));
    hpcLib_giveSemaphore();
}

//! @privatesection

stock hpcLib_takeSemaphore()
{
    while (!SemaphoreTake(HPC_LIB_SEMAPHORE_IDX, HPC_LIB_SEMAPHORE_TIMEOUT_MS))
        Diagnostics("resource locked. try again");
}

stock hpcLib_giveSemaphore()
{
    SemaphoreGive(HPC_LIB_SEMAPHORE_IDX);
}

stock hpcLib_getAddressVarAddr(sensorIndex)
{
    return sensorIndex < HPC_LIB_SENSOR_ADDRS_IN_ONE_VAR ? GetVarAddr(gSensAddrs0) : GetVarAddr(gSensAddrs1);
}

stock hpcLib_getGlobalPassInAddr(sensorIndex)
{
    return sensorIndex < HPC_LIB_SENSOR_PASS_DATA_IN_VAR ? GetVarAddr(gSensPasIn0) : GetVarAddr(gSensPasIn1);
}

stock hpcLib_getGlobalPassOutAddr(sensorIndex)
{
    return sensorIndex < HPC_LIB_SENSOR_PASS_DATA_IN_VAR ? GetVarAddr(gSensPasOut0) : GetVarAddr(gSensPasOut1);
}
#endif //!< HPC_LIB_LIB
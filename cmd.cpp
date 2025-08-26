
#ifdef DEBUG
#define HPC168_DEBUG
#endif

#define CMD_GET_ALL_SETTINGS 1
#define CMD_ADD_SENSOR_HANDLER 2
#define CMD_ENABLE 3
#define CMD_SET_BAUD_RATE 4
#define CMD_SET_TAG_IDS 5
#define CMD_CHANGE_NO_IGNITION_TIMER 6

#define CMD_MIN CMD_GET_ALL_SETTINGS
#define CMD_MAX CMD_CHANGE_NO_IGNITION_TIMER

#include "_libs\cmdhandle\cmdhandle.h"
#include "_libs\cmdhandle\cmdhandle.cpp"
#include "hpc168.h"
#include "hpc168.cpp"
#include "hpcLib.h"
#include "hpcLib.cpp"

new g_answerBuf[CMDHANDLE_DATA];

main()
{
    new cmd = GetVar(gCmd);
    if ((cmd < CMD_MIN) || (cmd > CMD_MAX))
    {
        sendTextAnswer("cmd?");
        return;
    }
    if (!GetVar(gParamsInited))
    {
        sendTextAnswer("wait init");
        return;
    }
    switch(cmd)
    {
        case CMD_GET_ALL_SETTINGS: makeAllSettingsAnswer();
        case CMD_ADD_SENSOR_HANDLER: addSensorHandler();
        case CMD_ENABLE: setEnable();
        case CMD_SET_BAUD_RATE: handlerSetBaudRate();
        case CMD_SET_TAG_IDS: setDoorsIgnitionTagIds();
        case CMD_CHANGE_NO_IGNITION_TIMER: changeNoIgnitionTimer();
    }
    cmdHandlerSendPreparedAnswer(g_answerBuf);
}

sendTextAnswer(const text{})
{
    cmdHandlerAddTextToAnswer(g_answerBuf, text);
    cmdHandlerSendPreparedAnswer(g_answerBuf);
}

addSensorHandler()
{
    new sensorIdx = GetVar(gCmdParam0);
    coerce(sensorIdx, HPC_LIB_SENSOR_IDX_MIN, HPC_LIB_SENSOR_IDX_MAX);
    new addr = GetVar(gCmdParam1);
    if (addr != HPC_LIB_SENSOR_ADDR_UNUSED)
    {
        if (!hpc168isAddrValid(addr))
        {
            cmdHandlerAddTextToAnswer(g_answerBuf, "addr?");
            return;
        }
        #ifndef HPC168_DEBUG
        new foundSensorIdx = -1;
        for (new i = 0; i < HPC_LIB_QUANTITY_SENSORS_MAX; i++)
        {
            if (hpcLibGetAddress(i) == addr)
            {
                foundSensorIdx = i;
                break;
            }
        }
        if ((foundSensorIdx >= 0) && (foundSensorIdx != sensorIdx))
        {
            cmdHandlerAddTextToAnswer(g_answerBuf, "addr already used");
            return;
        }
        #endif
    }
    hpcLibSetAddress(sensorIdx, addr);
    hpcLibSetDoorIn(sensorIdx, GetVar(gCmdParam2));
    makeAllSensorsSettingsAnswer();
}

makeAllSensorsSettingsAnswer()
{
    cmdHandlerAddTextToAnswer(g_answerBuf, "sens=[addr,in]");
    for (new i = 0; i < HPC_LIB_QUANTITY_SENSORS_MAX; i++)
    {
        cmdHandlerAddTextToAnswer(g_answerBuf, i ? "," : ":");
        cmdHandlerAddNumToAnswer(g_answerBuf, i);
        new addr = hpcLibGetAddress(i);
        cmdHandlerAddParValueToAnswer(g_answerBuf, "=[", hpc168isAddrValid(addr) ? addr : -1);
        new doorIn = hpcLibGetDoorIn(GetVar(gSensorInputs), i);
        cmdHandlerAddParValueToAnswer(g_answerBuf, ",", doorIn == HPC_LIB_DOOR_IN_UNUSED ? -1 : doorIn);
        cmdHandlerAddTextToAnswer(g_answerBuf, "]");
    }
}

setEnable()
{
    SetVar(gEnable, GetVar(gCmdParam0));
    makeSetEnableAnswer();
}

makeSetEnableAnswer()
{
    cmdHandlerAddTextToAnswer(g_answerBuf, GetVar(gEnable) ? "hpc168 on" : "hpc168 off");
}

handlerSetBaudRate()
{
    new baudrate = GetVar(gCmdParam0);
    if(!hpc168isBaudRateValid(baudrate))
    {
        cmdHandlerAddParValueToAnswer(g_answerBuf, "BaudRate is invalid");
        return;
    }
    SetVar(gPortBaudRate, baudrate);
    makeGetBaudRateAnswer();
}

makeGetBaudRateAnswer()
{
    cmdHandlerAddParValueToAnswer(g_answerBuf, "BaudRate=", GetVar(gPortBaudRate));
}

setDoorsIgnitionTagIds()
{
    SetVar(gIgnitionTagId, GetVar(gCmdParam0));
    SetVar(gDoorsTagId, GetVar(gCmdParam1));
    makeSetTagIdAnswer();
}

makeSetTagIdAnswer()
{
    cmdHandlerAddParValueToAnswer(g_answerBuf, "IgnitionTagId=", GetVar(gIgnitionTagId));
    cmdHandlerAddTextToAnswer(g_answerBuf, ";");
    cmdHandlerAddParValueToAnswer(g_answerBuf, "InputsTagId=", GetVar(gDoorsTagId));
}

changeNoIgnitionTimer()
{
    SetVar(gIgnitionTimerS, GetVar(gCmdParam0));
    makeIgnitionTimerAnswer();
}

makeIgnitionTimerAnswer()
{
    cmdHandlerAddParValueToAnswer(g_answerBuf, "NoIgnitionTimer=", GetVar(gIgnitionTimerS));
    cmdHandlerAddTextToAnswer(g_answerBuf, "secs");
}

makeAllSettingsAnswer()
{
    makeSetEnableAnswer();
    cmdHandlerAddTextToAnswer(g_answerBuf, ";");
    makeGetBaudRateAnswer();
    cmdHandlerAddTextToAnswer(g_answerBuf, ";");
    makeIgnitionTimerAnswer();
    cmdHandlerAddTextToAnswer(g_answerBuf, ";");
    makeSetTagIdAnswer();
    cmdHandlerAddTextToAnswer(g_answerBuf, ";");
    makeAllSensorsSettingsAnswer();
}

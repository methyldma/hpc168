// Обработчик "Принята команда HPC168SETGENERALCONFIG"
#include "gs_el_lib\cmdhandle\cmdhandle.h"
#include "gs_el_lib\cmdhandle\cmdhandle.cpp"
#include "configuration.h"
#include "configuration.cpp"

main()
{
    new baudrate = GetVar(gBaudrate);
    new ignitionPin = GetVar(gIgnitionPin);
    new levelOpenDoor = GetVar(gLevelOpenDoor);

    new setGeneralConfigCmd[CMDHANDLE_DATA];
    new config[CONFIG];

    if (!readConfigFromGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    if (!setGeneralSettingsToConfig(config, baudrate, ignitionPin, levelOpenDoor))
    {
        cmdHandlerAddTextToAnswer(setGeneralConfigCmd, "hpc168: input data error", 24);
        cmdHandlerSendPreparedAnswer(setGeneralConfigCmd);
        return;  
    }

    cmdHandlerAddTextToAnswer(setGeneralConfigCmd, "hpc168: speed=", 14);
    cmdHandlerAddNumToAnswer(setGeneralConfigCmd, baudrate);    
    cmdHandlerAddTextToAnswer(setGeneralConfigCmd, ", ignitionPin=", 14);
    cmdHandlerAddNumToAnswer(setGeneralConfigCmd, ignitionPin);
    cmdHandlerAddTextToAnswer(setGeneralConfigCmd, ", level open door=", 18);
    cmdHandlerAddNumToAnswer(setGeneralConfigCmd, levelOpenDoor);
    cmdHandlerSendPreparedAnswer(setGeneralConfigCmd);

    if (!writeConfigToGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    new romAvailable = GetVar(gRomAvailable);
    if (!romAvailable)
        return;

    if (!writeConfigToRom(config))
        return;

    Diagnostics("hpc168: write general settings - ok!");
}
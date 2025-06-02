// Обработчик "Принята команда HPC168EN"
#include "gs_el_lib\cmdhandle\cmdhandle.h"
#include "gs_el_lib\cmdhandle\cmdhandle.cpp"
#include "configuration.h"
#include "configuration.cpp"

main()
{
    new hpc168enCmd[CMDHANDLE_DATA];
    new config[CONFIG];

    new hpc168enable = GetVar(gHpc168enable);

    if (!readConfigFromGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    if (!setEnableToConfig(config, hpc168enable))
        return;

    cmdHandlerAddTextToAnswer(hpc168enCmd, "hpc168: enable=", 15);
    cmdHandlerAddNumToAnswer(hpc168enCmd, hpc168enable);
    cmdHandlerSendPreparedAnswer(hpc168enCmd);

    if (!writeConfigToGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    new romAvailable = GetVar(gRomAvailable);
    if (romAvailable != ROM_AVAILABLE)
        return;

    if (!writeConfigToRom(config))
        return;
}
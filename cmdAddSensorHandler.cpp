// Обработчик "Принята команда HPC168ADDSENS"
#include "gs_el_lib\cmdhandle\cmdhandle.h"
#include "gs_el_lib\cmdhandle\cmdhandle.cpp"
#include "configuration.h"
#include "configuration.cpp"

main()
{
    new address = GetVar(gSensorAddress);
    new pin = GetVar(gSensorPin);
    new swap = GetVar(gSensorSwap);

    new addSensorCmd[CMDHANDLE_DATA];
    new config[CONFIG];

    if (!readConfigFromGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    new quantitySensors;
    if (address == COMMAND_CLEAR_SENSORS_PARAM)
    {
        clearSensors(config);
        quantitySensors = 0;
        if (!setQuantitySensorsToConfig(config, quantitySensors))
            return;

        cmdHandlerAddTextToAnswer(addSensorCmd, "hpc168: clear sensors-ok", 24);
        cmdHandlerSendPreparedAnswer(addSensorCmd);
    }
    else
    {
        if (!getQuantitySensorsFromConfig(config, quantitySensors))
            return;

        if (quantitySensors >= QUANTITY_SENSORS_MAX)
        {
            cmdHandlerAddTextToAnswer(addSensorCmd, "hpc168: quantity sens-max", 25);
            cmdHandlerSendPreparedAnswer(addSensorCmd);
            return;
        }

        if (!addSensorToConfig(config, address, pin, swap, quantitySensors))
        {
            cmdHandlerAddTextToAnswer(addSensorCmd, "hpc168: input data-error", 24);
            cmdHandlerSendPreparedAnswer(addSensorCmd);
            return;
        }

        quantitySensors++;

        if (!setQuantitySensorsToConfig(config, quantitySensors))
            return;

        cmdHandlerAddTextToAnswer(addSensorCmd, "hpc168: sensor #", 16);
        cmdHandlerAddNumToAnswer(addSensorCmd, quantitySensors);
        cmdHandlerAddTextToAnswer(addSensorCmd, ", address=", 10);
        cmdHandlerAddNumToAnswer(addSensorCmd, address);
        cmdHandlerAddTextToAnswer(addSensorCmd, ", pin=", 6);
        cmdHandlerAddNumToAnswer(addSensorCmd, pin);
        cmdHandlerAddTextToAnswer(addSensorCmd, ", swap=", 7);
        cmdHandlerAddNumToAnswer(addSensorCmd, swap);
        cmdHandlerSendPreparedAnswer(addSensorCmd);
    }

    if (!writeConfigToGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    new romAvailable = GetVar(gRomAvailable);
    if (romAvailable != ROM_AVAILABLE)
        return;

    if (!writeConfigToRom(config))
        return;

    Diagnostics("hpc168: add sensor %d-ok!", address);
}
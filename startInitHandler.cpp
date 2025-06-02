// Обработчик стартовой инициализации терминала
#include "gs_el_lib\array\array.h"
#include "gs_el_lib\array\array.cpp"
#include "gs_el_lib\diag\diag.h"
#include "gs_el_lib\diag\diag.cpp"

#include "configuration.h"
#include "configuration.cpp"

main()
{
    new config[CONFIG];
    new sensorsSettings[SENSORS_SETTINGS];

    new romAvailable = getRomAvailable();
    SetVar(gRomAvailable, romAvailable);

    Diagnostics("hpc168: rom available=%d", romAvailable);

    if (!romAvailable)
        return;

    if (!readConfigFromRom(config))
        return;

    if (!writeConfigToGlobal(config, configVarAddr, sizeof configVarAddr))
        return;

    Diagnostics("hpc168: read config from rom - ok!");
}

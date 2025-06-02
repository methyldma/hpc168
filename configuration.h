#ifndef CONFIGURATION_H
#define CONFIGURATION_H

#define DEBUG

#define QUANTITY_SENSORS_MAX 8

#define CONFIG_BYTE_SIZE_MAX 32
#if (CONFIG_BYTE_SIZE_MAX % 4) == 0
#define CONFIG_SIZE_MAX CONFIG_BYTE_SIZE_MAX / 4
#else
#define CONFIG_SIZE_MAX CONFIG_BYTE_SIZE_MAX / 4 + 1
#endif

#define COMMAND_CLEAR_SENSORS_PARAM -1

#define CONFIG_ENABLE_POS 0
#define CONFIG_QUANTITY_SENSORS_POS 1
#define CONFIG_BAUDRATE_HIGH_POS 2
#define CONFIG_BAUDRATE_LOW_POS 3
#define CONFIG_IGNITION_PIN_POS 4
#define CONFIG_LEVEL_OPEN_DOOR_POS 5
#define CONFIG_GENERAL_SETTINGS_SIZE 6
#define CONFIG_RESERVE_BYTE_1 6
#define CONFIG_RESERVE_BYTE_2 7
#define CONFIG_SENSORS_SETTINGS_POS 8
#define CONFIG_ADDRESSES_POS CONFIG_SENSORS_SETTINGS_POS
#define CONFIG_ADDRESSES_SIZE QUANTITY_SENSORS_MAX
#define CONFIG_PINS_POS 16
#define CONFIG_PINS_SIZE QUANTITY_SENSORS_MAX
#define CONFIG_SWAP_POS 24
#define CONFIG_SWAP_SIZE QUANTITY_SENSORS_MAX
#define CONFIG_SENSORS_SETTINGS_SIZE CONFIG_ADDRESSES_SIZE + CONFIG_PINS_SIZE + CONFIG_SWAP_SIZE

#define ROM_AVAILABLE 1
#define ROM_UNAVAILABLE 0
#define ROM_KEY_CONFIG_START 1
#define ROM_DATA_BYTE_MAX 128
#define ROM_KEY_MAX 32
#define ROM_BUF_SIZE_MAX 16

#define GENERAL_SETTINGS [ \
        .enable, \
        .quantitySensors, \
        .baudrate, \
        .ignitionPin, \
        .levelOpenDoor, \
]

#define SENSORS_SETTINGS [ \
        .addresses{QUANTITY_SENSORS_MAX}, \
        .pins{QUANTITY_SENSORS_MAX}, \
        .swap{QUANTITY_SENSORS_MAX}, \
]

#define CONFIG [ \
        .data{CONFIG_BYTE_SIZE_MAX}, \
        .dataSize, \
]

new configVarAddr[CONFIG_SIZE_MAX] = [
        GetVarAddr(gConfig0), GetVarAddr(gConfig1),
        GetVarAddr(gConfig2), GetVarAddr(gConfig3),
        GetVarAddr(gConfig4), GetVarAddr(gConfig5),
        GetVarAddr(gConfig6), GetVarAddr(gConfig7)        
];

clearSensors(objConfig[CONFIG]);
addSensorToConfig(objConfig[CONFIG], address, pin, swap, quantitySensors);
setEnableToConfig(objConfig[CONFIG], enable);
setQuantitySensorsToConfig(objConfig[CONFIG], quantitySensors);
setGeneralSettingsToConfig(objConfig[CONFIG], baudrate, ignitionPin, levelOpenDoor);
getSensorsSettingsFromConfig(objConfig[CONFIG], objSensorsSettings[SENSORS_SETTINGS]);
getEnableFromConfig(objConfig[CONFIG], &enable);
getQuantitySensorsFromConfig(objConfig[CONFIG], &quantitySensors);
getGeneralSettingsFromConfig(objConfig[CONFIG], &baudrate, &ignitionPin, &levelOpenDoor);
setParamToConfig(objConfig[CONFIG], param, value);
getParamFromConfig(objConfig[CONFIG], param, &value);
writeConfigToGlobal(objConfig[CONFIG], const configVarAddr[], configVarAddrSize);
readConfigFromGlobal(objConfig[CONFIG], const configVarAddr[], configVarAddrSize);
readConfigFromRom(objConfig[CONFIG]);
writeConfigToRom(objConfig[CONFIG]);


#endif // CONFIGURATION_H
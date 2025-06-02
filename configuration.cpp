#ifndef CONFIGURATION_LIB
#define CONFIGURATION_LIB

#include "gs_el_lib\array\array.h"
#include "gs_el_lib\array\array.cpp"
#include "gs_el_lib\devinfo\devinfo.h"
#include "gs_el_lib\devinfo\devinfo.cpp"
#include "configuration.h"
#include "globalVarAndRom.h"
#include "globalVarAndRom.cpp"
#include "hpc168.h"
#include "hpc168.cpp"
#include "io.h"

/**
 * @brief Очистить данные добавленных датчиков hpc168
 * @param[in] objConfig объект конфигурации
 */
clearSensors(objConfig[CONFIG])
{
    clearArrayStr(objConfig.data, objConfig.dataSize, CONFIG_SENSORS_SETTINGS_POS);
}

/**
 * @brief Добавить датчик hpc168 в конфигурацию
 * @param[inout] objConfig объект конфигурации
 * @param[in] address адрес датчика
 * @param[in] pin номер входа терминала куда подключен датчик двери, соответствующий датчику hpc168
 * @param[in] swap признак необходимости поменять местами вошедших/вышедших пассажиров на данном датчике hpc168
 * @param[in] quantitySensors количество датчиков
 * @return true - успешно, false - ошибка
 */
addSensorToConfig(objConfig[CONFIG], address, pin, swap, quantitySensors)
{
    if ((!hpc168isAddrValid(address)) || (pin < 0) || (pin > INPUT_PINS_MAX) || (swap < 0) || (swap > 1))
        return false;

    if ((quantitySensors < 0) && (quantitySensors > QUANTITY_SENSORS_MAX))
        return false;

    new pos;
    if (quantitySensors == 0)
        pos = 0;
    else
        pos = quantitySensors--;

    if (!num2array(address, 1, 0, objConfig.data, CONFIG_ADDRESSES_POS + pos, objConfig.dataSize))
        return false;

    if (!num2array(pin, 1, 0, objConfig.data, CONFIG_PINS_POS + pos, objConfig.dataSize))
        return false;

    if (!num2array(swap, 1, 0, objConfig.data, CONFIG_SWAP_POS + pos, objConfig.dataSize))
        return false;

    return true;
}

/**
 * @brief Получить настройки датчиков hpc168 из конфигурации
 * @param[in] objConfig объект конфигурации
 * @param[in] objSensorsSettings объект настроек датчиков hpc168
 * @return true - успешно, false - ошибка
 */
getSensorsSettingsFromConfig(objConfig[CONFIG], objSensorsSettings[SENSORS_SETTINGS])
{
    new count = insertArrayStr(objSensorsSettings.addresses, 0, CONFIG_ADDRESSES_SIZE, objConfig.data, objConfig.dataSize, CONFIG_ADDRESSES_POS);
    count += insertArrayStr(objSensorsSettings.pins, 0, CONFIG_PINS_SIZE, objConfig.data, objConfig.dataSize, CONFIG_PINS_POS);
    count += insertArrayStr(objSensorsSettings.swap, 0, CONFIG_SWAP_SIZE, objConfig.data, objConfig.dataSize, CONFIG_SWAP_POS);

    if (count != CONFIG_SENSORS_SETTINGS_SIZE)
        return false;

    return true;
}

/**
 * @brief Записать в конфигурацию параметр "Включение работы алгоритма"
 * @param[out] objConfig объект конфигурации
 * @param[in] enable параметр "Включение работы алгоритма"
 * @return true - успешно, false - ошибка
 */
setEnableToConfig(objConfig[CONFIG], enable)
{
    if ((enable > 1) || (enable < 0))
        return false;

    return setParamToConfig(objConfig, CONFIG_ENABLE_POS, enable);
}

/**
 * @brief Получить параметр "Включение работы алгоритма" из конфигурации
 * @param[in] objConfig объект конфигурации
 * @param[out] enable параметр "Включение работы алгоритма"
 * @return true - успешно, false - ошибка
 */
getEnableFromConfig(objConfig[CONFIG], &enable)
{
    return getParamFromConfig(objConfig, CONFIG_ENABLE_POS, enable);
}

/**
 * @brief Записать параметр "Количество датчиков hpc168" в конфигурацию
 * @param[out] objConfig объект конфигурации
 * @param[in] quantitySensors параметр "Количество датчиков hpc168"
 * @return true - успешно, false - ошибка
 */
setQuantitySensorsToConfig(objConfig[CONFIG], quantitySensors)
{
    if ((quantitySensors < 0) || (quantitySensors > QUANTITY_SENSORS_MAX))
        return false;

    return setParamToConfig(objConfig, CONFIG_QUANTITY_SENSORS_POS, quantitySensors);
}

/**
 * @brief Получить параметр "Количество датчиков hpc168" из конфигурации
 * @param[in] objConfig объект конфигурации
 * @param[out] quantitySensors параметр "Количество датчиков hpc168"
 * @return true - успешно, false - ошибка
 */
getQuantitySensorsFromConfig(objConfig[CONFIG], &quantitySensors)
{
    return getParamFromConfig(objConfig, CONFIG_QUANTITY_SENSORS_POS, quantitySensors);
}

/**
 * @brief Записать параметры в конфигурацию
 * @param[out] objConfig объект конфигурации
 * @param[in] baudrate скорость обмена данными, бит/с
 * @param[in] ignitionPin вход терминала, куда подключено "Зажигание"
 * @param[in] levelOpenDoor уровень напряжения с датчиков положения дверей в положении "Открыто"
 * @return true - успешно, false - ошибка
 */
setGeneralSettingsToConfig(objConfig[CONFIG], baudrate, ignitionPin, levelOpenDoor)
{
    if ((!hpc168isBaudRateValid(baudrate)) || (ignitionPin < 0) || (ignitionPin > INPUT_PINS_MAX) || (levelOpenDoor < 0) || (levelOpenDoor > 1))
        return false;

    if (!setParamToConfig(objConfig, CONFIG_BAUDRATE_HIGH_POS, baudrate >> 8))
        return false;

    if (!setParamToConfig(objConfig, CONFIG_BAUDRATE_LOW_POS, baudrate))
        return false;

    if (!setParamToConfig(objConfig, CONFIG_IGNITION_PIN_POS, ignitionPin))
        return false;

    if (!setParamToConfig(objConfig, CONFIG_LEVEL_OPEN_DOOR_POS, levelOpenDoor))
        return false;

    return true;
}

/**
 * @brief Получить параметры "Скорость", "Вход "Зажигание", "Уровень напряжения открытой двери" из конфигурации
 * @param[in] objConfig объект конфигурации
 * @param[out] baudrate скорость обмена данными, бит/с
 * @param[out] ignitionPin вход терминала, куда подключено "Зажигание"
 * @param[out] levelOpenDoor уровень напряжения с датчиков положения дверей в положении "Открыто"
 * @return true - успешно, false - ошибка
 */
getGeneralSettingsFromConfig(objConfig[CONFIG], &baudrate, &ignitionPin, &levelOpenDoor)
{
    new baud;
    if (!getParamFromConfig(objConfig, CONFIG_BAUDRATE_HIGH_POS, baud))
        return false;

    baudrate = baud << 8;
    if (!getParamFromConfig(objConfig, CONFIG_BAUDRATE_LOW_POS, baud))
        return false;
    baudrate += baud;

    if (!getParamFromConfig(objConfig, CONFIG_IGNITION_PIN_POS, ignitionPin))
        return false;

    if (!getParamFromConfig(objConfig, CONFIG_LEVEL_OPEN_DOOR_POS, levelOpenDoor))
        return false;

    return true;
}

/**
 * @brief Записать однобайтный параметр в конфигурацию
 * @param[out] objConfig объект конфигурации
 * @param[in] param позиция параметра в массиве кофигурации
 * @param[in] value значение параметра
 * @return true - успешно, false - ошибка
 */
setParamToConfig(objConfig[CONFIG], param, value)
{
    return num2array(value, 1, false, objConfig.data, param, objConfig.dataSize);
}

/**
 * @brief Получить однобайтный параметр из конфигурации
 * @param[in] objConfig объект конфигурации
 * @param[in] param позиция параметра в массиве кофигурации
 * @param[out] value значение параметра
 * @return true - успешно, false - ошибка
 */
getParamFromConfig(objConfig[CONFIG], param, &value)
{
    return array2num8unSign(objConfig.data, param, objConfig.dataSize, value);
}

/**
 * @brief Записать конфигурацию в глобальные переменные
 * @param[in] objConfig объект конфигурации
 * @param[in] configVarAddr массив адресов глобальных переменных
 * @param[in] configVarAddrSize размер массива адресов глобальных переменных
 * @return true - успешно, false - ошибка
 */
writeConfigToGlobal(objConfig[CONFIG], const configVarAddr[], configVarAddrSize)
{
    new count = writeDataToGlobalVar(configVarAddr, configVarAddrSize, 0, false, objConfig.data, objConfig.dataSize);

    return count == objConfig.dataSize;
}

/**
 * @brief Прочитать конфигурацию из глобальных переменных
 * @param[in] objConfig объект конфигурации
 * @param[in] configVarAddr массив адресов глобальных переменных
 * @param[in] configVarAddrSize размер массива адресов глобальных переменных
 * @return true - успешно, false - ошибка
 */
readConfigFromGlobal(objConfig[CONFIG], const configVarAddr[], configVarAddrSize)
{
    objConfig.dataSize = readDataFromGlobalVar(objConfig.data, CONFIG_BYTE_SIZE_MAX, 0, 0, configVarAddr, configVarAddrSize);

    return objConfig.dataSize == CONFIG_BYTE_SIZE_MAX;
}

/**
 * @brief Прочитать конфигурацию из ROM
 * @param[in] objConfig объект конфигурации
 * @return true - успешно, false - ошибка
 */
readConfigFromRom(objConfig[CONFIG])
{
    objConfig.dataSize = readDataFromRom(objConfig.data, CONFIG_BYTE_SIZE_MAX, ROM_KEY_CONFIG_START);

    return (objConfig.dataSize == CONFIG_BYTE_SIZE_MAX);
}

/**
 * @brief Записать конфигурацию из ROM
 * @param[in] objConfig объект конфигурации
 * @return true - успешно, false - ошибка
 */
writeConfigToRom(objConfig[CONFIG])
{
    objConfig.dataSize = CONFIG_BYTE_SIZE_MAX;

    new count = writeDataToRom(objConfig.data, objConfig.dataSize, ROM_KEY_CONFIG_START);

    return count == CONFIG_BYTE_SIZE_MAX;
}

#endif // CONFIGURATION_LIB
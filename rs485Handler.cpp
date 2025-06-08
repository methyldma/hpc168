// Обработчик RS485
#include "gs_el_lib\diag\diag.h"
#include "gs_el_lib\diag\diag.cpp"
#include "gs_el_lib\numeric\numeric.h"
#include "gs_el_lib\numeric\numeric.cpp"

#include "hpc168.h"
#include "hpc168.cpp"
#include "globalVarAndRom.h"
#include "globalVarAndRom.cpp"
#include "configuration.h"
#include "configuration.cpp"
#include "io.h"
#include "io.cpp"

#define QUANTITY_ATTEMPTS 3

#define QUANTITY_DOOR_MAX 8

#define DOOR_OPEN 1
#define DOOR_CLOSE 0

#define LEVEL_DOOR_OPEN_HIGH 1
#define LEVEL_DOOR_OPEN_LOW 0
#define LEVEL_PIN_HIGH 1
#define LEVEL_PIN_LOW 0

#define ERROR_DELAY_MS 3000

#define STATE_RESET_ERROR false
#define STATE_RESET_OK true

#define DATA_SERVER_SIZE_MAX 65
#define DATA_TYPE_VALUE 0x0A
#define ADDRESS_SENS_POS 1
#define STATE_SENS_POS 4
#define PASSENGERS_IN_LOW_POS 5
#define PASSENGERS_IN_HIGH_POS 6
#define PASSENGERS_OUT_LOW_POS 7
#define PASSENGERS_OUT_HIGH_POS 8
#define DATA_OFFSET 8

#define STATUS_CODE_SENSOR_NOT_USED 0     
#define STATUS_CODE_SENSOR_GET_PASSENGERS_SUCCESS 1    
#define STATUS_CODE_SENSOR_ERROR 2      
#define STATUS_CODE_INTERNAL_ERROR 3   

#define SETTINGS [ \
    .enable, \
    .quantitySensors, \
    .baudrate, \
    .ignitionPin, \
    .levelOpenDoor \
]

main()
{
    new settings[SETTINGS];
    new sensorsSettings[SENSORS_SETTINGS];

    if (!loadSettings(settings, sensorsSettings))
    {
        Diagnostics("hpc168: load settings error!");
        Delay(ERROR_DELAY_MS);
        return;
    }

    if (settings.enable == 0)
    {
        Diagnostics("hpc168: off");
        Delay(ERROR_DELAY_MS);
        return;
    }

    Diagnostics("hpc168: on");

    new ignition;
    if (!readInputPin(settings.ignitionPin, ignition))
        return;

    if (ignition == 0)
    {
        Diagnostics("hpc168: ignition-off");
        Delay(ERROR_DELAY_MS);
        return;        
    }

    Diagnostics("hpc168: ignition-on");

    if (!hpc168init(settings.baudrate))
    {
        Diagnostics("hpc168: init-error!");
        Delay(ERROR_DELAY_MS);
        return;
    }

    Diagnostics("hpc168: init-ok!");

    new door;
    new quantityDoors = settings.quantitySensors;
    new dataChanged = GetVar(gDataChanged);
    new doorNewState;
    new doorsPastStates = GetVar(gDoorsPastStates);
    new doorsCurrentStates = GetVar(gDoorsCurrentStates);
    new currentPassengersIn;
    new currentPassengersOut;

    new statesReset = GetVar(gStatesReset);
    new dataArr{DATA_SERVER_SIZE_MAX};
    new dataArrSize;
    dataArr{dataArrSize++} = DATA_TYPE_VALUE;

    // Основной цикл получения данных с датчиков положения дверей и датчиков пассажиропотока
    for (door = 0; (door < quantityDoors) && (door < QUANTITY_DOOR_MAX); door++)
    {
        dataArr{ADDRESS_SENS_POS + (door * DATA_OFFSET)} = sensorsSettings.addresses{door};
        dataArrSize += DATA_OFFSET;

        if (!readDoorState(settings.levelOpenDoor, sensorsSettings.pins{door}, doorNewState))
        {
            dataArr{STATE_SENS_POS + (door * DATA_OFFSET)} = STATUS_CODE_INTERNAL_ERROR;
            continue;
        }

        if (doorNewState == getState(door, doorsCurrentStates))
        {
            dataArr{STATE_SENS_POS + (door * DATA_OFFSET)} = STATUS_CODE_SENSOR_NOT_USED;
            continue;
        }

        doorsPastStates = setState(door, doorsPastStates, getState(door, doorsCurrentStates));
        doorsCurrentStates = setState(door, doorsCurrentStates, doorNewState);

        if (isDoorOpening(door, doorsCurrentStates, doorsPastStates))
        {
            Diagnostics("hpc168: door %d open", door);

            if (!hpc168resetWithRetries(sensorsSettings.addresses{door}))
            {
                Diagnostics("hpc168: %d reset-error", sensorsSettings.addresses{door});
                statesReset = setState(door, statesReset, STATE_RESET_ERROR);
                continue;
            }

            Diagnostics("hpc168: %d reset-ok", sensorsSettings.addresses{door});
            statesReset = setState(door, statesReset, STATE_RESET_OK);
        }
        else if (isDoorClosing(door, doorsCurrentStates, doorsPastStates))
        {
            Diagnostics("hpc168: door %d close", door);  
            dataChanged = true;

            if (getState(door, statesReset) == STATE_RESET_ERROR)
            {
                dataArr{STATE_SENS_POS + (door * DATA_OFFSET)} = STATUS_CODE_SENSOR_ERROR;
                continue;
            }

            if (!hpc168getPassengersWithRetries(sensorsSettings.addresses{door}, currentPassengersIn, currentPassengersOut, sensorsSettings.swap{door}, 50, QUANTITY_ATTEMPTS))
            {
                Diagnostics("hpc168: %d get passengers-error", sensorsSettings.addresses{door});
                dataArr{STATE_SENS_POS + (door * DATA_OFFSET)} = STATUS_CODE_SENSOR_ERROR;
                continue;
            }

            Diagnostics("hpc168: %d get passengers-ok", sensorsSettings.addresses{door});
            Diagnostics("hpc168: currentPassengersIn=%d, currentPassengersOut=%d", currentPassengersIn, currentPassengersOut);

            dataArr{STATE_SENS_POS + (door * DATA_OFFSET)} = STATUS_CODE_SENSOR_GET_PASSENGERS_SUCCESS;
            dataArr{PASSENGERS_IN_LOW_POS + (door * DATA_OFFSET)} = currentPassengersIn & 0xFF;
            dataArr{PASSENGERS_IN_HIGH_POS + (door * DATA_OFFSET)} = (currentPassengersIn >> 8) & 0xFF;
            dataArr{PASSENGERS_OUT_LOW_POS + (door * DATA_OFFSET)} = currentPassengersOut & 0xFF;
            dataArr{PASSENGERS_OUT_HIGH_POS + (door * DATA_OFFSET)} = (currentPassengersOut >> 8) & 0xFF;       
        }
    }

    if (dataChanged)
    {
        dataChanged = false;

        Diagnostics("hpc168: sendData %d bts:", dataArrSize);
        DiagnosticsHex(dataArr, dataArrSize);

        new arrEmpty{DATA_SERVER_SIZE_MAX};
        new arrEmptySize;
        arrEmpty{arrEmptySize++} = 0x0A;
        for (new i = 0; (i < quantityDoors) && (i < QUANTITY_DOOR_MAX); i++)
        {
            arrEmpty{arrEmptySize++} = sensorsSettings.addresses{i};
            arrEmpty{arrEmptySize++} = 0;
            arrEmpty{arrEmptySize++} = 0;
            arrEmpty{arrEmptySize++} = 0;
            arrEmpty{arrEmptySize++} = 0;
            arrEmpty{arrEmptySize++} = 0;
            arrEmpty{arrEmptySize++} = 0;
            arrEmpty{arrEmptySize++} = 0;
        }
        TagWriteArray(0x6A, arrEmptySize, arrEmpty);
        SavePoint();
        TagWriteArray(0x6A, dataArrSize, dataArr);
        TagWriteValue(0x62, 1);
        SavePoint();
        TagWriteValue(0x62, 0);
        TagWriteArray(0x6A, 0, dataArr);
    }

    SetVar(gDoorsCurrentStates, doorsCurrentStates);
    SetVar(gDoorsPastStates, doorsPastStates);
    SetVar(gStatesReset, statesReset);
}

loadSettings(settings[SETTINGS], sensorsSettings[SENSORS_SETTINGS])
{
    new config[CONFIG];

    if (!readConfigFromGlobal(config, configVarAddr, sizeof configVarAddr))
        return false;

    if (!getEnableFromConfig(config, settings.enable))
        return false;

    if (!getQuantitySensorsFromConfig(config, settings.quantitySensors))
        return false;

    if (!getGeneralSettingsFromConfig(config, settings.baudrate, settings.ignitionPin, settings.levelOpenDoor))
        return false;

    if (!getSensorsSettingsFromConfig(config, sensorsSettings))
        return false;

    return true;
}

/**
 * @brief Установить флаг-статус в переменной
 * @param[in] pos Позиция флага
 * @param[in] states Переменная, содержащая флаги-статусы
 * @param[in] stateValue Значение флага-статуса
 * @return Измененная переменная
 */
setState(pos, states, stateValue)
{
    return setBit(states, pos, stateValue);
}

/**
 * @brief Получить флаг-статус из переменной
 * @param[in] pos Позиция флага
 * @param[in] states Переменная, содержащая флаги-статусы
 * @return Значение флага-статуса
 */
getState(pos, states)
{
    return getBit(states, pos);
}

/**
 * @brief Функция-предикат. Перешла ли дверь из состояния "закрыта" в состояние "открыта"? Фиксирует момент открытия двери.
 * @param[in] door Порядковый номер двери
 * @param[in] doorsCurrentStates Переменная текущих статусов состояний дверей
 * @param[in] doorsPastState Переменная предыдущих статусов состояний дверей
 * @return true - дверь была открыта, false - дверь не была открыта
 */
isDoorOpening(door, doorsCurrentStates, doorsPastStates)
{
    return (getState(door, doorsCurrentStates) == DOOR_OPEN) && (getState(door, doorsPastStates) == DOOR_CLOSE)
}

/**
 * @brief Функция-предикат. Перешла ли дверь из состояния "открыта" в состояние "закрыта"? Фиксирует момент закрывания двери.
 * @param[in] door Порядковый номер двери
 * @param[in] doorsCurrentStates Переменная текущих статусов состояний дверей
 * @param[in] doorsPastState Переменная предыдущих статусов состояний дверей
 * @return true - дверь была закрыта, false - дверь не была закрыта
 */
isDoorClosing(door, doorsCurrentStates, doorsPastStates)
{
    return (getState(door, doorsCurrentStates) == DOOR_CLOSE) && (getState(door, doorsPastStates) == DOOR_OPEN)
}

/**
 * @brief Прочитать состояние двери
 * @param[in] levelOpenDoor Уровень напряжения на входе терминала, соответствующий открытой двери
 * @param[in] pinDoor Вход терминала, к которому подключен датчик двери
 * @param[inout] doorState Состояние двери
 * @return true - успешно, false - ошибка
 */
readDoorState(levelOpenDoor, pinDoor, &doorState)
{
    new pinValue;
    if (!readInputPin(pinDoor, pinValue))
        return false;

    if (((pinValue == LEVEL_PIN_HIGH) && (levelOpenDoor == LEVEL_DOOR_OPEN_HIGH)) ||
                            ((pinValue == LEVEL_PIN_LOW) && (levelOpenDoor == LEVEL_DOOR_OPEN_LOW)))  
        doorState = DOOR_OPEN;
    else   
        doorState = DOOR_CLOSE;

    return true;
}

#ifdef DEBUG
#define HPC168_DEBUG
#endif

#define HPC_MAIN_TIMER_MS 1000
#define HPC_MAIN_NO_INPUTS_TIMER_MS (1 * MS_PER_MINUTE)

#define DOOR_OPEN 1
#define DOOR_CLOSE 0

#define STATUS_CODE_SENSOR_NOT_USED 0
#define STATUS_CODE_SENSOR_GET_PASSENGERS_SUCCESS 1
#define STATUS_CODE_INTERNAL_ERROR 3

#include "_libs\numeric\numeric.h"
#include "_libs\numeric\numeric.cpp"
#include "_libs\userArray\userArray.h"
#include "_libs\userArray\userArray.cpp"
#include "_libs\time\time.h"
#include "_libs\time\time.cpp"

#include "hpc168.h"
#include "hpc168.cpp"
#include "hpcLib.h"
#include "hpcLib.cpp"

main()
{
    if(!GetVar(gParamsInited) || !isTimerExpired(GetVar(gMainUptime), HPC_MAIN_TIMER_MS))
        return;

    SetVar(gMainUptime, GetVar(UPTIME));

    if(hpcLibHasIgnition())
        SetVar(gIgnitionUptime, GetVar(UPTIME));
    else if(isTimerExpired(GetVar(gIgnitionUptime), (GetVar(gIgnitionTimerS) * MS_PER_SECOND)))
    {
        SetVar(gIsResetNeeded, 1);
        return;
    }

    new settings[SENSORS_SETTINGS];
    if (!GetVar(gEnable) || !hpcLibLoadSensorSettings(settings))
    {
        Diagnostics("hpc168: off");
        SetVar(gIsResetNeeded, 1);
        return;
    }

    new res = hpc168init(settings.baudrate);
    Diagnostics("p%d init%s", HPC168_PORT_NUMBER, res == HPC168_OK ? "!" : "?");

    new isNoInputTimerExpired = false;
    if(isTimerExpired(GetVar(gNoInputsUptime), HPC_MAIN_NO_INPUTS_TIMER_MS))
    {
        isNoInputTimerExpired = true;
        SetVar(gNoInputsUptime, GetVar(UPTIME));
    }

    new door;
    new quantityDoors = settings.quantitySensors;
    new isDataChanged = false;
    new isOpened;
    new isDoorsOpenedPrev = GetVar(gIsDoorsOpenedPrev);
    new isDoorsOpened;
    new isNeedReset = GetVar(gIsResetNeeded);
    new userArray{USERARRAY_PASCOUNT_SIZE_MAX} = {USERARRAY_PASCOUNT_TYPE};
    new pos = USERARRAY_PASCOUNT_DATA_POS_MIN;
    for (door = 0; (door < quantityDoors) && (door < HPC_LIB_QUANTITY_SENSORS_MAX); door++)
    {
        new sensor[USERARRAY_PASCOUNT_SENSOR_DATA];
        sensor.addr = settings.addresses{door};

        if(isNeedReset && !wasSensorReset(settings.addresses{door}))
        {
            addSensorStatus(sensor, userArray, USERARRAY_PASCOUNT_SIZE_MAX, STATUS_CODE_INTERNAL_ERROR, pos);
            continue;
        }
        if (!hpcLibGetDoorState(settings.inputs, door, isOpened))
        {
            addSensorStatus(sensor, userArray, USERARRAY_PASCOUNT_SIZE_MAX, STATUS_CODE_SENSOR_NOT_USED, pos);
            continue;
        }

        if((isOpened == HPC_LIB_GS_WITHOUT_INPUTS) && (!isNoInputTimerExpired ||
            !writePassengersAmountToStruct(sensor, settings, door, userArray, USERARRAY_PASCOUNT_SIZE_MAX, pos) ||
            !hpcLibCheckChangesNoInput(door, sensor.incoming, sensor.outgoing)))
        {
            continue;
        }
        else if(isOpened != HPC_LIB_GS_WITHOUT_INPUTS)
        {
            isDoorsOpened = setBit(isDoorsOpened, door, isOpened);

            if (isOpened == getBit(isDoorsOpenedPrev, door))
                continue;

            if (isDoorOpening(door, isDoorsOpened, isDoorsOpenedPrev))
            {
                Diagnostics("hpc168: door %d opened", door);
                continue;
            }

            if (!isDoorClosing(door, isDoorsOpened, isDoorsOpenedPrev))
                continue;
            
            Diagnostics("hpc168: door %d closed", door);
            if(!writePassengersAmountToStruct(sensor, settings, door, userArray, USERARRAY_PASCOUNT_SIZE_MAX, pos))
                continue;
        }

        userArrayAddPasCounting(userArray, USERARRAY_PASCOUNT_SIZE_MAX, sensor, pos);
        isDataChanged = true;

        if(!wasSensorReset(settings.addresses{door}))
            addSensorStatus(sensor, userArray, USERARRAY_PASCOUNT_SIZE_MAX, STATUS_CODE_INTERNAL_ERROR, pos);
    }

    if(isNeedReset)
        SetVar(gIsResetNeeded,0);

    SetVar(gIsDoorsOpenedPrev, isDoorsOpened);

    new crc = crc32(userArray, pos, USERARRAY_PASCOUNT_DATA_POS_MIN);
    if (isDataChanged || ((pos > USERARRAY_PASCOUNT_DATA_POS_MIN) && (crc != GetVar(gUserArCrc))))
    {
        #ifdef HPC168_DEBUG
        Diagnostics("hpc168 userAr=%d:", pos);
        DiagnosticsHex(userArray, pos);
        #endif
        TagWriteArray(TAG_USER_ARRAY, pos, userArray);
        SavePoint();
        TagWriteArray(TAG_USER_ARRAY, 0, userArray);
        SetVar(gUserArCrc, crc);
    }
}

/**
 * @brief очистить регистры датчика
 * @param[in] addr адрес датчика
 * @return HPC168_OK - успешная очистка регистров; HPC168_ERROR - не удалось очистить регистры
 */
wasSensorReset(addr)
{
    new resetRes = hpc168reset(addr);
    Diagnostics(resetRes ? "hpc168: %d reset-ok" : "hpc168: %d reset-error", addr);
    return resetRes;
}

/**
 * @brief получить и записать в структуру датчика данные о пассажирах
 * @param[inout] sensor структура с данными датчика
 * @param[inout] settings структура с настройками датчика
 * @param[in] sensorIdx индекс датчика
 * @param[inout] userArray массив с данными от датчиков
 * @param[in] userArayMaxSize максимальный размер массива
 * @param[inout] pos Позиция флага-статуса
 * @return true - успешная запись в структуру; false - не удалось получить данные от датчика
 */
writePassengersAmountToStruct(sensor[USERARRAY_PASCOUNT_SENSOR_DATA], settings[SENSORS_SETTINGS], sensorIdx, userArray{}, userArayMaxSize, &pos)
{
    new currentPassengersIn;
    new currentPassengersOut;
    if(sensorIdx >= HPC_LIB_QUANTITY_SENSORS_MAX)
        return false;

    if (!hpc168requestPassAmount(settings.addresses{sensorIdx}, currentPassengersIn, currentPassengersOut))
    {
        Diagnostics("hpc168: %d get passengers-error", settings.addresses{sensorIdx});
        addSensorStatus(sensor, userArray, userArayMaxSize, STATUS_CODE_INTERNAL_ERROR, pos);
        return false;
    }

    Diagnostics("hpc168: %d currentPassengersIn=%d, currentPassengersOut=%d", settings.addresses{sensorIdx}, currentPassengersIn, currentPassengersOut);

    sensor.state = STATUS_CODE_SENSOR_GET_PASSENGERS_SUCCESS;
    sensor.incoming = currentPassengersIn;
    sensor.outgoing = currentPassengersOut;
    return true;
}

/**
 * @brief Добавить статус датчика
 * @param[inout] sensor структура с данными датчика
 * @param[inout] userArray массив с данными от датчиков
 * @param[in] userArayMaxSize максимальный размер массива
 * @param[in] status Значение флага-статуса
 * @param[inout] pos Позиция флага-статуса
 * @return true - успешная запись в массив; false - неудачная запись
 */
addSensorStatus(sensor[USERARRAY_PASCOUNT_SENSOR_DATA], userArray{}, userArayMaxSize, status, &pos)
{
    sensor.state = status;
    return userArrayAddPasCounting(userArray, userArayMaxSize, sensor, pos);
}

/**
 * @brief Функция-предикат. Перешла ли дверь из состояния "закрыта" в состояние "открыта"? Фиксирует момент открытия двери.
 * @param[in] door Порядковый номер двери
 * @param[in] isDoorsOpened Переменная текущих статусов состояний дверей
 * @param[in] doorsPastState Переменная предыдущих статусов состояний дверей
 * @return true - дверь была открыта, false - дверь не была открыта
 */
isDoorOpening(door, isDoorsOpened, isDoorsOpenedPrev)
{
    return (getBit(isDoorsOpened, door) == DOOR_OPEN) && (getBit(isDoorsOpenedPrev, door) == DOOR_CLOSE);
}

/**
 * @brief Функция-предикат. Перешла ли дверь из состояния "открыта" в состояние "закрыта"? Фиксирует момент закрывания двери.
 * @param[in] door Порядковый номер двери
 * @param[in] isDoorsOpened Переменная текущих статусов состояний дверей
 * @param[in] doorsPastState Переменная предыдущих статусов состояний дверей
 * @return true - дверь была закрыта, false - дверь не была закрыта
 */
isDoorClosing(door, isDoorsOpened, isDoorsOpenedPrev)
{
    return (getBit(isDoorsOpened, door) == DOOR_CLOSE) && (getBit(isDoorsOpenedPrev, door) == DOOR_OPEN);
}

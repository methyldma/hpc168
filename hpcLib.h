#ifndef HPC_LIB_H
#define HPC_LIB_H

#define HPC_LIB_QUANTITY_SENSORS_MAX 8

#define HPC_LIB_SENSOR_PASS_DATA_IN_VAR 4
#define HPC_LIB_SENSOR_ADDRS_IN_ONE_VAR 4
#define HPC_LIB_SENSOR_ADDRS_FIRST_POS 0
#define HPC_LIB_SENSOR_IDX_MIN 0
#define HPC_LIB_SENSOR_IDX_MAX (HPC_LIB_QUANTITY_SENSORS_MAX - 1)
#define HPC_LIB_DOOR_IN_UNUSED 0xF
#define HPC_LIB_GS_WITHOUT_INPUTS -1
#define HPC_LIB_SENSOR_ADDR_UNUSED -1
#define HPC_LIB_BITS_FOR_ONE_IN 4
#define HPC_LIB_IGNITION_SATATUS_BIT 0x200

#define HPC_LIB_SEMAPHORE_IDX 0
#define HPC_LIB_SEMAPHORE_TIMEOUT_MS 60000

#define SENSORS_SETTINGS [ \
        .quantitySensors, \
        .baudrate, \
        .addresses{HPC_LIB_QUANTITY_SENSORS_MAX}, \
        .inputs, \
]

#include "_libs\gdefines.h"

/**
 * @brief получить состояние зажигания
 * @return true - зажигание включено, false - зажигание выключено
 */
forward stock hpcLibHasIgnition();

/**
 * @brief загрузить настройки из глобальных переменных
 * @param[inout] sensorsSettings структура с настройками
 * @return HPC168_OK - настройки записаны в структуру; HPC168_ERROR - не удалось записать настройки, алгоритм отключен
 */
forward stock hpcLibLoadSensorSettings(sensorsSettings[SENSORS_SETTINGS]);

/**
 * @brief Получить значение адреса по индексу
 * @param[in] sensorIndex индекс датчика
 * @return значение адреса
 */
forward stock hpcLibGetAddress(sensorIndex);

/**
 * @brief Получить значение глобальных переменных по количеству пассажиров
 * @param[in] sensorIndex индекс датчика
 * @param[out] sensorPasIn переменная, хранящая количество вошедших пассажиров по датчику
 * @param[out] sensorPasOut переменная, хранящая количество вышедших пассажиров по датчику
 */
forward stock hpcLibGetGlobalPass(sensorIndex, &sensorPasIn, &sensorPasOut);

/**
 * @brief Записать значение глобальных переменных по количеству пассажиров
 * @param[in] sensorIndex индекс датчика
 * @param[out] sensorPasIn переменная, хранящая общее количество вошедших пассажиров
 * @param[out] sensorPasOut переменная, хранящая общее количество вышедших пассажиров
 */
forward stock hpcLibSetGlobalPass(sensorIndex, sensorPasIn, sensorPasOut);

/**
 * @brief Проверить изменения данных датчика
 * @param[in] sensorIndex индекс датчика
 * @param[in] receivedIncoming переменная, хранящая полученное количество вошедших пассажиров
 * @param[in] receivedOutgoing переменная, хранящая полученное количество вышедших пассажиров
 * @return true - данные изменились, false - данные не поменялись
 */
forward stock hpcLibCheckChangesNoInput(sensorIndex, receivedIncoming, receivedOutgoing);

/**
 * @brief Получить назначенный выход по индексу двери
 * @param[in] sensorInputs переменная с данными о назначенных входах
 * @param[in] sensorIndex индекс двери(датчика, установленного у этой двери)
 * @return назначенный выход
 */
forward stock hpcLibGetDoorIn(sensorInputs, sensorIndex);

/**
 * @brief Прочитать состояние двери
 * @param[in] sensorInputs переменная с данными о назначенных входах
 * @param[in] sensorIndex индекс двери(датчика, установленного у этой двери)
 * @param[out] isOpened Состояние двери
 * @return HPC168_OK - успешно, HPC168_ERROR - ошибка
 */
forward stock hpcLibGetDoorState(sensorInputs, sensorIndex, &isOpened);

/**
 * @brief Записать в глобальную переменную установленный датчику выход
 * @param[in] sensorIndex индекс двери(датчика, установленного у этой двери)
 * @param[in] inIndex индекс установленного входа
 */
forward stock hpcLibSetDoorIn(sensorIndex, inIndex);

/**
 * @brief Записать в глобальную переменную значение адреса
 * @param[in] sensorIndex индекс датчика
 * @param[in] addr установленный адрес
 */
forward stock hpcLibSetAddress(sensorIndex, addr);

#endif //!< HPC_LIB_H 
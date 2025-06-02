#ifndef GLOBAL_VAR_AND_ROM_LIB
#define GLOBAL_VAR_AND_ROM_LIB

/**
 * @brief Считать массив однобайтных элементов из глобальных переменных
 * @param[out] data целевой массив однобайтных элементов, куда считывается
 * @param[in] dataSize размер массива однобайтных элементов
 * @param[in] dataPos смещение в целевом
 * @param[in] littleEnd порядок хранения байт в глобальных переменных: true - littleEndian, false - bigEndian
 * @param[in] globalVarAddr массив, содержащий адреса глобальных переменных
 * @param[in] globalVarAddrSize размер массива адресов глобальных переменных
 * @param[in] globalVarAddrPos смещение в массиве адресов глобальных переменных, с которого начинать копирование
 * @return количество считанных однобайтных элементов
 */
readDataFromGlobalVar(data{}, dataSize, dataPos, littleEnd, const globalVarAddr[], globalVarAddrSize, globalVarAddrPos = 0)
{
    if (globalVarAddrPos < 0)
        globalVarAddrPos = 0;

    if (dataPos < 0)
        dataPos = 0;

    new num;
    new i;
    new j = 4;
    new count = dataPos;
    for (i = 0; ((globalVarAddrPos + i) < globalVarAddrSize) && (count < dataSize); i++)
    {
        num = GetVar(globalVarAddr[i]);
        while (!num2array(num, j, littleEnd, data, count, dataSize))
            j--;

        count += j;
    }

    return count;
}

/**
 * @brief Записать массив однобайтных элементов в глобальные переменные
 * @param[out] globalVarAddr массив, содержащий адреса глобальных переменных, в которые копируются однобайтные элементы
 * @param[in] globalVarAddrSize размер массива адресов глобальных переменных
 * @param[in] globalVarAddrPos смещение в массиве адресов глобальных переменных
 * @param[in] littleEnd порядок хранения байт в глобальных переменных: true - littleEndian, false - bigEndian
 * @param[in] data массив однобайтных элементов, который записывается
 * @param[in] dataSize размер массива однобайтных элементов
 * @param[in] dataPos смещение с которого начинается копирование
 * @return количество записанных однобайтных элементов
 */

writeDataToGlobalVar(const globalVarAddr[], globalVarAddrSize, globalVarAddrPos, littleEnd, const data{}, dataSize, dataPos = 0)
{
    if (globalVarAddrPos < 0)
        globalVarAddrPos = 0;

    if (dataPos < 0)
        dataPos = 0;

    new num;
    new i;
    new j = 4;
    new count = dataPos;
    for (i = 0; ((globalVarAddrPos + i) < globalVarAddrSize) && (count < dataSize); i++)
    {
        while (!array2num(data, count, dataSize, j, littleEnd, false, num))
            j--;

        count += j;
        SetVar(globalVarAddr[i], num);
    }
    return count;
}

/**
 * @brief Установить значение в глобальной переменной по ее индексу
 * @param[in] value значение
 * @param[in] idx индекс глобальной переменной в массиве адресов глобальных переменных
 * @param[in] globalVarAddr массив адресов глобальных переменных
 * @param[in] globalVarAddrSize размер массива адресов глобальных переменных
 * @return true - успешно, false - ошибка
 */
setVarInGlobalVar(value, idx, const globalVarAddr[], globalVarAddrSize)
{
    if ((idx < 0) || (idx >= globalVarAddrSize))
        return false;

    SetVar(globalVarAddr[idx], value);

    return true;
}

/**
 * @brief Получить значение из глобальной переменной по ее индексу
 * @param[in] idx индекс глобальной переменной в массиве адресов глобальных переменных
 * @param[in] globalVarAddr массив адресов глобальных переменных
 * @param[in] globalVarAddrSize размер массива адресов глобальных переменных
 * @param[out] value значение
 * @return true - успешно, false - ошибка
 */
getVarFromGlobalVar(idx, const globalVarAddr[], globalVarAddrSize, &value)
{
    if ((idx < 0) || (idx >= globalVarAddrSize))
        return false;

    value = GetVar(globalVarAddr[idx]);

    return true;
}

/**
 * @brief Считать массив однобайтных элементов из ROM (ДОРАБОТАТЬ)
 * @param[out] data целевой массив однобайтных элементов, куда считывается
 * @param[in] dataSize размер массива однобайтных элементов
 * @param[in] keyStart начальное значение ключа для чтения из ROM
 * @return количество считанных элементов
 */
readDataFromRom(data{}, dataSize, keyStart)
{
    new romBuf{ROM_BUF_SIZE_MAX};
    new key = keyStart;
    new count;
    if (ROMRead(key, romBuf, ROM_BUF_SIZE_MAX))
        count += insertArrayStr(data, count, dataSize, romBuf, ROM_BUF_SIZE_MAX);

    key++;
    if (ROMRead(key, romBuf, ROM_BUF_SIZE_MAX))
        count += insertArrayStr(data, count, dataSize, romBuf, ROM_BUF_SIZE_MAX);

    return count;
}

/**
 * @brief Записать массив однобайтных элементов в ROM (ДОРАБОТАТЬ)
 * @param[out] data массив однобайтных элементов, который записывается
 * @param[in] dataSize размер массива однобайтных элементов
 * @param[in] keyStart начальное значение ключа для чтения из ROM
 * @return количество записанных элементов
 */
writeDataToRom(const data{}, dataSize, keyStart)
{
    new romBuf{ROM_BUF_SIZE_MAX};
    new key = keyStart;
    new count = insertArrayStr(romBuf, 0, ROM_BUF_SIZE_MAX, data, dataSize, count);

    if (!ROMWrite(key, romBuf, ROM_BUF_SIZE_MAX))
        return false;

    key++;
    count += insertArrayStr(romBuf, 0, ROM_BUF_SIZE_MAX, data, dataSize, count);
    if (!ROMWrite(key, romBuf, ROM_BUF_SIZE_MAX))
        return false;

    return count;
}

/**
 * @brief Получить информацию о поддержке терминалом функций работы с ROM
 * \return true - поддерживает, false - нет
 */
getRomAvailable()
{
    new softMaj;
    new softMin;

    getSoftVersion(softMaj, softMin);

#ifdef DEBUG
    Diagnostics("maj = %d, min = %d", softMaj, softMin);
#endif

    return isRomAvailable(getModel(), softMaj, softMin) ? ROM_AVAILABLE : ROM_UNAVAILABLE;
}

#endif // GLOBAL_VAR_AND_ROM_LIB
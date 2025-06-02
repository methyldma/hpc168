#ifndef GLOBAL_VAR_AND_ROM_H
#define GLOBAL_VAR_AND_ROM_H

#define ROM_BUF_SIZE_MAX 16

readDataFromGlobalVar(data{}, dataSize, dataPos, littleEnd, const globalVarAddr[], globalVarAddrSize, globalVarAddrPos=0);
writeDataToGlobalVar(const globalVarAddr[], globalVarAddrSize, globalVarAddrPos, littleEnd, const data{}, dataSize, dataPos=0);
readDataFromRom(data{}, dataSize, keyStart);
writeDataToRom(const data{}, dataSize, keyStart);
getRomAvailable();

#endif // GLOBAL_VAR_AND_ROM_H
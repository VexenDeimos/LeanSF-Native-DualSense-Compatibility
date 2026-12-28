#pragma once
#include "Windows.h"
#include <openssl/sha.h>
using BCRYPT_ALG_HANDLE=void*;
constexpr auto BCRYPT_SHA256_ALGORITHM=L"SHA256";
inline int BCryptOpenAlgorithmProvider(void**,const wchar_t*,void*,ULONG){return 0;}
inline int BCryptCloseAlgorithmProvider(void*,ULONG){return 0;}
inline int BCryptHash(void*,void*,ULONG,unsigned char* data,ULONG n,unsigned char* output,ULONG bytes){
    return bytes==32 && SHA256(data,n,output)?0:-1;
}

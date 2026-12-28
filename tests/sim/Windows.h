// Linux test double. Only tests/sim/run.sh adds this directory to includes.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#include <stdexcept>
#define WINAPI
using DWORD=std::uint32_t;
using ULONG=std::uint32_t;
using ULONGLONG=std::uint64_t;
using HMODULE=void*;
using HANDLE=void*;
using LPCSTR=const char*;
using FARPROC=std::intptr_t(*)();
struct OVERLAPPED {};
#define INVALID_HANDLE_VALUE reinterpret_cast<void*>(-1)
#define MAKEINTRESOURCEA(n) reinterpret_cast<const char*>(std::uintptr_t(n))
constexpr DWORD ERROR_DEVICE_NOT_CONNECTED=1167,ERROR_SUCCESS=0;
constexpr DWORD PAGE_EXECUTE=16,PAGE_EXECUTE_READ=32;
constexpr DWORD PAGE_GUARD=256, PAGE_NOACCESS=1, PAGE_READWRITE=4, PAGE_WRITECOPY=8, MEM_COMMIT=4096, MEM_IMAGE=0x1000000;
constexpr DWORD IMAGE_DOS_SIGNATURE=0x5a4d,IMAGE_NT_SIGNATURE=0x4550,IMAGE_FILE_MACHINE_AMD64=0x8664,IMAGE_NT_OPTIONAL_HDR64_MAGIC=0x20b;
struct IMAGE_DOS_HEADER{std::uint16_t e_magic;unsigned char pad[58];std::int32_t e_lfanew;};
struct IMAGE_NT_HEADERS64{
    DWORD Signature;
    struct {std::uint16_t Machine;unsigned char rest[18];} FileHeader;
    struct {std::uint16_t Magic;unsigned char pad[54];DWORD SizeOfImage;unsigned char extra[52];struct Entry{DWORD VirtualAddress,Size;} DataDirectory[16];} OptionalHeader;
};
struct MEMORY_BASIC_INFORMATION { void* BaseAddress;void* AllocationBase;std::size_t RegionSize; DWORD Type,State,Protect; };
namespace sim {
inline std::vector<std::uint8_t> image;
inline std::wstring path;
inline std::vector<DWORD> protection;
inline ULONGLONG now=100;
inline void* failWrite=nullptr;
inline int windows,xi;
inline FARPROC input=nullptr;
inline bool sameOrdinal=true;
inline bool loaded=true;
inline void* eventSlot=nullptr;
inline std::uintptr_t gameBase(){return reinterpret_cast<std::uintptr_t>(&eventSlot)-0x4d095a8;}
inline void* gameCode(){return reinterpret_cast<void*>(gameBase()+0x1ebeff0);}
inline bool executable=true;
}
inline ULONGLONG GetTickCount64(){return sim::now;}
inline HMODULE GetModuleHandleW(const wchar_t* name){
    if(!name)return reinterpret_cast<void*>(sim::gameBase());
    if(!std::wcscmp(name,L"LeanSF.dll"))return sim::loaded?sim::image.data():nullptr;
    if(!std::wcscmp(name,L"kernel32.dll"))return &sim::windows;
    if(!std::wcscmp(name,L"XINPUT1_4.dll"))return &sim::xi;
    return nullptr;
}
inline DWORD GetModuleFileNameW(HMODULE,wchar_t* out,DWORD n){
    if(sim::path.size()>=n)return n;
    std::wcscpy(out,sim::path.c_str());return static_cast<DWORD>(sim::path.size());
}
inline FARPROC GetProcAddress(HMODULE h,LPCSTR name){
    if(reinterpret_cast<std::uintptr_t>(name)<=65535)
        return h==&sim::xi && name==MAKEINTRESOURCEA(2) && sim::sameOrdinal?sim::input:nullptr;
    if(h==&sim::windows&&!std::strcmp(name,"GetProcAddress"))return reinterpret_cast<FARPROC>(&GetProcAddress);
    if(h==&sim::xi&&!std::strcmp(name,"XInputGetState"))return sim::input;
    return nullptr;
}
inline int VirtualQuery(const void* ptr,MEMORY_BASIC_INFORMATION* m,std::size_t){
    if(ptr==&sim::eventSlot || ptr==sim::gameCode()){
        *m={const_cast<void*>(ptr),GetModuleHandleW(nullptr),8,MEM_IMAGE,MEM_COMMIT,
            ptr==&sim::eventSlot || !sim::executable ? PAGE_READWRITE:PAGE_EXECUTE_READ};
        return 1;
    }
    auto start=sim::image.data();
    const auto offset=static_cast<const std::uint8_t*>(ptr)-start;
    if(offset<0 || static_cast<std::size_t>(offset)>=sim::image.size())return 0;
    *m={start,start,sim::image.size(),MEM_IMAGE,MEM_COMMIT,sim::protection[offset>>12]};return 1;
}
inline int VirtualProtect(void*,std::size_t,DWORD,DWORD* prev){*prev=PAGE_READWRITE;return 1;}
inline void* InterlockedCompareExchangePointer(void* volatile* p,void* v,void* expected){
    if(reinterpret_cast<const volatile void*>(p)==sim::failWrite)return &sim::windows;
    auto old=*p;
    if(old==expected)*p=v;
    return old;
}
using PUCHAR=unsigned char*;
using LONG=std::int32_t;
struct POINT { LONG x,y; };
struct IMAGE_IMPORT_DESCRIPTOR { DWORD OriginalFirstThunk,TimeDateStamp,ForwarderChain,Name,FirstThunk; };
constexpr DWORD IMAGE_DIRECTORY_ENTRY_IMPORT=1,PAGE_READONLY=2,PAGE_EXECUTE_READWRITE=64,PAGE_EXECUTE_WRITECOPY=128;
constexpr ULONGLONG IMAGE_ORDINAL_FLAG64=1ull<<63;
inline DWORD GetCurrentProcessId(){return 1;}
inline void* GetForegroundWindow(){return &sim::windows;}
inline void GetWindowThreadProcessId(void*,DWORD* p){*p=GetCurrentProcessId();}
inline int GetAsyncKeyState(int){return 0;}
inline int GetCursorPos(POINT* p){*p={};return 1;}
inline LONG InterlockedCompareExchange(volatile LONG* p,LONG,LONG){return *p;}
inline LONG InterlockedExchangeAdd(volatile LONG* p,LONG n){auto v=*p;*p=v+n;return v;}

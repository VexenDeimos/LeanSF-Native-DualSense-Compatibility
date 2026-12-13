#include "SadMappedButtons.h"
using leancompat::mergeSadMappedButtons;
static_assert(mergeSadMappedButtons(0,0)==0);
static_assert(mergeSadMappedButtons(0,0x40)==0x40);
static_assert(mergeSadMappedButtons(0x40,0)==0x40);
static_assert(mergeSadMappedButtons(0x40,0x40)==0x40);
static_assert(mergeSadMappedButtons(0x100,0xC042)==0xC142);
static_assert(mergeSadMappedButtons(1,2)==1);
static_assert(mergeSadMappedButtons(6,2)==6);
static_assert(mergeSadMappedButtons(1,0xC042)==0xC041);
static_assert(mergeSadMappedButtons(0,0xFFFF0000u)==0);
static_assert(mergeSadMappedButtons(0,0x0C00)==0);
int main(){}

#include "Mods/ACEAutoQuest.h"

namespace ACEAutoQuest
{
bool IsTrial(uint32 Cell)
{
    if(uint16(Cell)<256)return false;
    switch(Cell>>16)
    {
        case 0x1f4:case 0x112:case 0x2a2:case 0x2a6:case 0x2a7:case 0x2a8:return true;
        default:return false;
    }
}

#include "ACEAutoQuestTower.inl"

void FSequence::Advance()
{
    ++Cursor;
    Pending=NextUse=0;Confirmed=false;SourceGuid=TargetGuid=Before=0;
    CombineBusy=false;BusyRetries=0;
    Destination={};Objective={};Gate=0;UsedGate=0;Lever=nullptr;
    HivePortal=0;
}


}

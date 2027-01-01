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
    if(Destination.SpawnNPC)RetriedSpawn=false;
    ++Cursor;
    ResetStep();
}

bool FSequence::RetrySpawnVisit()
{
    // Only replay a conversation the plan explicitly links to this spawn.
    // Never repeat a hand-in, a purchase, a Warden briefing or a reward.
    if(RetriedSpawn||!Destination.SpawnNPC||!Current()||Current()->Kind!=ETask::Collect||
        Current()->Output!=Destination.Item||!Steps.IsValidIndex(Cursor-1)||Pending)return false;
    const auto& Visit=Steps[Cursor-1];
    if(Visit.Kind!=ETask::Visit||Visit.Target!=Destination.SpawnNPC||Visit.Source||Visit.Output||Visit.Contact)return false;
    RetriedSpawn=true;
    --Cursor;
    ResetStep();
    return true;
}

void FSequence::ResetStep()
{
    SpawnSince=0;
    Pending=NextUse=0;Confirmed=false;SourceGuid=TargetGuid=Before=0;
    CombineBusy=false;BusyRetries=0;
    Destination={};Objective={};Gate=0;UsedGate=0;Lever=nullptr;
    HivePortal=0;
}


}

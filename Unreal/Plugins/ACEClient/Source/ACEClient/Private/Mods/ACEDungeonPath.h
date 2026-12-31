#pragma once
#include "CoreMinimal.h"
class UACEDatSubsystem;

namespace ACEDungeonPath
{
    // Coordinates are in AC metres local to a single dungeon landblock.
    // Returns ordered floor points, excluding the player's starting sample.
    bool Find(UACEDatSubsystem* Dat,uint32 Start,FVector From,uint32 Goal,FVector2D To,TArray<FVector>& Path,bool AllowDescent=false);
    bool JumpEdge(uint32 Cell,FVector From,FVector To);
    bool Approach(UACEDatSubsystem* Dat,uint32 Cell,FVector From,FVector2D To,TOptional<double> TargetZ,TArray<FVector>& Path,
        bool Overland=false,bool* Loading=nullptr,TOptional<FVector2D> Objective={},uint32 TargetCell=0);
}

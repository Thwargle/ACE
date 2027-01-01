#pragma once
#include "CoreMinimal.h"
class UACEDatSubsystem;
class UACEClientSubsystem;

namespace ACEDungeonPath
{
    // Live outdoor contact volumes, in metres relative to the walk grid's
    // landblock. Keep the destination portal passable only on its own leg.
    struct FPortalObstacle
    {
        int32 Guid;
        FVector Base;
        double Clearance, Height;
        bool Blocks(FVector From,FVector To) const;
    };
    struct FPortals
    {
        TArray<FPortalObstacle> Obstacles;
        int32 Destination=0;
        bool Blocks(FVector From,FVector To) const;
    };

    // Coordinates are in AC metres local to a single dungeon landblock.
    // Returns ordered floor points, excluding the player's starting sample.
    bool Find(UACEDatSubsystem* Dat,uint32 Start,FVector From,uint32 Goal,FVector2D To,TArray<FVector>& Path,bool AllowDescent=false,TOptional<double> ContactZ={});
    bool JumpEdge(uint32 Cell,FVector From,FVector To);
    double ApproachRadius(TConstArrayView<FVector> Gallery);
    struct FJumpInput { double Charge,Forward; };
    TOptional<FJumpInput> PlanJump(const UACEClientSubsystem& Client,FVector Position,FVector Takeoff,FVector Landing);
    bool Approach(UACEDatSubsystem* Dat,uint32 Cell,FVector From,FVector2D To,TOptional<double> TargetZ,TArray<FVector>& Path,
        bool Overland=false,bool* Loading=nullptr,TOptional<FVector2D> Objective={},uint32 TargetCell=0,const FPortals& Portals={},bool Talk=false);
}

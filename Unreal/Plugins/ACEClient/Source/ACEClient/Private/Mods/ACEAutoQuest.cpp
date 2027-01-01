#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEWaypointAtlas.h"
#include "ACEOpcodes.h"
#include "Internationalization/Regex.h"

namespace ACEAutoQuest
{
FVector2D Map(uint32 Block,double X,double Y)
{
    return { (Block>>8)*.8+X/240.-101.95,(Block&255)*.8+Y/240.-101.95 };
}

EGateState GateState(const FGateStep& Step,const TMap<int32,FACEWorldObject>& World)
{
    const auto* Door=World.Find(Step.GateId);
    if(!Door)return EGateState::Missing;
    if(!Door->IsDoor()||Door->WeenieClassId!=Step.GateClass||
        (uint32(Door->Position.CellId)>>16)!=(Step.Cell>>16))return EGateState::Mismatch;
    return Door->IsEthereal()?EGateState::Open:EGateState::Closed;
}

bool CanUseControl(const FGateStep& Step,const FACEWorldObject& Source,EGateState State)
{
    // In a dungeon Coldeve can stream the lever and its remote door in
    // different rooms. Only a separate, authored switch may be used unseen.
    if(Step.Pressure||!Step.GateId||!Step.SwitchId||uint32(Source.Guid)!=Step.SwitchId||
        Source.WeenieClassId!=Step.SwitchClass||uint32(Source.Position.CellId)!=Step.Cell||
        FVector2D::Distance(FVector2D(Source.Position.Location),Step.Point)>1.||
        !Source.IsSelectableWorldObject())return false;
    return State==EGateState::Closed||(State==EGateState::Missing&&
        !Step.KeyClass&&Step.SwitchId!=Step.GateId&&!Source.IsDoor());
}

// ACE.Common StringExtensions.Pluralize, including the "us" exception.
FString FTarget::Plural() const
{
    if(Name.EndsWith(TEXT("th")))return Name;
    if(!Name.EndsWith(TEXT("us"))&&(Name.EndsWith(TEXT("ch"))||Name.EndsWith(TEXT("s"))||
        Name.EndsWith(TEXT("sh"))||Name.EndsWith(TEXT("x"))||Name.EndsWith(TEXT("z"))))return Name+TEXT("es");
    return Name+TEXT("s");
}

const FCollectionSite* CollectionSite(uint32 Item,uint32 Camp)
{
    for(const auto& Site:CollectionSites())if(Site.Item==Item&&(!Camp||Site.Portal==Camp))return &Site;
    return nullptr;
}

// Recompute from the actual arrival cell, including when starting midway.
// A portal can itself be the objective of a preceding dungeon leg.
const FCollectionSite* CollectionLeg(const FCollectionSite* Goal,uint32 Cell,const FCollectionSite*& Next)
{
    Next=nullptr;
    for(int32 Depth=0;Goal&&Goal->Portal&&!Goal->Contains(Cell);++Depth)
    {
        const auto* Approach=CollectionSite(Goal->Portal);
        if(!Approach)break;
        if(Depth>=CollectionSites().Num())return nullptr;
        Next=Goal;
        Goal=Approach;
    }
    return Goal;
}

FChoice AcquisitionChoice(int32 Index,int32 Offer)
{
    const auto& All=Catalog();
    if(!All.IsValidIndex(Index)||!All[Index].Offers.IsValidIndex(Offer))return {Index,Offer};
    const auto& Q=All[Index];
    const auto& Selected=Q.Offers[Offer];
    const uint32 Input=Selected.Alternative;
    if(Input)for(int32 I=0;I<All.Num();++I)if(All[I].NPC==Q.NPC)
    {
        const int32 J=All[I].Offers.IndexOfByPredicate([&](const FOffer& Candidate)
            {return Candidate.WCID==Input&&Selected.Result==Candidate.Result;});
        if(J!=INDEX_NONE)return {I,J};
    }
    return {Index,Offer};
}

int32 FQuest::Preparation(int32 Offer) const
{
    if((!HubCell&&!SourceNPC)||!Offers.IsValidIndex(Offer))return INDEX_NONE;
    return Catalog().IndexOfByPredicate([&](const FQuest& Candidate)
    {
        return !Candidate.HubCell&&!Candidate.SourceNPC&&(!SourceNPC||Candidate.NPC==SourceNPC)&&
            (!Candidate.MaxLevel||Candidate.MaxLevel>=MinLevel)&&
            (Candidate.Offers.Num()==1||(SourceNPC&&Candidate.KillReward))&&
            Candidate.ProducedItem()==Offers[Offer].WCID;
    });
}

FString FQuest::PickupFlag() const
{
    if(Offers.IsEmpty())return {};
    return ComponentFlag(Offers[0].WCID);
}

void FHuntDefense::ObservePosition(double Now,FVector2D Here,double LastAttack,uint32 CloseAttacker)
{
    // Evading while passing a pack should not interrupt a search. When
    // stopped, respond to a fresh attack by the confirmed nearby attacker.
    if(!StationarySince||FVector2D::Distance(LastPosition,Here)*240.>=1.5)
    {
        LastPosition=Here;
        StationarySince=Now;
    }
    if(!Target&&CloseAttacker&&Now-StationarySince>=2.&&LastAttack>StationarySince&&Now-LastAttack<=2.)
    {
        Target=CloseAttacker;
        Until=Now+5.;
        StationarySince=Now;
    }
}

void FHuntDefense::Update(double Now,int32 HP,int32 MaxHP,int32 CloseCount,uint32 CloseAttacker,
    TOptional<int32> BlockSerial,uint32 Blocker)
{
    if(Now>=Until)Target=0;
    if(BlockSerial)
    {
        // UCM increments this serial after five seconds of failed movement.
        if(LastBlock&&LastBlock!=BlockSerial&&Blocker){Target=Blocker;Until=Now+5.;}
        LastBlock=BlockSerial;
    }
    // CurrentAttacker and the combat timer also change on an evade. Require
    // health loss, and ignore health changes from a different maximum.
    if(MaxHP!=MaxHealth||HP>=MaxHP)Hits.Reset();
    const int32 Lost=Health-HP;
    Health=HP;
    const bool Comparable=MaxHP>0&&MaxHP==MaxHealth;
    MaxHealth=MaxHP;
    if(!Comparable||Lost<=0||!CloseAttacker)return;
    Hits.RemoveAll([Now](const FHit& Hit){return Now-Hit.Time>4.;});
    Hits.Add({Now,Lost});
    int32 Damage=0;
    for(const auto& Hit:Hits)Damage+=Hit.Amount;
    if(HP<=.65*MaxHP||Damage>=(CloseCount>=3?.05:.12)*MaxHP)
    {
        Target=CloseAttacker;
        Until=Now+5.;
    }
}

void FRareLoot::Observe(const FString& Player,const FString& Text,double Now)
{
    // ACE sends this system message to *everyone* nearby. Only the exact
    // local player's discovery arms a wait. Appraisal still proves ownership.
    FString Name=Player;
    while(Name.RemoveFromStart(TEXT("+"))){}
    const FString Prefix=Name+TEXT(" has discovered the ");
    if(Name.IsEmpty()||!Text.StartsWith(Prefix)||!Text.EndsWith(TEXT("!"))||Text.Len()<=Prefix.Len()+1)return;
    Announced.Add(Text.Mid(Prefix.Len(),Text.Len()-Prefix.Len()-1));
    if(!Deadline)Deadline=Now+45.;
}

bool FRareLoot::Decide(const FJsonObject& Snapshot,double Now,TSharedPtr<FJsonObject>& Intent,FString& Status)
{
    auto Request=[&](const TCHAR* Message,const TCHAR* Action=nullptr,uint32 Id=0)
    {
        Status=Message;
        Intent=MakeShared<FJsonObject>();
        Intent->SetStringField(TEXT("status"),Status);
        if(Action)Intent->SetStringField(TEXT("action"),Action);
        if(Id)Intent->SetNumberField(TEXT("item"),Id);
        return true;
    };
    auto Num=[](const FJsonObject& Row,const TCHAR* Key)
    {
        uint32 Value=0;Row.TryGetNumberField(Key,Value);return Value;
    };
    auto Flag=[](const FJsonObject& Row,const TCHAR* Key)
    {
        bool Value=false;Row.TryGetBoolField(Key,Value);return Value;
    };
    const uint32 Open=Num(Snapshot,TEXT("container"));
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    if(!Corpse&&Snapshot.TryGetArrayField(TEXT("corpses"),Rows))
    {
        uint32 Inspect=0;
        for(const auto& Value:*Rows)
        {
            const auto& Row=*Value->AsObject();
            const uint32 Id=Num(Row,TEXT("id"));
            if(!Id||Collected.Contains(Id)||Flag(Row,TEXT("looted")))continue;
            if(Flag(Row,TEXT("identified")))
            {
                if(!Flag(Row,TEXT("own_kill")))continue;
                if(!Flag(Row,TEXT("rare")))
                {
                    if(Num(Row,TEXT("observed_age"))<=3u)CheckUntil=0;
                    continue;
                }
                Corpse=Id;RetryAt=0;CheckUntil=0;
                if(!Deadline)Deadline=Now+45.;
                break;
            }
            // Corpse creation follows death. Do not appraise every corpse
            // along the route, or interpret a failed ID as an owned rare.
            if(!Inspect&&(Now<CheckUntil||Deadline)&&Num(Row,TEXT("distance"))<=(Deadline?100u:48u)&&
                Num(Row,TEXT("observed_age"))<=(Deadline?45u:6u))Inspect=Id;
        }
        if(!Corpse&&Inspect&&Now>=RetryAt&&(!Deadline||Now<Deadline))
        {
            RetryAt=Now+1.;
            return Request(TEXT("Checking kill for a rare"),TEXT("identify"),Inspect);
        }
    }
    if(!Corpse&&!Deadline)
    {
        if(Now<CheckUntil)return Request(TEXT("Checking for a rare drop"));
        return true;
    }

    // A merged stack loses the source GUID. Require the owned quantity to
    // increase as well as the source to leave the corpse in that case.
    auto Owned=[&](uint32 WCID,bool& Exact)
    {
        const TArray<TSharedPtr<FJsonValue>>* Pack=nullptr;
        int32 Count=0;
        if(Snapshot.TryGetArrayField(TEXT("inventory"),Pack))for(const auto& V:*Pack)
        {
            const auto& Row=*V->AsObject();
            if(Num(Row,TEXT("wcid"))!=WCID)continue;
            Count+=FMath::Max(1u,Num(Row,TEXT("count")));
            if(Item&&Num(Row,TEXT("id"))==Item)Exact=true;
        }
        return Count;
    };
    const bool Ready=Corpse&&Open==Corpse&&Flag(Snapshot,TEXT("container_is_corpse"))&&
        Flag(Snapshot,TEXT("contents_ready"))&&Snapshot.TryGetArrayField(TEXT("contents"),Rows);
    if(Item)
    {
        bool Exact=false;
        const int32 Count=Owned(ClassId,Exact);
        const bool Present=Ready&&Rows->ContainsByPredicate([&](const auto& V){return Num(*V->AsObject(),TEXT("id"))==Item;});
        if(Exact||(!Present&&Count>=Expected))
        {
            Collected.Add(Corpse);
            const uint32 Previous=Corpse;
            Corpse=Item=ClassId=0;RetryAt=0;Expected=0;
            if(!Announced.IsEmpty())Announced.RemoveAt(0);
            Deadline=Announced.IsEmpty()?0.:Now+45.;
            // Aun Ralirea can still have a Clay Figurine on this corpse.
            // Do not mark all of its contents looted on a rare receipt.
            return Request(TEXT("Rare received in inventory"),Open==Previous?TEXT("close_corpse"):nullptr);
        }
    }
    if(Now>=Deadline)
    {
        Status=TEXT("Rare pickup not confirmed. Check the corpse and pack space before restarting.");
        return false;
    }
    if(!Corpse)return Request(TEXT("Waiting for your rare corpse"));
    if(Open!=Corpse)
    {
        if(Open&&!Flag(Snapshot,TEXT("container_is_corpse")))return Request(TEXT("Close the open container to collect the rare"));
        if(Now<RetryAt)return Request(TEXT("Waiting for rare corpse"));
        RetryAt=Now+2.;
        return Request(TEXT("Opening your rare corpse"),TEXT("open_corpse"),Corpse);
    }
    if(!Ready)return Request(TEXT("Waiting for rare contents"));
    for(const auto& V:*Rows)
    {
        const auto& Row=*V->AsObject();
        const uint32 Id=Num(Row,TEXT("id")),WCID=Num(Row,TEXT("wcid"));
        if(!Id||!WCID)continue;
        if(Item)
        {
            if(Id!=Item||WCID!=ClassId||Now<RetryAt)continue;
        }
        else
        {
            // Corpse.TryGenerateRare stamps this public icon underlay on
            // every tier. The server's exact discovery name covers custom DATs.
            const uint32 Underlay=Num(Row,TEXT("icon_underlay"));
            FString Name;Row.TryGetStringField(TEXT("name"),Name);
            if(Underlay!=0x06005b0c&&Underlay!=0x5b0c&&!Announced.Contains(Name))continue;
            bool Exact=false;
            Expected=Owned(WCID,Exact)+FMath::Max(1u,Num(Row,TEXT("count")));
            Item=Id;ClassId=WCID;
        }
        RetryAt=Now+2.;
        return Request(TEXT("Picking up rare"),TEXT("loot"),Item);
    }
    return Request(Item?TEXT("Confirming rare in inventory"):TEXT("Waiting for the rare item"));
}

void FRun::Change(EPhase Next,double Now)
{
    if(Next!=Phase)
    {
        Defense={};ResetSearch();
        SightId=SightRoom=0;DeferredSightings.Reset();
    }
    Phase=Next;WaitingAtSpawn=0;Sent=0;Attempts=0;WaitingForPortal=false;Speaker=0;PortalWCID=0;
    Portals.Detour.Reset();Portals.RetryAt=0;Portals.PendingCorpse=0;Portals.Grid.Destination=0;
    LootCorpse=0;LootUntil=0;LootCreatureName.Reset();
    ClosestDistance=MAX_dbl;WalkedSinceProgress=0;
    Walk.Reset();Plan.Reset();Best=MAX_dbl;LastProgress=Now;++Revision;
    Travel={};PortalCell=0;Gallery.Reset();ApproachPlanned=false;Overland=false;RetryPath=0;ExistingGateways.Reset();
    WaitingForGateway=false;TravelStarted=0;Recovering=false;
}

const FSearchRoute& FRun::SearchRoute() const
{
    if(SearchTarget)if(const auto* Route=ObjectiveSearch(SearchTarget))return *Route;
    return Catalog()[Index];
}

void FRun::ResetSearch()
{
    Patrolling=Transferring=SurveyProgress=false;
    SearchArea=BlockedPoints=SearchObject=0;SearchTarget=0;
    LastAreaCheck.Reset();
    Surveyed.Reset();
    Searched.Reset();
}

void FRun::EnterPatrol(FVector2D Here,double Now)
{
    SearchPosition=Here;
    if(Patrolling||Phase!=EPhase::Hunt||!Catalog().IsValidIndex(Index))return;
    const auto& Q=SearchRoute();
    // Do not rejoin the previous circuit on the way to the next one.
    // Avoid scanning widespread target populations every decision tick.
    if(LastAreaCheck&&FVector2D::DistSquared(*LastAreaCheck,Here)<.01)return;
    LastAreaCheck=Here;
    const auto& Regions=ACEWaypointAtlas::MapRegions();
    const int32 Region=ACEWaypointAtlas::RegionAt(Here,Regions);
    int32 NearestIndex=INDEX_NONE,NearestArea=0;
    double NearestSquared=.8*.8; // one landblock
    for(int32 Area=0;Area<=Q.AdditionalPatrols.Num();++Area)
    {
        if(Transferring&&Area!=SearchArea)continue;
        const auto Points=Q.Area(Area);
        for(int32 I=0;I<Points.Num();++I)
        {
            const double D=FVector2D::DistSquared(Here,Points[I]);
            if(D<=NearestSquared&&ACEWaypointAtlas::RegionAt(Points[I],Regions)==Region)
            {NearestSquared=D;NearestIndex=I;NearestArea=Area;}
        }
    }
    if(NearestIndex==INDEX_NONE)return;
    Patrolling=true;Transferring=false;SearchArea=NearestArea;Patrol=NearestIndex;
    Change(Phase,Now);
}

bool FRun::NextArea(double Now)
{
    const auto& Q=SearchRoute();
    if(Q.AdditionalPatrols.IsEmpty())return false;
    Surveyed.Add(SearchArea);
    if(Surveyed.Num()>Q.AdditionalPatrols.Num())
    {
        // Do not cycle again when every remaining destination is unreachable.
        if(!SurveyProgress)return false;
        SurveyProgress=false;
        Surveyed.Reset();
    }
    // Exhaust the accessible landmass before attempting a route elsewhere.
    const auto& Regions=ACEWaypointAtlas::MapRegions();
    const int32 Region=ACEWaypointAtlas::RegionAt(SearchPosition,Regions);
    int32 Next=INDEX_NONE,Point=0;
    double NearestSquared=MAX_dbl;
    bool Local=false;
    for(int32 Area=0;Area<=Q.AdditionalPatrols.Num();++Area)
    {
        if(Area==SearchArea||Surveyed.Contains(Area))continue;
        const auto Stops=Q.Area(Area);
        const bool Nearby=ACEWaypointAtlas::RegionAt(Stops[0],Regions)==Region;
        if(Local&&!Nearby)continue;
        for(int32 I=0;I<Stops.Num();++I)
        {
            const double D=FVector2D::DistSquared(SearchPosition,Stops[I]);
            if((Nearby&&!Local)||D<NearestSquared){Local=Nearby;NearestSquared=D;Next=Area;Point=I;}
        }
    }
    if(Next==INDEX_NONE)return false;
    SearchArea=Next;Patrol=Point;Searched.Reset();LastAreaCheck.Reset();BlockedPoints=0;
    Patrolling=Local;Transferring=!Local;
    Change(Phase,Now);
    return true;
}

bool FRun::SearchLoop(FVector2D Here,FVector2D Goal)
{
    // Keep objective progress independent of each partial terrain path.
    // Waiting for a buff, a fight, or the next mesh adds no walking distance.
    const double Remaining=FVector2D::Distance(Here,Goal)*240.;
    if(Remaining<ClosestDistance-3.)
    {
        ClosestDistance=Remaining;
        LastWalkPosition=ClosestPosition=Here;
        WalkedSinceProgress=0;
        return false;
    }
    const double Step=FVector2D::Distance(LastWalkPosition,Here)*240.;
    if(Step>=.5){WalkedSinceProgress+=Step;LastWalkPosition=Here;}
    // Allow a detour around a cliff. Defer the objective if we walked a
    // full local segment back to the same spot. A continuous pass around a
    // ridge can take nearly two blocks before it gains on the objective.
    return (WalkedSinceProgress>=72.&&FVector2D::Distance(ClosestPosition,Here)*240.<8.)||
        WalkedSinceProgress>=384.;
}

bool FRun::WaypointStalled(const FJsonObject* Intent,double Now)
{
    // Only count active movement toward this exact waypoint. Combat, loot,
    // buffs, recovery moves and portal detours can all interrupt a walk.
    FString Action;
    double Cell,X,Y;
    if((NetworkCell&&Gallery.IsEmpty())||!Walk||!Intent||Plan.IsEmpty()||Sent||JumpAt||
        !Intent->TryGetStringField(TEXT("action"),Action)||Action!=TEXT("move")||
        !Intent->TryGetNumberField(TEXT("cell"),Cell)||!Intent->TryGetNumberField(TEXT("x"),X)||
        !Intent->TryGetNumberField(TEXT("y"),Y)||!Walk->Equals(Map(uint32(Cell)>>16,X,Y),.0001))
    {
        LastWalkAttempt=0;
        return false;
    }
    // Oscillating across the face of a tree is movement, but never a new
    // best approach. A new leg or a genuine advance restarts the clock.
    const double Distance=FVector2D::Distance(SearchPosition,*Walk)*240.;
    if(WalkRevision!=Revision||Distance<BestWalkDistance-.35)
    {
        WalkRevision=Revision;
        BestWalkDistance=Distance;
        StalledSeconds=0;
    }
    else if(LastWalkAttempt>0&&Now-LastWalkAttempt<=1.)StalledSeconds+=Now-LastWalkAttempt;
    LastWalkAttempt=Now;
    return StalledSeconds>=(ApproachPlanned||NetworkCell?2.5:5.);
}

bool FRun::RecoverLanding(const FACEPosition& Player,double Now)
{
    if(!NetworkCell||uint16(Player.CellId)<256||(uint32(NetworkCell)>>16)!=(uint32(Player.CellId)>>16)||
       Gallery.Num()<2||!Gallery[1].Equals(Landing,.01)||!JumpAt)return false;
    const auto& Start=Gallery[0];
    const auto& At=Player.Location;
    // A short drop can leave the collision cylinder caught on the lip.
    const bool OnLip=Start.Z>Landing.Z&&ACEDungeonPath::JumpEdge(Player.CellId,Start,Landing)&&
        FVector::Dist2D(At,Start)<=.8&&FMath::Abs(At.Z-Start.Z)<=.35;
    // Landing momentum can carry the player past a flat gap. Only replan
    // on the far side, close to the intended floor and line of travel.
    const FVector2D Forward=FVector2D(Landing-Start).GetSafeNormal();
    const FVector2D Extra(At-Landing);
    const bool Across=FMath::Abs(At.Z-Landing.Z)<=.35&&Extra.Size()<=5.&&
        (Forward|Extra)>0&&FMath::Abs(Forward^Extra)<=1.;
    if(!OnLip&&!Across)return false;
    JumpAt=0;
    // Throw out the old route. Find must prove a fresh walkable path
    // from this actual room before movement can resume.
    return RetryWalk(Player,Now);
}

bool FRun::RetryWalk(const FACEPosition& Player,double Now)
{
    // A jump can start from a standing position without a preceding walk.
    if((!Walk&&(!NetworkCell||Gallery.IsEmpty()))||Plan.IsEmpty()||WaitingForPortal||WaitingForGateway||Sent||JumpAt||Sequence.Pending)return false;
    if(uint16(Player.CellId)>=256&&!Gallery.IsEmpty())
    {
        // A stale stair or doorway sample is not a failed portal. Start the
        // approach again at the live floor without replaying interactions.
        const uint32 Block=uint32(Player.CellId)>>16;
        if(RetryBlock!=Block||FVector::Distance(RetryPosition,Player.Location)>4.)
        {
            InteriorRetries=0;RetryBlock=Block;RetryPosition=Player.Location;
        }
        if(InteriorRetries>=2)return false;
        ++InteriorRetries;
        if(NetworkCell)Plan.Reset(); // Rebuild the dungeon gallery in Find.
        Gallery.Reset();Walk.Reset();ApproachPlanned=false;
        // A combat or inventory event can wake UCM before NextDecision.
        // Keep the pause on the route itself through those early wakes.
        RetryPath=NetworkCell?Now+(InteriorRetries==1?1.:3.):0.;
        LastWalkAttempt=StalledSeconds=0;Best=MAX_dbl;++Revision;
        return true;
    }
    if(NetworkCell||uint16(Player.CellId)<1||uint16(Player.CellId)>64||
       (uint32(Player.CellId)>>16)!=Portals.Block)return false;
    const auto Delta=(*Walk-Map(Portals.Block,Player.Location.X,Player.Location.Y))*240.;
    if(Delta.Size()<.45||!Portals.NoteContact(Player.Location+FVector(Delta.GetSafeNormal()*1.25,0),Now))return false;
    // Retain the current leg, exact target, and any pending quest state.
    // Recompute only the way around this contact before trying a fallback.
    Gallery.Reset();Walk.Reset();ApproachPlanned=false;RetryPath=0;
    LastWalkAttempt=StalledSeconds=0;Best=MAX_dbl;++Revision;
    return true;
}

FCollectionSite::FStop FRun::SpawnStop() const
{
    if(!SightId||!SightRoom)return Sequence.Destination.Stop(Patrol);
    const FVector2D Local=(SightPoint-Map(SightRoom>>16,0.,0.))*240.;
    return {SightRoom,FVector(Local,SightZ)};
}

FRun::ESpawnAction FRun::CheckSpawn(double Now,bool Occupied)
{
    // Only called at a search stop. Walking upstairs and combat can take
    // longer than the normal pickup timeout. Keep one clock across stops.
    LastProgress=Now;
    if(!Sequence.SpawnSince)Sequence.SpawnSince=Now;
    if(!WaitingAtSpawn)WaitingAtSpawn=Now;
    // A cast or inventory receipt postpones departure, but must not
    // restart the dwell clock every time the player defends the stairs.
    if(Occupied)return ESpawnAction::Wait;
    if(!SightId&&Now-Sequence.SpawnSince>=180.)
    {
        if(!Sequence.RetrySpawnVisit())return ESpawnAction::Expired;
        Patrol=0;
        SightId=SightRoom=0;
        DeferredSightings.Reset();
        Change(EPhase::Hunt,Now);
        return ESpawnAction::Revisit;
    }
    if(Now-WaitingAtSpawn<12.)return ESpawnAction::Wait;
    if(SightId)
    {
        // The object remains obscured at its reported position.
        DeferredSightings.Add(SightId,Now+30.);
        SightId=SightRoom=0;
    }
    else if(Sequence.Destination.Circuit.IsEmpty())return ESpawnAction::Wait;
    Patrol=(Patrol+1)%(Sequence.Destination.Circuit.Num()+1);
    Change(EPhase::Hunt,Now);
    return ESpawnAction::Move;
}

TSharedPtr<FJsonObject> FRun::FocusSpawnLoot(FJsonObject& Snapshot) const
{
    // Rare handling has already seen the whole snapshot. A guard can die
    // before we see it, so have its authored name ready for the first corpse.
    const TArray<TSharedPtr<FJsonValue>>* Corpses=nullptr;
    if(!Snapshot.TryGetArrayField(TEXT("corpses"),Corpses)||Corpses->IsEmpty())return {};
    const FString Name=LootCreatureName.IsEmpty()?FString(Sequence.Destination.Entrance):LootCreatureName;
    const FString Corpse=TEXT("Corpse of ")+Name;
    TArray<TSharedPtr<FJsonValue>> Matches;
    TSharedPtr<FJsonObject> Nearest;
    for(const auto& Value:*Corpses)
    {
        const auto Body=Value->AsObject();
        FString Label;
        bool Rare=false,Looted=false,Owned=false;
        if(!Body||!Body->TryGetStringField(TEXT("name"),Label))continue;
        if(Label!=Corpse&&Label!=Name)
        {
            if(Body->TryGetBoolField(TEXT("rare"),Rare)&&Rare)Matches.Add(Value);
            continue;
        }
        Matches.Add(Value); // UCM still enforces ownership and loot permissions.
        if(Nearest||(Body->TryGetBoolField(TEXT("looted"),Looted)&&Looted)||
            (Body->TryGetBoolField(TEXT("own_kill"),Owned)&&!Owned))continue;
        Nearest=Body;
    }
    Snapshot.SetArrayField(TEXT("corpses"),MoveTemp(Matches));
    return Nearest;
}

void FRun::Track(uint32 Id,FVector2D At,double Now,uint32 Room,double Z)
{
    if(SightId==Id&&SightRoom==Room&&(!Id||(FVector2D::Distance(At,SightPoint)*240.<6.&&
        (!Room||FMath::Abs(Z-SightZ)<1.5))))return;
    SightId=Id;SightPoint=At;SightRoom=Room;SightZ=Z;
    Change(Phase,Now);
}

bool FRun::NextPatrolPoint(bool Blocked,double Now)
{
    if(!Patrolling||Phase!=EPhase::Hunt||!Catalog().IsValidIndex(Index))return false;
    if(SightId)
    {
        // An unreachable monster does not consume the interrupted waypoint.
        // A clear shot is still allowed during the approach cooldown.
        DeferredSightings.Add(SightId,Now+30.);
        Track(0,FVector2D::ZeroVector,Now);
        return true;
    }
    const auto& Q=SearchRoute();
    const auto Points=Q.Area(SearchArea);
    if(Points.IsEmpty())return false;
    if(Blocked)
    {
        if(++BlockedPoints>=Points.Num())return NextArea(Now);
    }
    else {BlockedPoints=0;SurveyProgress=true;}
    Searched.Add(Patrol);
    if(Searched.Num()==Points.Num())
    {
        if(!Q.AdditionalPatrols.IsEmpty())return NextArea(Now);
        Searched.Reset();
    }
    // Keep the authored loop on normal arrivals. If terrain blocks a leg,
    // look for the nearest remaining area rather than skipping across the map.
    int32 Next=(Patrol+1)%Points.Num();
    if(Blocked||Searched.Contains(Next))
    {
        double Nearest=MAX_dbl;
        for(int I=0;I<Points.Num();++I)
        {
            if(I==Patrol||Searched.Contains(I))continue;
            const double D=FVector2D::DistSquared(SearchPosition,Points[I]);
            if(D<Nearest){Nearest=D;Next=I;}
        }
    }
    Patrol=Next;
    Change(Phase,Now);
    return true;
}

bool FRun::RecoverBlockedRoute()
{
    // Do not retry an unreachable search point forever. No kill credit
    // is awarded for bypassing it. Interactions never take this branch.
    if(Patrolling&&Overland&&!Plan.IsEmpty()&&!Plan[0].TravelExit&&!Sent)
        return NextPatrolPoint(true,FPlatformTime::Seconds());
    // The retry is for a blocked walk to an entrance, never for combat,
    // an NPC, an already issued teleport or an irreversible handoff.
    if(Plan.IsEmpty()||!Plan[0].TravelExit||Sent||WaitingForPortal||WaitingForGateway||
        Travel.Kind!=ETravel::None||Avoid.Num()>=6)return false;
    Avoid.Add(Plan[0].Coordinates.ToString());
    Change(Phase,FPlatformTime::Seconds());
    Recovering=true;
    return true;
}

TSharedPtr<FJsonObject> Point(FVector2D Position,double Height)
{
    const FVector2D Meters=(Position+FVector2D(101.95,101.95))*240.;
    const uint32 BX=FMath::FloorToInt(Meters.X/192.),BY=FMath::FloorToInt(Meters.Y/192.);
    const double X=Meters.X-BX*192.,Y=Meters.Y-BY*192.;
    auto O=MakeShared<FJsonObject>();
    O->SetNumberField(TEXT("cell"),(BX<<24)|(BY<<16)|(uint32(X/24)*8+uint32(Y/24)+1));
    O->SetNumberField(TEXT("x"),X);O->SetNumberField(TEXT("y"),Y);O->SetNumberField(TEXT("z"),Height);
    return O;
}

void Configure(const FQuest& Quest,const FRun& Run,FJsonObject& Profile,double Height,bool Engage)
{
    // Only replace fields on the per-decision copy. Never edit nested objects
    // shared with the user's saved settings, macro, route or loot profile.
    for(const TCHAR* Key:{TEXT("vt_meta"),TEXT("meta"),TEXT("ucm_commands"),TEXT("follow_id"),TEXT("follow_name"),
        TEXT("rules"),TEXT("states"),TEXT("initial_state"),TEXT("ignore_monsters"),TEXT("vt_route"),
        TEXT("vt_profiles"),TEXT("vt_loot")})Profile.RemoveField(Key);
    for(const TCHAR* Key:{TEXT("meta_enabled"),TEXT("reverse_route"),TEXT("nav_priority"),TEXT("auto_fellowship"),
        TEXT("vendor_restock"),TEXT("auto_craft"),TEXT("auto_craft_ammo"),TEXT("autostack"),TEXT("autocram"),
        TEXT("read_unknown_scrolls"),TEXT("fill_mana_stones"),TEXT("salvage_combine"),TEXT("loot_only_rare"),
        TEXT("random_helper_buffs"),TEXT("buff_others"),TEXT("follow_portals"),TEXT("follow_corners"),
        TEXT("ucm_command_only")})Profile.SetBoolField(Key,false);
    Profile.SetNumberField(TEXT("minimum_range"),0);
    Profile.SetNumberField(TEXT("mana_stone_loot_count"),0);
    Profile.SetBoolField(TEXT("navigation"),Run.Walk.IsSet());
    Profile.SetBoolField(TEXT("open_doors"),true);
    Profile.SetBoolField(TEXT("loop_route"),true);
    Profile.SetBoolField(TEXT("recovery"),true);
    Profile.SetNumberField(TEXT("vt_revision"),Run.Revision);
    TArray<TSharedPtr<FJsonValue>> Route,Loot,Monsters;
    if(Run.Walk)
    {
        const FVector2D At=Run.Walk.GetValue();
        auto Waypoint=Point(At,Run.Gallery.IsEmpty()?Height:Run.Gallery[0].Z);
        if(!Run.Gallery.IsEmpty())Profile.SetNumberField(TEXT("waypoint_radius"),Run.NetworkCell?ACEDungeonPath::ApproachRadius(Run.Gallery):.45);
        if(Run.NetworkCell)
        {
            // Dungeon coordinates are local to the landblock and can be negative.
            Waypoint->SetNumberField(TEXT("cell"),uint32(Run.NetworkCell));
            const uint32 Block=uint32(Run.NetworkCell)>>16;
            Waypoint->SetNumberField(TEXT("x"),(At.X+101.95)*240.-(Block>>8)*192.);
            Waypoint->SetNumberField(TEXT("y"),(At.Y+101.95)*240.-(Block&255)*192.);
        }
        Route.Add(MakeShared<FJsonValueObject>(Waypoint));
    }
    Profile.SetArrayField(TEXT("route"),Route);
    const bool Hunt=Run.Phase==EPhase::Hunt;
    const auto& Seq=Run.Sequence;
    const auto* Active=Seq.Current();
    const auto* Site=Active?&Seq.Destination:(Hunt&&Quest.Offers.IsValidIndex(Run.Offer)?CollectionSite(Quest.Offers[Run.Offer].WCID):nullptr);
    const bool Looting=Hunt&&((!Active&&Quest.TrophyHunt())||(Site&&Site->Creature&&(!Site->Portal||Site->Contains(Run.NetworkCell))));
    Profile.SetBoolField(TEXT("looting"),Looting);
    Profile.SetBoolField(TEXT("loot_priority"),Looting);
    Profile.RemoveField(TEXT("quest_loot_creature"));
    const bool Spawn=Looting&&Site&&Site->SpawnNPC;
    const FString CreatureName=Spawn&&Run.LootCreatureName.IsEmpty()?FString(Site->Entrance):Run.LootCreatureName;
    if(Looting&&Site&&Site->Creature&&!CreatureName.IsEmpty())
        Profile.SetStringField(TEXT("quest_loot_creature"),CreatureName);
    Profile.SetNumberField(TEXT("loot_range"),30);
    if(Looting)
    {
        auto Keep=[&](const FString& Name)
        {
            auto Rule=MakeShared<FJsonObject>();
            Rule->SetStringField(TEXT("action"),TEXT("keep"));
            Rule->SetStringField(TEXT("name"),Name);
            Rule->SetStringField(TEXT("name_mode"),TEXT("exact"));
            Loot.Add(MakeShared<FJsonValueObject>(Rule));
        };
        if(Active&&Tower::Tassel(Active->Output))
        {
            // All three can die in a single area spell, in any order.
            for(int32 I=Seq.Cursor;I<Seq.Steps.Num();++I)
                if(Tower::Tassel(Seq.Steps[I].Output))Keep(ComponentName(Seq.Steps[I].Output));
        }
        else Keep(Active?Seq.Objective.Item:Quest.Offers[Run.Offer].Item);
    }
    Profile.SetArrayField(TEXT("loot_rules"),Loot);
    TSet<FString> Names;
    auto Prioritize=[&](const FString& Name)
    {
        if(Names.Contains(Name))return;
        Names.Add(Name);
        auto Primary=MakeShared<FJsonObject>();
        Primary->SetStringField(TEXT("name"),Name);Primary->SetBoolField(TEXT("exact"),true);
        Primary->SetNumberField(TEXT("priority"),99);
        Monsters.Add(MakeShared<FJsonValueObject>(Primary));
    };
    if(Spawn)Prioritize(CreatureName);
    if(Hunt&&!Active)for(const auto& Target:Quest.Targets)Prioritize(Target.Name);
    auto Defense=MakeShared<FJsonObject>();
    Defense->SetBoolField(TEXT("default"),true);Defense->SetNumberField(TEXT("priority"),1);
    Monsters.Add(MakeShared<FJsonValueObject>(Defense));
    Profile.SetArrayField(TEXT("monsters"),Monsters);
    FString Mode;
    bool Manual=false;
    const bool Fixed=Profile.TryGetBoolField(TEXT("manual_combat"),Manual)&&Manual&&
        Profile.TryGetStringField(TEXT("combat"),Mode)&&
        (Mode==TEXT("magic")||Mode==TEXT("melee")||Mode==TEXT("missile"));
    if(!Engage||!Fixed)Profile.SetStringField(TEXT("combat"),Engage?TEXT("auto"):TEXT("off"));
    Profile.SetBoolField(TEXT("approach"),true);
    Profile.SetNumberField(TEXT("radius"),Hunt?30:6);
    Profile.SetNumberField(TEXT("approach_range"),Hunt?45:6);
}

static bool CloseThreat(const TSharedPtr<FJsonValue>& Value,uint32& Id,double& Range)
{
    const TSharedPtr<FJsonObject>* Row=nullptr;
    double Health=1.;
    bool Visible=true;
    return Value&&Value->TryGetObject(Row)&&(*Row)->TryGetNumberField(TEXT("id"),Id)&&Id&&
        (*Row)->TryGetNumberField(TEXT("distance"),Range)&&Range<=6.&&
        (!(*Row)->TryGetBoolField(TEXT("line_of_sight"),Visible)||Visible)&&
        (!(*Row)->TryGetNumberField(TEXT("health_fraction"),Health)||Health>0.);
}

static void FocusDefense(const FQuest& Quest,const FRun& Run,FJsonObject& Snapshot,FJsonObject& Profile,
    TSharedPtr<FJsonValue> Target,bool Approach)
{
    Configure(Quest,Run,Profile,0.,true);
    for(const TCHAR* Key:{TEXT("navigation"),TEXT("open_doors"),TEXT("looting"),TEXT("loot_priority")})
        Profile.SetBoolField(Key,false);
    Profile.SetBoolField(TEXT("approach"),Approach);
    Profile.SetArrayField(TEXT("route"),{});
    Profile.SetNumberField(TEXT("radius"),6.);
    Profile.SetNumberField(TEXT("approach_range"),6.);
    Snapshot.SetArrayField(TEXT("targets"),{Target});
}

bool FRun::DefendLoot(const FQuest& Quest,FJsonObject& Snapshot,FJsonObject& Profile,
    uint32 Attacker,double AttackAge,double Now)
{
    // Interrupt only the walk to a closed corpse. Leave an open container,
    // a pending transfer and the rare item's inventory receipt alone.
    uint32 Open=0;
    Snapshot.TryGetNumberField(TEXT("container"),Open);
    if(Open||Now>=LootUntil)LootCorpse=0;
    const uint32 Wanted=Rares.Corpse?Rares.Corpse:LootCorpse;
    if(!Wanted||Open||Rares.Item)return false;
    // UCM can still be waiting on a local cancellation after despawn.
    // Keep the request ID until the next open, step or pending deadline.
    if(Wanted==LootCorpse)Snapshot.SetNumberField(TEXT("quest_loot_resume"),Wanted);
    const TArray<TSharedPtr<FJsonValue>>* Rows=nullptr;
    const TSharedPtr<FJsonObject>* Body=nullptr;
    if(Snapshot.TryGetArrayField(TEXT("corpses"),Rows))for(const auto& Value:*Rows)
    {
        const TSharedPtr<FJsonObject>* Row=nullptr;
        uint32 Id=0;bool Looted=false;
        if(Value&&Value->TryGetObject(Row)&&(*Row)->TryGetNumberField(TEXT("id"),Id)&&Id==Wanted&&
            !((*Row)->TryGetBoolField(TEXT("looted"),Looted)&&Looted)){Body=Row;break;}
    }
    if(!Body||!Snapshot.TryGetArrayField(TEXT("targets"),Rows)||Rows->IsEmpty())return false;

    auto Location=[](const FJsonObject& Row,FVector& Point)
    {
        uint32 Cell=0;
        if(!Row.TryGetNumberField(TEXT("cell"),Cell)||!Row.TryGetNumberField(TEXT("x"),Point.X)||
            !Row.TryGetNumberField(TEXT("y"),Point.Y)||!Row.TryGetNumberField(TEXT("z"),Point.Z))return false;
        Point.X+=(Cell>>24)*192.;Point.Y+=((Cell>>16)&255)*192.;
        return true;
    };
    const TSharedPtr<FJsonObject>* Player=nullptr;
    FVector From,To;
    const bool Path=Snapshot.TryGetObjectField(TEXT("position"),Player)&&Location(**Player,From)&&Location(**Body,To);
    TSharedPtr<FJsonValue> Blocker;
    double Nearest=MAX_dbl;
    for(const auto& Value:*Rows)
    {
        uint32 Id=0;double Range=0.;
        if(!CloseThreat(Value,Id,Range)||Range>=Nearest)continue;
        // Use the three-dimensional approach on stairs. A monster in the
        // room below, behind the player or beside the path need not die.
        FVector At;
        const bool InWay=Path&&Location(*Value->AsObject(),At)&&((At-From)|(To-From))>0.&&
            FMath::PointDistToSegmentSquared(At,From,To)<=FMath::Square(1.25);
        if(InWay||Range<=2.||(Id==Attacker&&AttackAge>=0.&&AttackAge<=3.))
        {Blocker=Value;Nearest=Range;}
    }
    if(!Blocker)return false;
    // Melee can close the last few metres to the blocker. Keep the route
    // and loot cursor untouched so we resume at the same corpse.
    FocusDefense(Quest,*this,Snapshot,Profile,Blocker,true);
    Snapshot.SetBoolField(TEXT("quest_loot_blocked"),true);
    return true;
}

bool DefendAtContact(const FQuest& Quest,const FRun& Run,FJsonObject& Snapshot,FJsonObject& Profile,
    uint32 Attacker,double Age)
{
    // Give UCM a single confirmed attacker while we wait for NPC dialogue.
    // Leave the interaction receipt, route cursor and inventory untouched.
    const TArray<TSharedPtr<FJsonValue>>* Targets=nullptr;
    if(!Attacker||Age<0.||Age>3.||!Snapshot.TryGetArrayField(TEXT("targets"),Targets))return false;
    for(const auto& Value:*Targets)
    {
        uint32 Id=0;double Range=0.;
        if(!CloseThreat(Value,Id,Range)||Id!=Attacker)continue;
        FocusDefense(Quest,Run,Snapshot,Profile,Value,false);
        return true;
    }
    return false;
}
}

bool FACEAutoQuestState::Checking(double Now) const
{
    // ACE sends individual /myquests rows with no end-of-list marker.
    return Requested>0&&!Unsupported&&Now-Requested<8.&&(Received<Requested||Now-Received<1.);
}

ACEAutoQuest::FSeriesProgress FACEAutoQuestState::SeriesProgress(const ACEAutoQuest::FQuestSeries& Series) const
{
    // Credit comes from the final reward flag, never access, a prerequisite or a held item.
    const auto& Quests=ACEAutoQuest::Catalog();
    ACEAutoQuest::FSeriesProgress Result;
    for(int32 I=0;I<Series.Steps.Num();++I)
    {
        const auto* Stamp=Stamps.Find(Quests[Series.Steps[I].Index].Flag);
        if(Stamp&&Stamp->Count>0)++Result.Completed;
        else if(Result.Next==INDEX_NONE)Result.Next=I;
    }
    return Result;
}

void FACEAutoQuestState::SuggestSeries()
{
    // Late timer replies must never replace a player's choice or start UCM.
    if(Running||Selected!=INDEX_NONE)return;
    const auto Groups=ACEAutoQuest::QuestSeries();
    for(int32 I=0;I<Groups.Num();++I)
        if(SeriesProgress(Groups[I]).Partial())
        {
            Selected=ACEAutoQuest::SeriesSelection(I);
            SelectedOffer=0;
            return;
        }
}

FString FACEAutoQuestState::ActionLabel() const
{
    if(Running)return TEXT("Stop");
    const auto* Group=ACEAutoQuest::SeriesFor(Selected);
    return Group&&SeriesProgress(*Group).Partial()?TEXT("Resume"):TEXT("Complete");
}

FString FACEAutoQuestState::Progress(const ACEAutoQuest::FQuestSeries& Series) const
{
    const auto Credit=SeriesProgress(Series);
    if(Credit.Next==INDEX_NONE)return FString::Printf(TEXT("All %d rewards confirmed."),Series.Steps.Num());
    const auto& Q=ACEAutoQuest::Catalog()[Series.Steps[Credit.Next].Index];
    return FString::Printf(TEXT("%d/%d complete\n%s  •  %s"),Credit.Completed,Series.Steps.Num(),
        Running?TEXT("Current"):TEXT("Next"),*Q.DisplayName());
}

FString FACEAutoQuestState::Blocked(int32 Index,int32 Level,int64 UnixNow) const
{
    if(!ACEAutoQuest::Catalog().IsValidIndex(Index))return TEXT("Choose a quest");
    const auto& Quest=ACEAutoQuest::Catalog()[Index];
    if(Level<Quest.MinLevel)return FString::Printf(TEXT("Requires level %d"),Quest.MinLevel);
    if(Quest.MaxLevel&&Level>Quest.MaxLevel)return FString::Printf(TEXT("Requires level %d or below"),Quest.MaxLevel);
    if(!Quest.Counter.IsEmpty())
    {
        if(const auto* Progress=Stamps.Find(Quest.Counter);Progress&&
            (Progress->Max!=Quest.Required||Progress->Count>Quest.Required))
            return TEXT("Server kill requirement differs. Refresh timers.");
    }
    if(!Quest.Prerequisite.IsEmpty()&&!Quest.TrophyHunt()&&Quest.Contacts.IsEmpty())
    {
        const auto* Stamp=Stamps.Find(Quest.Prerequisite);
        if(!Stamp||Stamp->Count<1)return TEXT("Missing quest prerequisite");
    }
    if(const auto* Stamp=Stamps.Find(Quest.Flag);Stamp&&Stamp->Locked(UnixNow))
    {
        if(Stamp->Max>0&&Stamp->Count>=Stamp->Max)return TEXT("Already completed");
        const int64 Minutes=(Stamp->Last+Stamp->Delay-UnixNow+59)/60;
        return FString::Printf(TEXT("Ready in %lldh %02lldm"),Minutes/60,Minutes%60);
    }
    return {};
}

void FACEAutoQuestState::RecordReward(int64 UnixNow)
{
    const auto& Q=ACEAutoQuest::Catalog()[Run.Index];
    if(!Q.Counter.IsEmpty())Stamps.Remove(Q.Counter);
    if(Q.Flag.IsEmpty())return;
    auto* Previous=Stamps.Find(Q.Flag);
    const auto Default=ACEAutoQuest::FStamp{0,Q.OneTime()?1:-1,0,Q.OneTime()?0:72000};
    auto Reward=Previous?*Previous:Default;
    Reward.Last=UnixNow;
    ++Reward.Count;
    Stamps.Add(Q.Flag,Reward);
}

void FACEAutoQuestState::Observe(const FString& Text,const FString& Sender,int32 Type,double Now)
{
    using namespace ACEAutoQuest;
    const bool Broadcast=Sender.IsEmpty()&&Type==ACEChatMessageType::Broadcast;
    if(PendingLink&&PendingExit&&Now<=LinkDeadline&&Type==ACEChatMessageType::Magic&&Sender.IsEmpty()&&
       Text==(PendingLink==1635?TEXT("You have successfully linked with the life stone."):TEXT("You have successfully linked with the portal.")))
    {
        Links.Add(PendingLink,PendingExit.GetValue());
        if(PendingLink!=1635)SavePortalLinks();
        PendingLink=0;PendingExit.Reset();return;
    }
    if(Broadcast&&Requested>0&&Now-Requested<30.)
    {
        if(Text.Contains(TEXT("\"myquests\" is not currently enabled"))){Unsupported=true;return;}
        if(Text==TEXT("Quest list is empty.")){RewardsDirty|=!Stamps.IsEmpty();Stamps.Reset();Received=Now;return;}
        if(Text.Contains(TEXT(" solves ("))&&Text.Len()<4096)
        {
            static const FRegexPattern Row(TEXT("^([^ ]+) - ([0-9]+) solves \\(([0-9]+)\\)\".*\" (-?[0-9]+) ([0-9]+)$"));
            FRegexMatcher Match(Row,Text);
            if(Match.FindNext())
            {
                Received=Now;
                const FString Flag=Match.GetCaptureGroup(1).ToLower();
                static TSet<FString> Relevant,SeriesRewards;
                static uint64 Loaded=0;
                if(Loaded!=PackageRevision())
                {
                    Loaded=PackageRevision();
                    SeriesRewards.Reset();
                    for(const auto& Group:QuestSeries())
                        for(const auto& Choice:Group.Steps)SeriesRewards.Add(Catalog()[Choice.Index].Flag);
                    TSet<FString> Keys;
                    for(const auto& Q:Catalog()){Keys.Add(Q.Flag);Keys.Add(Q.Counter);Keys.Add(Q.Prerequisite);Keys.Add(Q.PickupFlag());}
                    for(const auto& Site:CollectionSites())Keys.Add(ComponentFlag(Site.Item));
                    for(const auto& Boon:Palenqual::Boons())Keys.Add(Boon.Timer);
                    Keys.Add(ComponentFlag(9098));
                    for(uint32 Item:Tower::Pickups)Keys.Add(ComponentFlag(Item));
                    Keys.Add(TEXT("jondorturnin"));
                    Keys.Add(TEXT("temoscepterwait"));
                    Keys.Add(TEXT("jawaqheadwait"));
                    Keys.Add(TEXT("petshopquestcounter"));
                    Keys.Add(TEXT("petshopquestacquired"));
                    Relevant=MoveTemp(Keys);
                }
                if(Flag.StartsWith(TEXT("fachub"))||Relevant.Contains(Flag))
                {
                    const FStamp Stamp{FCString::Atoi(*Match.GetCaptureGroup(2)),FCString::Atoi(*Match.GetCaptureGroup(4)),
                        FCString::Atoi64(*Match.GetCaptureGroup(3)),FCString::Atoi64(*Match.GetCaptureGroup(5))};
                    // A Warden reward earned on a different client should survive the next offline timer check.
                    if(SeriesRewards.Contains(Flag))
                    {
                        const auto* Old=Stamps.Find(Flag);
                        if(!Old||Old->Count!=Stamp.Count||Old->Last!=Stamp.Last||Old->Max!=Stamp.Max||Old->Delay!=Stamp.Delay)
                            RewardsDirty=true;
                    }
                    Stamps.Add(Flag,Stamp);
                }
                return;
            }
        }
    }
    if(!Running||Run.Failed||Run.Reward||Run.PriorHubReward)return;
    const auto& Q=Catalog()[Run.Index];
    if(Type==ACEChatMessageType::Tell&&Run.Speaker&&!Run.WaitingForPortal)
    {
        // The dialogue delegate has verified the speaker GUID. During preparation
        // the Warden belongs to the follow-up, not to the active subquest.
        const auto& Hub=Catalog().IsValidIndex(Run.Followup)&&Catalog()[Run.Followup].HubCell?Catalog()[Run.Followup]:Q;
        const auto* Step=Run.Sequence.Current();
        const bool Briefing=Run.Phase==EPhase::Hunt&&Run.Sequence.Pending&&Step&&Step->Contact==&Hub.Briefing;
        const bool Inspection=Run.Phase==EPhase::Confirm&&Run.Sent&&(&Hub==&Q);
        if(Hub.HubCell&&Sender==Hub.Contact&&(Briefing||Inspection)&&
            ((!Hub.Refused.IsEmpty()&&Text.StartsWith(Hub.Refused))||
             (Briefing&&!Hub.PriorReply.IsEmpty()&&Text.StartsWith(Hub.PriorReply))))
        {
            Run.PriorHubReward=true;
            Stamps.Add(Hub.Flag,FStamp{1,1,0,0});
            RewardsDirty=true;
            return;
        }
    }
    if(Run.WaitingForPortal&&Run.PortalWCID==Timaru::Keeper&&Type==ACEChatMessageType::Tell&&
       Sender==TEXT("Aun Firanauri the Gate Keeper")&&Text.Contains(TEXT("Zhtufu, bahka!")))
    {
        Run.Failed=true;Status=TEXT("Aun Firanauri refused entry to Timaru. Check your quest access.");
        return;
    }
    if(Run.Phase==EPhase::Hunt)
    {
        if(const auto* Step=Run.Sequence.Current();Step&&Step->Contact)
        {
            const auto& Visit=*Step->Contact;
            if(Visit.NPC==24053&&Run.Sequence.Pending&&Run.Speaker&&Type==ACEChatMessageType::Tell&&
               Sender==Visit.Name&&Text.Contains(TEXT("You are selfless")))
            {
                Run.Failed=true;Status=TEXT("Aun Ngationa returned the rubble. Refresh quest timers.");
                return;
            }
            if(Q.Research()&&Run.Sequence.Pending&&Run.Speaker&&Type==ACEChatMessageType::Tell&&
               Sender==Visit.Name&&(Text.Contains(Q.Refused)||Text.Contains(TEXT("I do not know you"))||
               Text.Contains(TEXT("I have no time for you"))))
            {
                Run.Failed=true;
                Status=Text;
                return;
            }
            if(Q.PetShop()&&Run.Sequence.Pending&&Run.Speaker&&Type==ACEChatMessageType::Tell&&
                Sender==Visit.Name&&(Text.Contains(TEXT("I am waiting for all four letters"))||
                Text.Contains(TEXT("You have already handed me this piece"))||
                Text.Contains(TEXT("Thanks for your help."))))
            {
                Run.Failed=true;
                Status=Text;
                return;
            }
            if(Run.Sequence.Pending&&Run.Speaker&&Type==ACEChatMessageType::Tell&&
                Sender.TrimStartAndEnd()==Visit.Name&&
                (Text.Contains(Visit.Reply)||(Visit.Alternate&&Text.Contains(Visit.Alternate))))
                Run.Sequence.Confirmed=true;
            return;
        }
        if(const auto* Step=Run.Sequence.Current();Step&&Step->Kind==ETask::Visit&&Step->Target==6848&&
            Run.Sequence.Pending&&Run.Speaker&&Type==ACEChatMessageType::Tell&&Sender==Q.Contact&&
            Text.Contains(TEXT("I think I hear someone coming")))Run.Sequence.Confirmed=true;
        if(!Q.Counter.IsEmpty()&&Broadcast&&Text.StartsWith(TEXT("You have killed ")))
        {
            FString Count,Rest,Plural,Message;
            if(Text.Mid(16).Split(TEXT(" "),&Count,&Rest)&&Count.IsNumeric()&&Rest.Split(TEXT("! "),&Plural,&Message)&&
               (Q.Targets.ContainsByPredicate([&](const FTarget& T){return T.Plural()==Plural;})||
                (Q.Matches(52290)&&Plural==TEXT("Desert Cacti"))))
            {
                const int32 Kills=FCString::Atoi(*Count);
                if(Kills<1||Kills>Q.Required||Kills<Run.Kills||Count!=FString::FromInt(Kills))return;
                const bool Complete=Kills==Q.Required;
                if(Message!=(Complete?FString(TEXT("Your task is complete!")):
                    FString::Printf(TEXT("You must kill %d to complete your task."),Q.Required)))return;
                Run.Kills=Kills;Run.LastProgress=Now;
                // Restarting in the same session must use the latest server
                // credit, even if the last /myquests response predates the kill.
                if(!Q.Counter.IsEmpty())
                {
                    auto& Stamp=Stamps.FindOrAdd(Q.Counter);
                    Stamp.Count=Kills;Stamp.Max=Q.Required;
                }
                Run.Rares.CheckUntil=Now+3.;
                if(Complete)Run.Change(EPhase::Return,Now);
            }
        }
        return;
    }
    if(!Run.Sent||Run.WaitingForPortal)return;
    if(Broadcast&&(Text.StartsWith(TEXT("You may complete this quest again in "))||
        (Text.StartsWith(TEXT("You must wait "))&&Text.EndsWith(TEXT("before attempting this quest again.")))))
    {Run.Failed=true;Status=Text;return;}
    if(Broadcast&&Run.Phase==EPhase::Confirm&&Run.AcceptedFigurine&&Text==TEXT("You have gained a skill point!"))
    {Run.Reward=true;return;}
    if(Type!=ACEChatMessageType::Tell||Sender!=Q.Contact)return;
    if(!Q.Offers.IsEmpty()&&Run.Phase!=EPhase::Confirm)return;
    if(!Q.Reward.IsEmpty()&&Text.Contains(Q.Reward))
    {
        if(Q.NeedsFigurine())Run.AcceptedFigurine=true;
        else Run.Reward=true;
        return;
    }
    if((!Q.Refused.IsEmpty()&&Text.Contains(Q.Refused))||Text.Contains(TEXT("do not meet the requirements"))||
        Text.Contains(TEXT("You are too helpful"))||
        Text.Contains(TEXT("not the one who slew"))||Text.Contains(TEXT("may complete this quest again in")))
    {
        Run.Failed=true;Status=Q.Contact+TEXT(" declined the quest. Check the NPC message and refresh timers.");return;
    }
    if(Q.Accepted.ContainsByPredicate([&](const FString& Part){return Text.Contains(Part);}))
        Run.Change(EPhase::Hunt,Now);
}

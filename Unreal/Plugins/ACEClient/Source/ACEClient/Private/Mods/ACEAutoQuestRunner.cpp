#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEWaypointAtlas.h"
#include "Mods/ACEWaypoint.h"
#include "Mods/ACEPluginTerrain.h"
#include "Mods/ACEDungeonPath.h"
#include "ACEDatSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Algo/Find.h"
#include "ACEClientSubsystem.h"
#include "ACEPlayerController.h"
#include "ACEOpcodes.h"
#include "ACEOlthoi.h"
#include "ACESession.h"
#include "Interfaces/IPluginManager.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/SecureHash.h"

namespace ACEAutoQuest
{
static FString CachePath(const FString& Root,const FACEAutoQuestState& State)
{
    return Root/TEXT("AutoQuest")/FString::Printf(TEXT("%s-%08x.txt"),*FMD5::HashAnsiString(*State.Server),uint32(State.Player));
}

// Only persist reward and pickup timers. Never reuse kill credit, portal
// access or an in-progress quest stage across sessions.
static const TMap<FString,bool>& CachedTimers()
{
    static uint64 Loaded=0;
    static TMap<FString,bool> Timers;
    if(Loaded!=PackageRevision())
    {
        Loaded=PackageRevision();
        TMap<FString,bool> Keys;
        for(const auto& Q:Catalog())
        {
            if(!Q.Flag.IsEmpty())Keys.Add(Q.Flag,Q.OneTime());
            for(const auto& Offer:Q.Offers)
                if(auto Key=ComponentFlag(Offer.WCID);!Key.IsEmpty())Keys.Add(Key,false);
        }
        for(const auto& Site:CollectionSites())
            if(auto Key=ComponentFlag(Site.Item);!Key.IsEmpty())Keys.Add(Key,false);
        for(const auto& B:Palenqual::Boons())Keys.Add(B.Timer,false);
        for(uint32 Item:Tower::Pickups)Keys.Add(ComponentFlag(Item),false);
        Keys.Add(TEXT("temoscepterwait"),false);
        Keys.Add(TEXT("jawaqheadwait"),false);
        Timers=MoveTemp(Keys);
    }
    return Timers;
}

static void LoadRewards(const FString& File,FACEAutoQuestState& State)
{
    TArray<FString> Lines;
    if(!FFileHelper::LoadFileToStringArray(Lines,*File))return;
    for(const FString& Line:Lines)
    {
        TArray<FString> Fields;Line.ParseIntoArrayWS(Fields);
        if(Fields.Num()!=3&&Fields.Num()!=5)continue;
        if(const auto* Once=CachedTimers().Find(Fields[0]))
            State.Stamps.Add(Fields[0],FStamp{Fields.Num()==5?FCString::Atoi(*Fields[3]):1,
                Fields.Num()==5?FCString::Atoi(*Fields[4]):(*Once?1:-1),FCString::Atoi64(*Fields[1]),FCString::Atoi64(*Fields[2])});
    }
}
static void SaveRewards(const FString& File,FACEAutoQuestState& State)
{
    FString Contents;
    for(const auto& Pair:State.Stamps)if(CachedTimers().Contains(Pair.Key))
        Contents+=FString::Printf(TEXT("%s %lld %lld %d %d\n"),*Pair.Key,Pair.Value.Last,Pair.Value.Delay,Pair.Value.Count,Pair.Value.Max);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
    State.RewardsDirty=false;
    if(!FFileHelper::SaveStringToFile(Contents,*File))
        UE_LOG(LogTemp,Warning,TEXT("Auto Quest could not save character reward timers."));
}


static bool Outdoor(const FACEPosition& Position)
{
    const uint32 Cell=uint32(Position.CellId)&0xffff;
    return Cell>0&&Cell<=64;
}

static double Meters(FVector2D A,FVector2D B){return FVector2D::Distance(A,B)*240.;}

// The hive portals are encounter spawns. Take the first requested hive we
// actually find, but keep the order of trades and crafts immutable.
void FRun::LocateHive(const FACEPosition& Position,const TMap<int32,FACEWorldObject>& World,double Now)
{
    auto& Seq=Sequence;
    if(!Seq.FinishedWeapon||!Seq.Current()||Seq.Current()->Kind!=ETask::Collect||
       WaitingForPortal||WaitingForGateway||Sent)return;
    const auto* Inside=Palenqual::Hive(Position.CellId);
    int32 Pick=Seq.Cursor,Portal=0;
    FVector2D At=FVector2D::ZeroVector;
    if(Inside)
    {
        for(int32 I=Seq.Cursor;I<Seq.Steps.Num()&&Seq.Steps[I].Kind==ETask::Collect;++I)
            if(Seq.Steps[I].Output==Inside->Trade.Input)Pick=I;
    }
    else if(Outdoor(Position)&&!Timaru::OnPlateau(Position))
    {
        const auto Here=ACEWaypoint::Coordinates(Position);
        double Nearest=240.;
        for(const auto& Pair:World)
        {
            const auto& O=Pair.Value;
            if(O.WeenieClassId<11219||O.WeenieClassId>11227||!Outdoor(O.Position)||!O.IsSelectableWorldObject()||
               O.bIsPlayer||(!(O.ItemType&ACEItemType::Portal)&&!(O.ObjectDescriptionFlags&ACEObjectDescFlag::Portal)))continue;
            const auto Point=ACEWaypoint::Coordinates(O.Position);
            const double Distance=Meters(Here,Point);
            if((Distance>Nearest&&Pair.Key!=Seq.HivePortal)||Avoid.Contains(Point.ToString()))continue;
            for(int32 I=Seq.Cursor;I<Seq.Steps.Num()&&Seq.Steps[I].Kind==ETask::Collect;++I)
            {
                const auto* Site=CollectionSite(Seq.Steps[I].Output);
                if(!Site||Site->Portal!=O.WeenieClassId||O.Name!=Site->Entrance)continue;
                Pick=I;Portal=Pair.Key;At=Point;Nearest=Distance;
                break;
            }
            if(Portal==Seq.HivePortal&&Portal)break;
        }
    }
    if(Pick==Seq.Cursor&&Portal==Seq.HivePortal&&!(Inside&&Patrolling))return;
    Seq.Steps.Swap(Seq.Cursor,Pick);
    Seq.HivePortal=Portal;
    Seq.Objective={};Seq.Destination={};
    ResetSearch();Patrol=0;SightId=SightRoom=0;Defense={};
    Change(EPhase::Hunt,Now);
    if(Portal)
    {
        const auto* Site=CollectionSite(Seq.Current()->Output);
        Plan.Add({At,Site->Entrance,TEXT("Portal"),Map(Site->EntryCell>>16,Site->Arrival.X,Site->Arrival.Y)});
        PortalWCID=Site->Portal;
        Travel.Destination=Site->EntryCell;
    }
}

bool WithinTalkRange(const FACEPosition& Player,uint32 TargetCell,double Distance,double TargetZ)
{
    // The last DAT sample can be inside the target's collision cylinder.
    // Adjacent outdoor cells share a floor. Room boundaries still matter.
    const bool SameRoom=uint32(Player.CellId)==TargetCell||
        (Outdoor(Player)&&uint16(TargetCell)>0&&uint16(TargetCell)<=64);
    return SameRoom&&Distance<=2.&&FMath::Abs(Player.Location.Z-TargetZ)<=.8;
}

FVector FOutdoorPortals::Local(const FACEPosition& Position) const
{
    const uint32 Other=uint32(Position.CellId)>>16;
    return Position.Location+FVector((int(Other>>8)-int(Block>>8))*192.,
        (int(Other&255)-int(Block&255))*192.,0.);
}

bool FOutdoorPortals::NoteContact(FVector Point,double Now)
{
    // A zero GUID cannot be an intended portal. Limit retries in one
    // place and expire the samples so a temporary blocker cannot seal it.
    Contacts.RemoveAll([&](const auto& C){return C.Until<=Now;});
    int Near=0;
    for(const auto& C:Contacts)if(FVector::Distance(C.Point,Point)<5.)++Near;
    if(Near>=3)return false;
    if(Contacts.Num()>=8)Contacts.RemoveAt(0);
    Contacts.Add({Point,Now+20.});
    Grid.Obstacles.Add({0,Point,1.4,2.});
    Detour.Reset();RetryAt=0;
    return true;
}

void FOutdoorPortals::Refresh(const FACEPosition& Player,const TMap<int32,FACEWorldObject>& World,UACEDatSubsystem* Dat)
{
    Grid.Obstacles.Reset();Grid.Destination=0;
    const uint32 Current=uint32(Player.CellId)>>16;
    if(Block!=Current||!Outdoor(Player)){Detour.Reset();RetryAt=0;Contacts.Reset();}
    Block=Current;
    if(!Outdoor(Player)){PendingCorpse=0;return;}
    const double Now=FPlatformTime::Seconds();
    Contacts.RemoveAll([&](const auto& C){return C.Until<=Now;});
    for(const auto& C:Contacts)Grid.Obstacles.Add({0,C.Point,1.4,2.});
    // Use the server's live objects, including summoned and contact-only
    // portals. The travel atlas only lists destinations we know how to use.
    for(const auto& Pair:World)
    {
        const auto& O=Pair.Value;
        if(!(O.ItemType&ACEItemType::Portal)&&!(O.ObjectDescriptionFlags&ACEObjectDescFlag::Portal))continue;
        if(!O.Guid||!O.bHasPosition||O.bIsPlayer||O.ContainerId||O.WielderId||O.ParentGuid||!Outdoor(O.Position))continue;
        const FVector Center=Local(O.Position);
        if(Center.ContainsNaN())continue;
        float Step=0,Height=0,Radius=0;
        uint32 Anim=0;
        if(Dat&&O.SetupId)Dat->TryGetSetupPhysics(uint32(O.SetupId),Step,Height,Radius,Anim);
        const double Scale=O.Scale>KINDA_SMALL_NUMBER?O.Scale:1.;
        // Allow for player width and steering drift even before setup data arrives.
        Grid.Obstacles.Add({O.Guid,Center,FMath::Max(3.,Radius*Scale+1.5),FMath::Max(3.,Height*Scale)});
    }
    if(Grid.Obstacles.IsEmpty()){Detour.Reset();RetryAt=0;}
}

bool FOutdoorPortals::Redirect(const FACEPosition& Player,const FACEPosition& To,UACEDatSubsystem* Dat,double Now,TSharedPtr<FJsonObject>& Intent)
{
    if(!Outdoor(Player)||!To.IsValid())return false;
    const FVector From=Local(Player),End=Local(To);
    // A pursuit, NPC use or corpse approach can bypass the walk grid.
    // Probe just the next few metres for a live solid instance. Ignore
    // ground, doorways, other players and purely decorative vegetation.
    if(Dat&&Outdoor(To)&&FVector::Dist2D(From,End)>1.5&&!Grid.Blocks(From,End))
    {
        if(auto* World=Dat->GetWorld())
        {
            const FVector Start=Player.ToUnrealLocation()+FVector(0,0,105);
            const FVector Move=(To.ToUnrealLocation()-Player.ToUnrealLocation()).GetClampedToMaxSize(700.);
            FHitResult Hit;
            if(World->SweepSingleByObjectType(Hit,Start,Start+Move,FQuat::Identity,
                FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeCapsule(44.f,53.f))&&
               Cast<UInstancedStaticMeshComponent>(Hit.GetComponent())&&
               Hit.GetComponent()->GetCollisionResponseToChannel(ECC_Pawn)==ECR_Block&&
               !Hit.bStartPenetrating&&Hit.ImpactNormal.Z<ACEPluginTerrain::WalkableZ)
            {
                const FVector Walk=(End-From).GetSafeNormal();
                NoteContact(From+Walk*(Hit.Distance*.01+1.),Now);
            }
        }
    }
    if(!Grid.Blocks(From,End))
    {
        if(!Detour||!Detour->Equals(End,.01))Detour.Reset();
        RetryAt=0;
        return false;
    }
    // UCM can pursue or open a corpse without following the quest route.
    // Cache the next safe bend across decisions, not a path through a moving
    // target's old position. Recheck it against every new world snapshot.
    if(Detour&&(FVector::Dist2D(From,*Detour)<.8||FVector::Distance(Goal,End)>2.||Grid.Blocks(From,*Detour)))
        Detour.Reset();
    if(!Detour&&Now>=RetryAt)
    {
        Goal=End;
        const FVector Aim=From+(End-From).GetClampedToMaxSize(48.);
        TArray<FVector> Path;
        bool Loading=false;
        if(ACEDungeonPath::Approach(Dat,Player.CellId,From,FVector2D(Aim),{},Path,true,&Loading,{},0,Grid))
        {
            for(const FVector& Step:Path)
            {
                if(FVector::Dist2D(From,Step)<.8)continue;
                if(!Grid.Blocks(From,Step))Detour=Step;
                break;
            }
        }
        RetryAt=Detour?0.:Now+(Loading?.15:1.);
    }
    if(Detour)
    {
        Intent=Point(Map(Block,Detour->X,Detour->Y),Detour->Z);
        Intent->SetStringField(TEXT("action"),TEXT("move"));
        Intent->SetStringField(TEXT("status"),Contacts.IsEmpty()?TEXT("Walking around a portal"):TEXT("Walking around an obstacle"));
    }
    else
    {
        Intent=MakeShared<FJsonObject>();
        Intent->SetStringField(TEXT("status"),TEXT("Checking for a safe path"));
    }
    return true;
}

// Warden "Refuse" emotes inspect and return the item. Real exchanges
// consume it. Never substitute another copy after a trade or inventory change.
static bool AvailableInPack(const FACESession& Session,const FACEWorldObject& Item,bool Inspection)
{
    if(!Inspection&&(Item.ObjectDescriptionFlags&ACEObjectDescFlag::Retained))return false;
    const auto* Current=&Item;
    for(int Depth=0;Current&&Depth<32;++Depth)
    {
        if(Current->WielderId||Current->ParentGuid||Current->CurrentWieldedLocation||
            Session.GetTradeSelfItems().Contains(Current->Guid))return false;
        if(Current->ContainerId==Session.GetPlayerGuid())return true;
        Current=Session.GetWorldObjects().Find(Current->ContainerId);
    }
    return false;
}

static bool Eligible(UACEClientSubsystem* Client,const FACEWorldObject& Item,const FOffer& Offer,bool Inspection)
{
    return Item.WeenieClassId==Offer.WCID&&Item.Name==Offer.Item&&Client->IsOwnedInventoryItem(Item)&&
        AvailableInPack(*Client->GetSession(),Item,Inspection);
}

static int32 FindOffering(UACEClientSubsystem* Client,const FOffer& Offer,bool Inspection)
{
    for(const auto& Pair:Client->GetSession()->GetWorldObjects())
        if(Eligible(Client,Pair.Value,Offer,Inspection))return Pair.Key;
    return 0;
}

static FChoice SeriesChoice(UACEClientSubsystem* C,FChoice Preferred)
{
    const auto& Q=Catalog()[Preferred.Index];
    const auto& Offers=Q.Offers;
    // Use a proof already carried only if it will be returned to the player.
    if(Q.HubCell&&Offers.Num()>1)
        for(int32 I=0;I<Offers.Num();++I)
            if(FindOffering(C,Offers[I],true))return {Preferred.Index,I};
    return Preferred;
}

static FChoice ResolveChoice(UACEClientSubsystem* C,int32 Index,int32 Offer)
{
    const auto& Q=Catalog()[Index];
    const auto Alternative=AcquisitionChoice(Index,Offer);
    if((Alternative.Index!=Index||Alternative.Offer!=Offer)&&!FindOffering(C,Q.Offers[Offer],Q.HubCell!=0))
        return Alternative;
    return {Index,Offer};
}

static int32 Quantity(UACEClientSubsystem* Client,uint32 ClassId)
{
    int32 Total=0;
    if(ClassId)for(const auto& Pair:Client->GetSession()->GetWorldObjects())
        if(Pair.Value.WeenieClassId==ClassId&&Client->IsOwnedInventoryItem(Pair.Value))
            Total+=FMath::Max(1,Pair.Value.StackSize);
    return Total;
}

// Prerequisites use the same inventory eligibility as an ordinary turn-in.
// Never count an equipped piece, another player's item or an offered stack
// as a consumable ingredient.
static TMap<uint32,int32> QuestStock(UACEClientSubsystem* C)
{
    TMap<uint32,int32> Result;
    for(const auto& Pair:C->GetSession()->GetWorldObjects())
    {
        const auto& O=Pair.Value;
        if(!O.ContainerId)continue;
        const auto Id=uint32(O.WeenieClassId);
        const auto Name=ComponentName(Id);
        if(!Name.IsEmpty()&&Eligible(C,O,{Id,Name,0,{}},false))
            Result.FindOrAdd(Id)+=FMath::Max(1,O.StackSize);
    }
    return Result;
}

// Blueprints are an access step. Current server credit substitutes for
// the pickup even if the player no longer carries the sheet.
static TMap<uint32,int32> DeliveryStock(UACEClientSubsystem* C,const FACEAutoQuestState& A,const FQuest& Quest)
{
    auto Stock=QuestStock(C);
    if(Quest.NPC==28094&&A.Stamps.FindRef(TEXT("blueprintsburunfort")).Locked(FDateTime::UtcNow().ToUnixTimestamp()))
        Stock.Add(28073,1);
    return Stock;
}

static int32 SpiritTask()
{
    const int32 Index=Catalog().IndexOfByPredicate([](const FQuest& Q){return Q.NPC==37602;});
    return Index;
}

static int32 Ingredient(UACEClientSubsystem* C,uint32 WCID)
{
    return FindOffering(C,{WCID,ComponentName(WCID),0,{}},false);
}

static bool InCollection(uint32 Cell)
{
    if(uint16(Cell)<256)return false;
    if(IsTrial(Cell)||(Cell>>16)==0x644a)return true;
    for(const auto& Site:CollectionSites())if(Site.Contains(Cell))return true;
    return false;
}

static FString CheckSteps(UACEClientSubsystem* C,const FACEAutoQuestState& A,int32 Index,int32 Choice,uint32 Cell)
{
    const auto& Quest=Catalog()[Index];
    const auto& Offer=Quest.Offers[Choice];
    FSequence Seq;
    Seq.Plan(Index,Choice,DeliveryStock(C,A,Quest),Cell);
    if(!Seq.Error.IsEmpty())return Seq.Error;
    const int64 Now=FDateTime::UtcNow().ToUnixTimestamp();
    auto Locked=[&](const FString& Key){const auto* S=A.Stamps.Find(Key);return !Key.IsEmpty()&&S&&S->Locked(Now);};
    if(Locked(ComponentFlag(Offer.WCID))&&!Ingredient(C,Offer.WCID))return Offer.Item+TEXT(" pickup is on cooldown");
    if(Quest.PetShop()&&Seq.Current())
    {
        const int32 Given=A.Stamps.FindRef(TEXT("petshopquestcounter")).Count;
        if(Given+Seq.RepliesDue!=4||(Seq.Current()->Kind==ETask::Visit&&A.Stamps.FindRef(TEXT("petshopquestacquired")).Count>0))
            return TEXT("Pet Shop letters and credited replies do not add up. Check packs and refresh timers.");
    }
    bool NeedHub=Quest.GatherAll&&InCollection(Cell);
    for(const auto& Step:Seq.Steps)
    {
        if(Step.Kind==ETask::Exchange&&!Step.Contact)
        {
            const auto Why=A.Blocked(Step.Quest,C->GetPlayerVitalsView().Level,Now);
            if(!Why.IsEmpty())return ComponentName(Step.Output)+TEXT(" - ")+Why;
        }
        if(!Quest.Gates.IsEmpty()&&Tower::Site(Quest,Step).Portal)NeedHub=true;
        if(Step.Kind!=ETask::Collect)continue;
        if(Locked(ComponentFlag(Step.Output)))return ComponentName(Step.Output)+TEXT(" pickup is on cooldown");
        const auto* Site=CollectionSite(Step.Output,Step.Camp);
        if(Site&&Site->Portal)NeedHub=true;
    }
    if(Quest.NPC==9056)
    {
        if(Quest.FullSet)
        {
            const bool Upgrade=Offer.WCID<9082;
            for(const auto& Skill:C->GetPlayerVitalsView().Skills)
                if(Skill.SkillId==34&&Skill.AdvancementClass<(Upgrade?3:2))
                    return Upgrade?TEXT("Requires specialized War Magic"):TEXT("Requires trained War Magic");
        }
        if(Quest.FullSet&&Seq.Steps.IsEmpty())return TEXT("Selected armor set already in your packs");
        const bool AssembleHere=Quest.FullSet&&!Seq.Steps.ContainsByPredicate([](const FTask& Step)
            {return Step.Kind!=ETask::Combine;});
        if(!AssembleHere&&!A.AllowGems&&(NeedHub||((Cell>>16)!=0xbc11&&!IsTrial(Cell))))return TEXT("Enable portal gems for Lyceum travel");
        return {};
    }
    const auto* Site=CollectionSite(Offer.WCID);
    if((NeedHub||(Site&&Site->Portal&&!Quest.GatherAll))&&(!A.AllowGems||!DirectGem(C,49563)))
        return TEXT("Enable gems and bring a Facility Hub Portal Gem for the return");
    if(!Site&&Seq.Steps.IsEmpty()&&!Quest.TrophyHunt())return TEXT("Requires an available ")+Offer.Item+TEXT(" in your pack");
    return {};
}

// The three wandering spawns share the southern generator clusters in
// ACE. Sweep neighbouring blocks, preferring a live matching object.
static FCollectionSite Wilderness(uint32 Item,int32 Index)
{
    static constexpr uint16 Blocks[]={0x5d15,0x5e15,0x5e16,0x5d16,0x5c16,0x5c15,0x5c14,0x5d14,0x5e14,
        0x5f14,0x5f15,0x5f16,0x5f17,0x5e17,0x5d17,0x5c17,0x5b17,0x5b16,0x5b15,0x5b14,0x5b13,0x5c13,0x5d13,0x5e13,0x5f13};
    const uint32 Block=Blocks[(Index/4)%UE_ARRAY_COUNT(Blocks)];
    const FVector P((Index%4==1||Index%4==2)?144.:48.,Index%4>=2?144.:48.,0);
    return {Item,0,TEXT("Wilderness"),Map(Block,P.X,P.Y),0,{},Block<<16,P,Item==9098?7980u:0u};
}

static FCollectionSite TrialExit(uint32 Crystal,uint32 Cell)
{
    FCollectionSite Result=*CollectionSite(Crystal);
    uint32 Room=0x10e;
    Result.Point={40.0721,-170,-17.88};
    if(Crystal==9045){Room=0x145;Result.Point={180,-40.0721,-17.88};}
    if(Crystal==9043){Room=0x17b;Result.Point={319.928,-170,-17.88};}
    Result.Cell=(Cell&0xffff0000)|Room;
    Result.Creature=0;
    return Result;
}

// These switches are paired by ACE landblock_instance_link, not proximity.

// ACE resets the doors during long fights. Use the exit control when
// trapped inside a room, or retrace to an already completed switch on
// the approach side. Never activate a later room out of sequence.
static const FGateStep* ResetControl(const FQuest& Quest,const FSequence& Sequence,uint32 Door,uint32 Cell)
{
    const auto Exits=ExitControls();
    for(const auto& Exit:Exits)if(Exit.GateId==Door&&Exit.Cell==Cell)return &Exit;
    for(int32 I=0;I<Sequence.Cursor;++I)
    {
        const auto& Previous=Sequence.Steps[I];
        if(Previous.Kind!=ETask::Gate)continue;
        const auto* Control=Previous.Mechanism;
        if(!Control&&Quest.Gates.IsValidIndex(Previous.Target))Control=&Quest.Gates[Previous.Target];
        if(Control&&Control->GateId==Door&&!Control->KeyClass&&!Control->Pressure)return Control;
    }
    return nullptr;
}

// A target can be visible through a barred door. Handing it to combat
// clears the route, including the key interaction needed to reach it.
static bool BehindKeyedDoor(const FACESession& Session,const FACEPosition& Player,FVector Target)
{
    const FVector Start=Player.Location,Delta=Target-Start;
    for(const auto& Pair:Session.GetWorldObjects())
    {
        const auto& Door=Pair.Value;
        if(!Door.IsDoor()||Door.IsEthereal()||!Door.bHasPosition||!DoorKey(Door.WeenieClassId)||
           (uint32(Door.Position.CellId)>>16)!=(uint32(Player.CellId)>>16))continue;
        const auto P=Door.Position.Location;
        const auto Along=FVector::DotProduct(P-Start,Delta);
        if(Along>0&&Along<Delta.SizeSquared()&&FMath::PointDistToSegmentSquared(P,Start,Target)<3.)return true;
    }
    return false;
}

// Compare a straight segment with two short detours around nearby hostiles.
// Only the walking cost is speculative. UCM retains collision and combat control.
FVector2D WalkPoint(FVector2D Here,FVector2D Goal,const TArray<FVector2D>& Hazards)
{
    const FVector2D Direction=(Goal-Here).GetSafeNormal();
    const double Length=FMath::Min(72.,Meters(Here,Goal));
    const FVector2D Direct=Here+Direction*(Length/240.);
    auto Cost=[&](FVector2D Point)
    {
        const FVector2D Segment=Point-Here;
        double Total=Meters(Here,Point)+Meters(Point,Direct);
        for(const FVector2D& Enemy:Hazards)
        {
            const double T=FMath::Clamp(((Enemy-Here)|Segment)/FMath::Max(1.e-10,Segment.SizeSquared()),0.,1.);
            Total+=2.*FMath::Max(0.,12.-Meters(Enemy,Here+Segment*T));
        }
        return Total;
    };
    FVector2D Best=Direct;
    if(Length>=26.&&!Hazards.IsEmpty())
    {
        double BestCost=Cost(Direct);
        for(double Side:{-1.,1.})
        {
            const FVector2D Alternative=Here+(Direction*FMath::Min(32.,Length*.55)+FVector2D(-Direction.Y,Direction.X)*Side*15.)/240.;
            const double Value=Cost(Alternative);
            if(Value<BestCost){Best=Alternative;BestCost=Value;}
        }
    }
    return Best;
}
}

void FACEAutoQuestState::Finish(const FString& Reason)
{
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("TraceAutoQuest")))
        UE_LOG(LogTemp,Display,TEXT("AutoQuest stopped kills=%d reward=%d | %s"),Run.Kills,int(Run.Reward),*Reason);
#endif
    if(auto Active=Session.Pin())Active->OnNPCSpeech.Remove(Run.Dialogue);
    Running=false;Status=Reason;Run={};
}

void FACEAutoQuestState::FlushRewards(const FString& Root)
{
    if(RewardsDirty&&Player)ACEAutoQuest::SaveRewards(ACEAutoQuest::CachePath(Root,*this),*this);
}

void UACEPluginSubsystem::RefreshAutoQuestTimers()
{
    auto* C=GetGameInstance()->GetSubsystem<UACEClientSubsystem>();
    if(!AutoQuest)AutoQuest=MakeShared<FACEAutoQuestState>();
    auto& A=*AutoQuest;
    const auto Panel=Find(TEXT("autoquest"));
    if(!Panel||!Panel->Enabled||A.Running||!C||C->GetSessionState()!=EACESessionState::InWorld||!C->GetPlayerGuid())return;
    // The panel can request timers before the first companion tick. Finish
    // changing characters before restoring this character's observed ties.
    UpdateCompanionChatContext();
    if(A.Session.Pin()!=C->GetSession()||A.Player!=C->GetPlayerGuid()||A.Server!=C->GetServerName())
    {
        A.FlushRewards(UserDirectory());
        A={};A.Session=C->GetSession();A.Player=C->GetPlayerGuid();A.Server=C->GetServerName();
    }
    A.LoadPortalLinks(UserDirectory());
    if(!A.Requested)ACEAutoQuest::LoadRewards(ACEAutoQuest::CachePath(UserDirectory(),A),A);
    A.SuggestSeries();
    const double Now=FPlatformTime::Seconds();
    if(A.Requested&&Now-A.Requested<10.)return;
    if(!A.Received)A.Status.Empty();
    // A previous hunt may have been turned in outside Auto Quest.
    for(const auto& Q:ACEAutoQuest::Catalog())
    {
        if(!Q.Counter.IsEmpty())A.Stamps.Remove(Q.Counter);
        if(!Q.Prerequisite.IsEmpty())A.Stamps.Remove(Q.Prerequisite);
    }
    // Like reward timers, confirmed pickups survive an unanswered refresh.
    // A live @myquests row replaces the local time and delay.
    A.Stamps.Remove(TEXT("petshopquestcounter"));
    A.Stamps.Remove(TEXT("petshopquestacquired"));
    A.Stamps.Remove(TEXT("jondorturnin"));
    // Portal access must be fresh. Keep confirmed one-time Warden rewards.
    for(auto It=A.Stamps.CreateIterator();It;++It)if(It.Key().EndsWith(TEXT("_flag")))It.RemoveCurrent();
    A.Requested=Now;A.Unsupported=false;A.Received=0;
    // SendChatMessage skips the chat entry box. ACE's Talk handler only
    // treats @ as a command prefix and would broadcast a slash as speech.
    C->SendChatMessage(TEXT("@myquests"));
}

void UACEPluginSubsystem::ObserveAutoQuest(const FString& Text,const FString& Sender,int32 Type)
{
    // NPC answers come from the session's object-ID verified dialogue delegate.
    if(!AutoQuest||(Type!=ACEChatMessageType::Broadcast&&Type!=ACEChatMessageType::Magic&&Type!=ACEChatMessageType::System)||AutoQuest->Session.Pin()!=PluginChatSession.Pin()
        ||AutoQuest->Player!=PluginChatPlayer||AutoQuest->Server!=PluginChatServer)return;
    if(Type==ACEChatMessageType::System)
    {
        if(AutoQuest->Running&&Sender.IsEmpty()&&Text.Contains(TEXT(" has discovered the ")))
            if(const auto Session=AutoQuest->Session.Pin())
                AutoQuest->Run.Rares.Observe(Session->GetPlayerName(),Text,FPlatformTime::Seconds());
        return;
    }
    AutoQuest->Observe(Text,Sender,Type,FPlatformTime::Seconds());
}

ACEAutoQuest::Palenqual::FStock FACEAutoQuestState::WeaponStock(uint32 Base) const
{
    ACEAutoQuest::Palenqual::FStock Stock;
    const auto Live=Session.Pin();
    if(!Live||!Player||Player!=Live->GetPlayerGuid())return Stock;
    for(const auto& Pair:Live->GetWorldObjects())
    {
        const auto& O=Pair.Value;
        const uint32 Id=O.WeenieClassId;
        if(!O.ContainerId||(!ACEAutoQuest::Palenqual::ForRubble(Id)&&(Id<11232||Id>11295)))continue;
        if((O.ContainerId==Player||Live->IsPlayerPack(O.ContainerId))&&
           O.Name==ACEAutoQuest::ComponentName(Id)&&ACEAutoQuest::AvailableInPack(*Live,O,false))
            Stock.Add(Base,Id,Pair.Key);
    }
    return Stock;
}

FString UACEPluginSubsystem::AutoQuestRestriction(int32 Index,bool CheckOffer) const
{
    auto* C=GetGameInstance()->GetSubsystem<UACEClientSubsystem>();
    if(!C||C->GetSessionState()!=EACESessionState::InWorld||!C->GetPlayerVitalsView().bValid||
        C->GetPlayerVitalsView().Health<=0||!C->GetPlayerGuid())return TEXT("Log into a living character");
    if(!AutoQuest||AutoQuest->Session.Pin()!=C->GetSession()||AutoQuest->Player!=C->GetPlayerGuid()||
        AutoQuest->Server!=C->GetServerName())return TEXT("Refresh timers for this character");
    const auto& A=*AutoQuest;
    if(A.Checking(FPlatformTime::Seconds()))return TEXT("Checking quest timers...");
    const auto* Series=ACEAutoQuest::SeriesFor(Index);
    int32 OfferIndex=A.SelectedOffer;
    if(Series)
    {
        const int32 Step=A.NextStep(*Series);
        if(Step==INDEX_NONE)return A.Progress(*Series);
        const auto Choice=CheckOffer?ACEAutoQuest::SeriesChoice(C,Series->Steps[Step]):Series->Steps[Step];
        Index=Choice.Index;
        OfferIndex=Choice.Offer;
    }
    const int64 UnixNow=FDateTime::UtcNow().ToUnixTimestamp();
    const int32 Level=C->GetPlayerVitalsView().Level;
    const FString Block=A.Blocked(Index,Level,UnixNow);
    if(!ACEAutoQuest::Catalog().IsValidIndex(Index))return Block;
    const auto Here=WaypointPlayerPosition();
    const auto& Quest=ACEAutoQuest::Catalog()[Index];
    const auto Stock=Quest.PalenqualWeapon()?A.WeaponStock(Quest.ProducedItem()):ACEAutoQuest::Palenqual::FStock{};
    // The Hea stamp covers the base weapon only. Ring and rubble timers
    // apply independently, even during the same login.
    if(!Stock.WeaponId&&!Block.IsEmpty())return Block;
    if(Quest.PalenqualWeapon()&&CheckOffer)
    {
        ACEAutoQuest::FSequence Upgrade;
        const auto Why=ACEAutoQuest::Palenqual::Plan(Upgrade,Quest.ProducedItem(),A.SelectedFetishes,Stock,Level,A.Stamps,UnixNow);
        if(!Why.IsEmpty())return Why;
    }
    if(Quest.Research())
    {
        ACEAutoQuest::FSequence Seq;
        const auto Books=ACEAutoQuest::QuestStock(C);
        // A duplicate copy can cost the player the book. Do not infer
        // outstanding credit from an unanswered quest list.
        if((A.Unsupported||!A.Received)&&(Books.Contains(37614)||Books.Contains(37615)||Books.Contains(37616)))
            return TEXT("Refresh timers to verify which books Jondor already copied");
        Seq.Plan(Index,0,Books,Here.CellId,A.Stamps.FindRef(TEXT("jondorturnin")).Count);
        if(!Seq.Error.IsEmpty())return Seq.Error;
        if(!Seq.Current())return TEXT("All manifestos credited. Refresh timers.");
        const auto Now=FDateTime::UtcNow().ToUnixTimestamp();
        if(Seq.NeedsSpirits)
        {
            const auto Why=A.Blocked(ACEAutoQuest::SpiritTask(),C->GetPlayerVitalsView().Level,Now);
            if(!Why.IsEmpty())return TEXT("Blight Spirit - ")+Why;
        }
        for(const auto& Task:Seq.Steps)
        {
            if(Task.Output==37619&&A.Stamps.FindRef(TEXT("temoscepterwait")).Locked(Now))return TEXT("Kousu Temo is on cooldown");
            if(Task.Output==80302&&A.Stamps.FindRef(TEXT("jawaqheadwait")).Locked(Now))return TEXT("Jawaq ibn Janath is on cooldown");
        }
    }
    // A collected crest may already have become the key. Only check
    // outstanding pickups, using the same plan as the Complete button.
    if(!CheckOffer&&!Quest.Gates.IsEmpty())
        return ACEAutoQuest::CheckSteps(C,A,Index,0,Here.CellId);
    if(!CheckOffer&&Quest.Offers.Num()==1&&!Stock.WeaponId)
    {
        const auto* Stamp=A.Stamps.Find(Quest.PickupFlag());
        if(Stamp&&Stamp->Locked(FDateTime::UtcNow().ToUnixTimestamp())&&
            !ACEAutoQuest::FindOffering(C,Quest.Offers[0],Quest.HubCell!=0))
            return Quest.Offers[0].Item+TEXT(" pickup is on cooldown");
        if(Quest.GatherAll)for(const auto& Step:Quest.Contacts)
        {
            if(!Step.Input)continue;
            const auto* Timer=A.Stamps.Find(ACEAutoQuest::ComponentFlag(Step.Input));
            if(Timer&&Timer->Locked(FDateTime::UtcNow().ToUnixTimestamp())&&!ACEAutoQuest::Ingredient(C,Step.Input))
                return ACEAutoQuest::ComponentName(Step.Input)+TEXT(" pickup is on cooldown");
        }
        // A linked turn-in needs the producer's timer only if the player
        // still needs to earn the intermediate reward.
        if(Quest.SourceNPC)
        {
            const int32 IndexOfSource=Quest.Preparation(0);
            if(IndexOfSource==INDEX_NONE)return TEXT("No verified item source");
            const auto& Source=ACEAutoQuest::Catalog()[IndexOfSource];
            const auto Now=FDateTime::UtcNow().ToUnixTimestamp();
            const FString Why=A.Blocked(IndexOfSource,C->GetPlayerVitalsView().Level,Now);
            const auto* Pickup=A.Stamps.Find(Source.PickupFlag());
            if((!Why.IsEmpty()||(Pickup&&Pickup->Locked(Now)))&&
                !ACEAutoQuest::FindOffering(C,Quest.Offers[0],false))
            {
                if(!Why.IsEmpty())return Source.Contact+TEXT(" - ")+Why;
                if(!Source.Offers.IsEmpty()&&!ACEAutoQuest::FindOffering(C,Source.Offers[0],false))
                    return Source.Offers[0].Item+TEXT(" pickup is on cooldown");
            }
        }
    }
    if(Quest.NPC!=9056&&!Quest.StartArea.IsEmpty())
    {
        const auto Point=ACEWaypoint::Coordinates(Here);
        const auto& Areas=ACEWaypointAtlas::MapRegions();
        if(ACEWaypointAtlas::RegionAt(Point,Areas)!=ACEWaypointAtlas::RegionAt(Quest.Meeting,Areas)||
            ACEAutoQuest::Meters(Point,Quest.Meeting)>1500.)
            return TEXT("Start in ")+Quest.StartArea;
    }
    if(CheckOffer&&!Quest.Offers.IsEmpty()&&!Stock.WeaponId)
    {
        if(!Quest.Offers.IsValidIndex(OfferIndex))return TEXT("Choose a turn-in first");
        const auto Choice=ACEAutoQuest::ResolveChoice(C,Index,OfferIndex);
        const auto& Route=ACEAutoQuest::Catalog()[Choice.Index];
        const auto& Offer=Route.Offers[Choice.Offer];
        if(Route.GatherAll||Route.NPC==9056||!ACEAutoQuest::FindOffering(C,Offer,Route.HubCell!=0))
        {
            const int32 Stage=Route.Preparation(Choice.Offer);
            if(Stage!=INDEX_NONE)
            {
                const FString Reason=A.Blocked(Stage,C->GetPlayerVitalsView().Level,FDateTime::UtcNow().ToUnixTimestamp());
                if(!Reason.IsEmpty())return Reason;
            }
            const auto& Hunt=Stage==INDEX_NONE?Route:ACEAutoQuest::Catalog()[Stage];
            if(Stage==INDEX_NONE||(!Hunt.Offers.IsEmpty()&&!ACEAutoQuest::FindOffering(C,Hunt.Offers[0],false)))
            {
                const auto Why=ACEAutoQuest::CheckSteps(C,A,Stage!=INDEX_NONE?Stage:Choice.Index,
                    Stage!=INDEX_NONE?0:Choice.Offer,Here.CellId);
                if(!Why.IsEmpty())return Why;
            }
        }
    }
    if(!ACEAutoQuest::CanTravelTo(Here.CellId))
    {
        const auto* Site=Quest.Offers.IsValidIndex(OfferIndex)?
            ACEAutoQuest::CollectionSite(Quest.Offers[OfferIndex].WCID):nullptr;
        auto* Terrain=GetGameInstance()->GetSubsystem<UACEDatSubsystem>();
        if(!ACEAutoQuest::InCollection(Here.CellId)&&(!Site||!Site->Contains(Here.CellId))&&(!Terrain||uint16(Here.CellId)<256||!Terrain->IsBuildingInteriorEnvCell(Here.CellId,100.f)))
            return TEXT("Start outdoors, in a building, in Town Network or in Facility Hub");
    }
    if(C->IsInPortalSpace())return TEXT("Wait until portal travel finishes");
    if(ACEOlthoi::IsHeritage(C->GetPlayerVitalsView().HeritageGroup))return TEXT("Quest dialogue unavailable to Olthoi");
    if(auto P=Find(TEXT("ucm"));!P||!P->Enabled||!P->bBundledUCM)return TEXT("Enable the official UCM in Plugin Manager");
    for(const auto& P:Plugins)
        if(P->Running&&!P->LocalService&&!P->Companion&&
            !(Series&&A.Running&&ACEAutoQuest::SeriesFor(A.Selected)==Series&&P->Id==TEXT("ucm")))
            return TEXT("Stop ")+P->Id+TEXT(" first");
    return {};
}

static void SetUpQuestRun(FACEAutoQuestState& A,UACEClientSubsystem* C,const FACEPosition& Position)
{
    using namespace ACEAutoQuest;
    const auto* Series=SeriesFor(A.Selected);
    FChoice Pick{A.Selected,A.SelectedOffer};
    if(Series)
    {
        const int32 Step=A.NextStep(*Series);
        if(!Series->Steps.IsValidIndex(Step)){A.Status=A.Progress(*Series);return;}
        Pick=SeriesChoice(C,Series->Steps[Step]);
    }
    const int32 Index=Pick.Index;
    const auto Choice=ResolveChoice(C,Index,Pick.Offer);
    // Keep one NPC subscription and UCM session across all assignments.
    const auto Dialogue=A.Run.Dialogue;
    const auto Revision=A.Run.Revision;
    A.Run={};A.Run.Dialogue=Dialogue;A.Run.Revision=Revision;
    A.Run.Index=Choice.Index;A.Run.Offer=Choice.Offer;
    const auto& Selected=Catalog()[Choice.Index];
    if(const int32 Stage=Selected.Preparation(Choice.Offer);Stage!=INDEX_NONE&&
        !FindOffering(C,Selected.Offers[Choice.Offer],Selected.HubCell!=0))
    {
        A.Run.Followup=Choice.Index;A.Run.FinalChoice=Choice.Offer;
        A.Run.Index=Stage;A.Run.Offer=0;
    }
    if(Selected.Research())
    {
        A.Run.Sequence.Plan(Index,0,QuestStock(C),Position.CellId,A.Stamps.FindRef(TEXT("jondorturnin")).Count);
        if(A.Run.Sequence.NeedsSpirits)
        {
            A.Run.Followup=Index;
            A.Run.Index=SpiritTask();
            A.Run.Sequence={};
        }
    }
    const auto& Q=Catalog()[A.Run.Index];
    if(Q.PalenqualWeapon())A.Run.Fetishes=A.SelectedFetishes;
    const auto Stock=A.Run.Fetishes?A.WeaponStock(Q.ProducedItem()):Palenqual::FStock{};
    if(Stock.WeaponId)
    {
        A.Status=Palenqual::Plan(A.Run.Sequence,Q.ProducedItem(),A.Run.Fetishes,Stock,
            C->GetPlayerVitalsView().Level,A.Stamps,FDateTime::UtcNow().ToUnixTimestamp());
        if(!A.Status.IsEmpty())return;
    }
    else if(!Q.Offers.IsEmpty())
    {
        A.Run.ItemGuid=FindOffering(C,Q.Offers[A.Run.Offer],Q.HubCell!=0);
        if(Q.GatherAll||!A.Run.ItemGuid||Q.NPC==9056)
        {
            A.Run.Sequence.Plan(A.Run.Index,A.Run.Offer,DeliveryStock(C,A,Q),Position.CellId);
            if(Q.FullSet||A.Run.Sequence.Current())A.Run.ItemGuid=0;
        }
        if(Q.TrophyHunt()&&!Q.Prerequisite.IsEmpty()&&A.Run.ItemGuid&&A.Received)
        {
            const auto* Credit=A.Stamps.Find(Q.Prerequisite);
            if(!Credit||!Credit->Locked(FDateTime::UtcNow().ToUnixTimestamp()))
            {A.Status=TEXT("Missing current kill credit. Check the trophy and refresh timers.");return;}
        }
    }
    A.Run.AllowGems=A.AllowGems;A.Run.AllowRescue=A.AllowRescue;
    A.Run.Started=FPlatformTime::Seconds();
    EPhase First=Q.Offers.IsEmpty()?EPhase::Meet:(A.Run.ItemGuid?EPhase::Return:EPhase::Hunt);
    // ACE creates the kill counter at acceptance, even before the first
    // kill. Never infer this from a cached reward or another task's count.
    if(const auto* Stamp=A.Stamps.Find(Q.Counter);!Q.Counter.IsEmpty()&&A.Received>=A.Requested&&
        A.Requested&&Stamp&&Stamp->Max==Q.Required&&Stamp->Count>=0&&Stamp->Count<=Q.Required)
    {
        A.Run.Kills=Stamp->Count;
        First=Stamp->Count==Q.Required?EPhase::Return:EPhase::Hunt;
        const auto Here=ACEWaypoint::Coordinates(Position);
        for(int I=1;I<Q.Patrol.Num();++I)
            if(Meters(Here,Q.Patrol[I])<Meters(Here,Q.Patrol[A.Run.Patrol]))A.Run.Patrol=I;
    }
    if(Q.Research())First=EPhase::Hunt;
    if(First==EPhase::Meet&&!Q.Contacts.IsEmpty()&&A.Stamps.FindRef(Q.Prerequisite).Count<1)
    {
        A.Run.Sequence.Plan(A.Run.Index,A.Run.Offer,{},Position.CellId);
        if(A.Run.Sequence.Current())First=EPhase::Hunt;
    }
    if(!A.Run.Sequence.Error.IsEmpty()){A.Status=A.Run.Sequence.Error;return;}
    A.Run.Change(First,A.Run.Started);
}

void UACEPluginSubsystem::BeginAutoQuest(int32 Index)
{
    using namespace ACEAutoQuest;
    const auto Panel=Find(TEXT("autoquest"));
    if(!Panel||!Panel->Enabled||!AutoQuest||AutoQuest->Running)return;
    auto& A=*AutoQuest;
    A.Status=AutoQuestRestriction(Index);
    if(!A.Status.IsEmpty())return;
    auto* C=GetGameInstance()->GetSubsystem<UACEClientSubsystem>();
    A.LoadPortalLinks(UserDirectory());
    A.Selected=Index;
    SetUpQuestRun(A,C,WaypointPlayerPosition());
    if(!A.Status.IsEmpty())return;
    A.Running=true;
    if(!Start(TEXT("ucm"))){A.Finish(TEXT("Unable to start UCM. ")+Notice);return;}
    A.Status=TEXT("Planning from the current position...");
    const TWeakPtr<FACEAutoQuestState> Weak=AutoQuest;
    A.Run.Dialogue=A.Session.Pin()->OnNPCSpeech.AddWeakLambda(this,[Weak](int32 Guid,const FString& Message)
    {
        auto State=Weak.Pin();
        if(!State||!State->Running||!Guid||State->Run.Speaker!=Guid)return;
        const auto* Step=State->Run.Sequence.Current();
        const FString Speaker=Step&&Step->Contact?FString(Step->Contact->Name):ACEAutoQuest::Catalog()[State->Run.Index].Contact;
        State->Observe(Message,Speaker,ACEChatMessageType::Tell,FPlatformTime::Seconds());
    });
}

bool UACEPluginSubsystem::PrepareAutoQuest(const TSharedPtr<FJsonObject>& SnapshotData,
    const TSharedPtr<FJsonObject>& Profile,TSharedPtr<FJsonObject>& Intent)
{
    using namespace ACEAutoQuest;
    auto& A=*AutoQuest;auto& Run=A.Run;
    const auto& Q=Catalog()[Run.Index];
    auto* C=GetGameInstance()->GetSubsystem<UACEClientSubsystem>();
    auto Session=A.Session.Pin();
    const auto Now=FPlatformTime::Seconds();
    const int64 UnixNow=FDateTime::UtcNow().ToUnixTimestamp();
    auto Halt=[&](const FString& Message){A.Status=Message;return false;};
    if(!Session||Session!=C->GetSession()||Run.Failed)return false;
    if(Now-Run.Started>7200.)return Halt(TEXT("Quest stopped after two hours without a confirmed reward."));
#if !UE_BUILD_SHIPPING
    // Keep a live test's original deadline across client rebuilds and logins.
    static const int64 TestDeadline=[]()
    {
        int64 Deadline=0;
        if(FParse::Param(FCommandLine::Get(),TEXT("TraceAutoQuest")))
            FParse::Value(FCommandLine::Get(),TEXT("AutoQuestStopUnix="),Deadline);
        return Deadline;
    }();
    if(TestDeadline>0&&UnixNow>=TestDeadline)return Halt(TEXT("Live hunt time limit reached."));
#endif
    if(Run.Patrolling&&Run.Teleport!=INDEX_NONE&&Run.Teleport!=C->GetTeleportSeq())
        return Halt(TEXT("Left the search area by teleport. Restart the quest from the new location."));
    if(C->IsInPortalSpace()||(Run.Teleport!=INDEX_NONE&&Run.Teleport!=C->GetTeleportSeq()))Run.Defense={};
    if(C->IsInPortalSpace()){Intent=MakeShared<FJsonObject>();return true;}
    const FACEPosition Position=WaypointPlayerPosition();
    auto* Terrain=GetGameInstance()->GetSubsystem<UACEDatSubsystem>();
    Run.Portals.Refresh(Position,Session->GetWorldObjects(),Terrain);
    auto Building=[&](uint32 Id){return uint16(Id)>=256&&!IsHub(Id)&&Terrain&&Terrain->IsBuildingInteriorEnvCell(Id,100.f);};
    const FVector2D Here=ACEWaypoint::Coordinates(Position);
    Run.SearchPosition=Here;
    // Check the actual approach before the rare wait or ordinary quest
    // policy can suppress combat. UCM releases only its own pending Use.
    if((Run.LootCorpse||Run.Rares.Corpse)&&(!Run.Rares.Deadline||Now<Run.Rares.Deadline)&&
       Run.DefendLoot(Q,*SnapshotData,*Profile,Session->GetLastAttackerGuid(),Now-Session->GetLastAttackerTimeSeconds(),Now))
    {
        MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
        A.Status=TEXT("Clearing the way to the corpse");
        return true;
    }
    bool Approaching=false;
    if(SnapshotData->TryGetBoolField(TEXT("loot_approaching"),Approaching)&&Approaching)
    {
        // The original Use is still in progress. Do not enqueue another
        // one, appraise a new kill or advance the quest while walking.
        Intent=MakeShared<FJsonObject>();
        return true;
    }
    // Resolve a rare before quest item filtering, turn-in or travel. Use
    // UCM's existing appraisal, approach, inventory and action receipt paths.
    const bool HadRare=Run.Rares.Corpse!=0;
    if(!Run.Rares.Decide(*SnapshotData,Now,Intent,A.Status))return false;
    if(HadRare&&!Run.Rares.Corpse&&Run.Overland)
    {
        Run.ApproachPlanned=false;Run.Gallery.Reset();Run.Walk.Reset();Run.Best=MAX_dbl;
    }
    if(Intent)
    {
        MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
        return true;
    }
    auto& Seq=Run.Sequence;
    if(!Seq.Error.IsEmpty())return Halt(Seq.Error);
    const auto& HubQuest=Catalog().IsValidIndex(Run.Followup)&&Catalog()[Run.Followup].HubCell?Catalog()[Run.Followup]:Q;
    auto Hold=[&]()
    {
        MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
        Intent=MakeShared<FJsonObject>();return true;
    };
    auto ContinueSeries=[&](const FQuestSeries& Series,const FString& Message)
    {
        if(A.NextStep(Series)==INDEX_NONE)return Halt(A.Progress(Series));
        A.Status=AutoQuestRestriction(A.Selected);
        if(!A.Status.IsEmpty())return false;
        SetUpQuestRun(A,C,Position);
        if(!A.Status.IsEmpty())return false;
        A.Status=Message+TEXT(" Planning the next assignment...");
        return Hold();
    };
    if(Run.PriorHubReward)
    {
        A.FlushRewards(UserDirectory());
        const FString Message=HubQuest.DisplayName()+TEXT(" was already completed.");
        if(const auto* Series=SeriesFor(A.Selected))return ContinueSeries(*Series,Message);
        return Halt(Message);
    }
    // The Warden stamps portal access separately from the reward. A prerequisite
    // exchange can temporarily replace the selected quest in Run.Index.
    if(HubQuest.HubCell&&(uint32(Position.CellId)>>16)==0x8a02&&Run.Phase==EPhase::Hunt&&
        !Run.WaitingForPortal&&!Run.WaitingForGateway&&!Seq.Pending&&!Run.Sent&&
        !A.Stamps.FindRef(HubQuest.Access).Locked(UnixNow)&&
        (!Seq.Current()||Seq.Current()->Contact!=&HubQuest.Briefing))
    {
        Seq.Steps.Insert(FTask{ETask::Visit,0,1,0,HubQuest.NPC,INDEX_NONE,0,&HubQuest.Briefing},Seq.Cursor);
        Seq.Destination={};Seq.Objective={};Run.Change(EPhase::Hunt,Now);
    }
    Run.LocateHive(Position,Session->GetWorldObjects(),Now);
    const FTask* Task=Seq.Current();
    const uint32 Block=uint32(Position.CellId)>>16;
    const bool Trial=IsTrial(Position.CellId);
    const bool InDungeon=InCollection(Position.CellId);
    const auto* Final=Q.Offers.IsValidIndex(Run.Offer)?&Q.Offers[Run.Offer]:nullptr;
    const bool IsTower=!Q.Gates.IsEmpty();
    const bool Crest=IsTower&&Task&&Task->Output==25977;
    const bool Boss=IsTower&&Task&&Task->Kind==ETask::Collect&&Tower::Tassel(Task->Output);
    const bool Briefing=Task&&Task->Contact==&HubQuest.Briefing;
    const FGateStep* Gate=nullptr;
    if(Task&&Task->Kind==ETask::Gate)
    {
        Gate=Task->Mechanism;
        if(!Gate&&Q.Gates.IsValidIndex(Task->Target))Gate=&Q.Gates[Task->Target];
        if(!Gate)return Halt(TEXT("Missing quest gate definition."));
    }
    if(Gate&&IsTower)Run.GateIndex=Task->Target;
    bool SnapshotReady=true,SnapshotBusy=false;
    SnapshotData->TryGetBoolField(TEXT("busy"),SnapshotBusy);
    SnapshotData->TryGetBoolField(TEXT("ready"),SnapshotReady);
    const bool CanAct=!C->IsUseBusy()&&!SnapshotBusy&&SnapshotReady;
    auto DefendHere=[&]()
    {
        const uint32 Attacker=Session->GetLastAttackerGuid();
        if(!DefendAtContact(Q,Run,*SnapshotData,*Profile,Attacker,Now-Session->GetLastAttackerTimeSeconds()))return false;
        MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
        if(!A.Status.EndsWith(TEXT(" • Defending")))A.Status+=TEXT(" • Defending");
        Intent.Reset(); // Let UCM act on the restricted snapshot.
        return true;
    };
    auto RecordPickup=[&](uint32 Item)
    {
        const auto Key=ComponentFlag(Item);
        if(Key.IsEmpty())return;
        auto& Stamp=A.Stamps.FindOrAdd(Key,FStamp{0,-1,0,PickupDelay(Item)});
        if(Stamp.Locked(UnixNow))return;
        Stamp.Last=UnixNow;++Stamp.Count;
        SaveRewards(CachePath(UserDirectory(),A),A);
    };
    auto Advance=[&]()
    {
        if(Seq.FinishedWeapon)
        {
            if(Task->Kind==ETask::Exchange)
            {
                const auto* B=Palenqual::ForRubble(Task->Source);
                A.Stamps.Add(B->Timer,FStamp{1,-1,UnixNow,72000});
                SaveRewards(CachePath(UserDirectory(),A),A);
            }
            if(Task->Kind==ETask::Combine)
            {
                if(Task->Output==Seq.FinishedWeapon)
                {
                    Run.Reward=true;
                    return Halt(Q.Name+TEXT(" complete. All three selected fetishes are attached."));
                }
                const auto Stock=A.WeaponStock(Q.ProducedItem());
                if(Stock.Ambiguous||Stock.WeaponId!=Task->Output)return Halt(TEXT("Check the upgraded weapon in your pack."));
                Seq.WeaponGuid=Stock.Guid;
            }
        }
        if(Task->Kind==ETask::Exchange&&Catalog().IsValidIndex(Task->Quest))
        {
            const int32 Saved=Run.Index;
            Run.Index=Task->Quest;A.RecordReward(UnixNow);Run.Index=Saved;
            SaveRewards(CachePath(UserDirectory(),A),A);
        }
        if(Q.PetShop()&&Task->Contact&&Task->Target==33939&&Task->Source)
        {
            if(Task->Output==33930)
            {
                A.Stamps.Remove(TEXT("petshopquestcounter"));
                A.Stamps.Remove(TEXT("petshopquestacquired"));
                RecordPickup(33930);
            }
            else ++A.Stamps.FindOrAdd(TEXT("petshopquestcounter")).Count;
        }
        if(Q.Research()&&Task->Contact)
        {
            if(Task->Output==37619||Task->Output==80302)
            {
                const FString Flag=Task->Output==37619?TEXT("temoscepterwait"):TEXT("jawaqheadwait");
                auto& Timer=A.Stamps.FindOrAdd(Flag,FStamp{0,-1,0,72000});
                ++Timer.Count;Timer.Last=UnixNow;
                SaveRewards(CachePath(UserDirectory(),A),A);
            }
            if(Task->Target==37610&&Task->Source>=37614&&Task->Source<=37616)
            {
                auto& Bits=A.Stamps.FindOrAdd(TEXT("jondorturnin")).Count;
                Bits|=1<<(Task->Source-37614);
                if(Bits==7){A.Stamps.Remove(TEXT("jondorturnin"));Run.Reward=true;}
            }
        }
        const bool Intro=!Briefing&&Task->Contact&&!Task->Output&&Q.Offers.IsEmpty()&&!Q.Research();
        if(Intro&&!Q.Prerequisite.IsEmpty())A.Stamps.Add(Q.Prerequisite,FStamp{1,1,UnixNow,0});
        if(Briefing)A.Stamps.Add(HubQuest.Access,FStamp{1,1,UnixNow,0});
        if(Seq.Destination.SpawnNPC){Run.SightId=Run.SightRoom=0;Run.DeferredSightings.Reset();}
        Seq.Advance();
        if(Seq.FinishedWeapon||Run.SearchTarget){Run.ResetSearch();Run.SightId=0;Run.Defense={};}
        Run.Change(Intro&&!Seq.Current()?EPhase::Meet:EPhase::Hunt,Now);Run.Patrol=0;Run.Teleport=INDEX_NONE;Run.ItemGuid=0;
        Run.Avoid.Reset();Run.Tried.Reset();Run.KeyUsed=Run.Inspected=0;
        return Hold();
    };
    // Every interaction that can initiate an automatic approach shares
    // the same clearance test. A detour is not an interaction receipt.
    auto RedirectInteraction=[&](int32 Id)
    {
        const auto* Object=C->FindWorldObject(Id);
        return Object&&Object->bHasPosition&&!Object->ContainerId&&!Object->WielderId&&
            Run.Portals.Redirect(Position,Object->Position,Terrain,Now,Intent);
    };
    auto Action=[&](const TCHAR* Verb,int32 Source,int32 Target=0)
    {
        Hold();
        if(!CanAct||Now<Seq.NextUse||Now<Run.TravelReadyAt)return false;
        if(FCString::Strcmp(Verb,TEXT("identify"))!=0&&RedirectInteraction(Target?Target:Source))return false;
        Intent->SetStringField(TEXT("action"),Verb);
        Intent->SetNumberField(TEXT("item"),uint32(Source));
        if(Target)Intent->SetNumberField(TEXT("target"),uint32(Target));
        Intent->SetStringField(TEXT("status"),A.Status);
        Seq.NextUse=Now+2.;
        return true;
    };
    auto SendTask=[&](int32 Source,int32 Target,const TCHAR* Verb)
    {
        if(!Session->GetConfirmations().IsEmpty())return Halt(TEXT("Another confirmation is pending. No action taken."));
        if(!Action(Verb,Source,Target))return true;
        Seq.Pending=Now;Seq.SourceGuid=Source;Seq.TargetGuid=Target;
        if(Task->Kind==ETask::Visit)Run.Speaker=Source;
        else if(Task->Contact)Run.Speaker=Target;
        if(Task->Source)Seq.Before=Quantity(C,Task->Source);
        if((Seq.FinishedWeapon||(Q.GatherAll&&Task->Contact))&&Task->Output)Run.ResultBefore=Quantity(C,Task->Output);
        if(Task->Kind==ETask::Exchange||Task->Kind==ETask::EnterTrial)
            Intent->SetNumberField(TEXT("amount"),1);
        if(Task->Kind==ETask::Purchase)
        {
            Intent->SetNumberField(TEXT("vendor"),uint32(Target));
            Intent->SetNumberField(TEXT("count"),1);
        }
        return true;
    };
    if(Run.NetworkCell&&Run.Plan.IsEmpty()&&Now<Run.RetryPath)return Hold();
    if(Run.JumpAt)
    {
        bool Airborne=false;SnapshotData->TryGetBoolField(TEXT("jumping"),Airborne);
        if(Now-Run.JumpAt>9.)return Halt(TEXT("Jump timed out. No further jumps sent."));
        if(Airborne||Now-Run.JumpAt<.6)return Hold();
        if(FVector::Distance(Position.Location,Run.Landing)>(IsTower?1.5:2.5))
        {
            if(!IsTower&&Run.RecoverLanding(Position,Now))
            {
                A.Status=TEXT("Rechecking the route from the landing.");
                return Hold();
            }
            return Halt(TEXT("Missed the landing. No further jumps sent."));
        }
        Run.JumpAt=0;
        if(Run.Gallery.Num()>=2)
        {
            Run.Gallery.RemoveAt(0,2);Run.Walk.Reset();Run.Best=MAX_dbl;Run.LastProgress=Now;
        }
        else Run.Change(Run.Phase,Now);
    }
    if(!Task&&Seq.FinishedWeapon)return Halt(TEXT("Palenqual assembly incomplete. Check the weapon in your pack."));
    if(!Task&&Q.FullSet)
    {
        const uint32 Coat=Final->WCID;
        if(!Quantity(C,Coat)||!Quantity(C,Coat+3)||!Quantity(C,Coat+6))
            return Halt(TEXT("Armor set incomplete. Check the crafting results."));
        return Halt(Q.DisplayName()+TEXT(" complete. Verified coat, girth and leggings in ")+Final->Item+TEXT("."));
    }
    if(Task)
    {
        const auto Kind=Task->Kind;
        const auto Item=Task->Output;
        if(Seq.Objective.Item.IsEmpty())
        {
            Seq.Objective={Item,ComponentName(Item),0,{}};
            if(const auto* Found=CollectionSite(Item,Task->Camp))Seq.Destination=*Found;
            if(Kind==ETask::ExitTrial)
            {
                Seq.Destination=TrialExit(Task->Source,Position.CellId);
                Seq.Objective.Item=TEXT("Surface Portal");
            }
            if(Kind==ETask::Exchange||Kind==ETask::EnterTrial||Kind==ETask::Visit)
            {
                Seq.Destination.Outside=Q.Meeting;
                Seq.Destination.Point.Z=Q.NPC==9056?240.:12.;
                Seq.Objective.Item=Q.Contact;
                if(Task->Contact)
                {
                    const auto& Step=*Task->Contact;
                    Seq.Destination.Outside=Map(Step.Cell>>16,Step.Point.X,Step.Point.Y);
                    Seq.Destination.Point=Step.Point;
                    Seq.Objective.Item=Step.Name;
                }
                else if(Task->Target==5024)
                {
                    Seq.Destination.Outside=Map(0xc274,107.947,81.3866);
                    Seq.Destination.Cell=0xc2740103;
                    Seq.Destination.Point={107.947,81.3866,24.005};
                    Seq.Objective.Item=TEXT("Raxanza Folthid");
                }
            }
            if(Task->Mechanism)
            {
                const auto* Route=Final?CollectionSite(Final->WCID):nullptr;
                if(!Gate||!Route)return Halt(TEXT("Missing dungeon for this mechanism."));
                Seq.Destination=*Route;
                Seq.Destination.Cell=Gate->Cell;
                Seq.Destination.Point=FVector(Gate->Point,Gate->Floor);
                Seq.Destination.Creature=Seq.Destination.Chest=0;
                Seq.Objective.Item=Gate->Name;
            }
            if(IsTower)
            {
                Seq.Destination=Tower::Site(Q,*Task);
                if(Gate)Seq.Objective.Item=Gate->Name;
                else if(Task->Contact)Seq.Objective.Item=Task->Contact->Name;
                else if(!Item)Seq.Objective.Item=Seq.Destination.Entrance;
            }
        }
        A.Status=FString::Printf(TEXT("Step %d/%d • %s"),Seq.Cursor+1,Seq.Steps.Num(),*Seq.Objective.Item);
        if(Seq.FinishedWeapon)
        {
            if(Kind==ETask::Collect)A.Status+=FString(TEXT(" • "))+Seq.Destination.Entrance;
            if(Kind==ETask::Exchange)A.Status+=TEXT(" • ")+ComponentName(Item);
            if(!Seq.Pending)
            {
                const auto Stock=A.WeaponStock(Q.ProducedItem());
                if(!Stock.Guid||Stock.Guid!=Seq.WeaponGuid||Stock.Ambiguous)
                    return Halt(TEXT("Selected weapon changed or unavailable. Check your packs."));
            }
        }
        if(Kind==ETask::EnterTrial&&Trial)return Advance();
        if(Kind==ETask::ExitTrial&&Block==0xbc11)return Advance();
        if(Kind==ETask::Visit&&!Item&&Seq.Pending&&Seq.Confirmed)return Advance();
        if(Kind==ETask::Approach&&(IsTower?Tower::AtStop(*Task,Seq.Destination,Position.CellId,Position.Location):
            Position.CellId==Seq.Destination.Cell&&FVector::Distance(Position.Location,Seq.Destination.Point)<3.))return Advance();
        bool Received=Item&&Quantity(C,Item)>=Task->Count&&Ingredient(C,Item);
        if(Seq.FinishedWeapon&&Kind!=ETask::Collect)
        {
            // A preexisting final weapon is not a receipt. Some shards
            // retain finished equipment, so it need not be a usable input.
            Received=Seq.Pending&&Quantity(C,Item)>Run.ResultBefore&&(Item==Seq.FinishedWeapon||Ingredient(C,Item));
        }
        if(Task->Contact)
        {
            // A reply can precede item removal or creation on the network.
            // Larinne sends four separate objects on the first interaction.
            if(Q.PetShop()&&Kind==ETask::Visit)
                Received=Received&&Ingredient(C,33927)&&Ingredient(C,33928)&&Ingredient(C,33929);
            // The cowl and other equipment rewards may be retained on
            // creation. They are receipts, never inputs to a later trade.
            if(IsTower&&Task->Target==Q.NPC&&Item&&Seq.Pending)Received=Quantity(C,Item)>Run.ResultBefore;
            const bool Returned=Item&&Item==Task->Source;
            if(Q.GatherAll&&Item&&Seq.Pending)Received=Received&&Quantity(C,Item)>Run.ResultBefore;
            if(Seq.Pending&&Seq.Confirmed&&(!Item||Received)&&(!Task->Source||Returned||Quantity(C,Task->Source)<Seq.Before))
                return Advance();
        }
        if(Kind==ETask::Collect&&((Run.Sent&&!Run.WaitingForPortal&&!Run.WaitingForGateway&&Quantity(C,Item)>Seq.Before)||(Received&&Seq.Destination.Creature)))
        {
            RecordPickup(Item);
            Run.Sent=0;Run.LastProgress=Now;
        }
        // Result creation and input removal arrive independently. Some servers
        // reuse the old target GUID for the newly crafted item.
        const auto* Previous=Kind==ETask::Combine&&Seq.Pending?C->FindWorldObject(Seq.TargetGuid):nullptr;
        const bool TargetRemains=Previous&&Previous->WeenieClassId==Task->Target&&C->IsOwnedInventoryItem(*Previous);
        if(Received&&Kind!=ETask::Approach&&!Task->Contact&&!TargetRemains&&(!Seq.Pending||!Task->Source||Quantity(C,Task->Source)<Seq.Before))return Advance();
        if(Seq.Pending)
        {
            const auto Prompts=Session->GetConfirmations();
            if(Kind==ETask::Combine&&Seq.CombineBusy)
            {
                if(!Prompts.IsEmpty()||Seq.Confirmed||Seq.BusyRetries>=2)
                    return Halt(TEXT("Combine rejected as busy. Check the ingredients and pending prompts."));
                if(!CanAct||Now<Seq.NextUse)return Hold();
                if(Received||!TargetRemains||Quantity(C,Task->Source)!=Seq.Before||
                    Ingredient(C,Task->Source)!=Seq.SourceGuid||Ingredient(C,Task->Target)!=Seq.TargetGuid)
                    return Halt(TEXT("Craft inputs changed after a busy response. No retry sent."));
                Seq.CombineBusy=false;
                ++Seq.BusyRetries;
                return SendTask(Seq.SourceGuid,Seq.TargetGuid,TEXT("apply_item"));
            }
            if(!Prompts.IsEmpty())
            {
                if(Kind!=ETask::Combine||Prompts.Num()!=1||Prompts[0].Type!=5||
                   !C->FindWorldObject(Seq.SourceGuid)||!C->FindWorldObject(Seq.TargetGuid))
                    return Halt(TEXT("Unexpected confirmation interrupted the quest."));
                if(!Seq.Confirmed)
                {
                    const auto Policy=Find(TEXT("ucm"));
                    if(!Policy||!Policy->Permissions.Contains(TEXT("confirm"))||
                       Ingredient(C,Task->Source)!=Seq.SourceGuid||Ingredient(C,Task->Target)!=Seq.TargetGuid)
                        return Halt(TEXT("Craft inputs changed or confirmation unavailable."));
                    Seq.Confirmed=true;
                    Session->RespondToConfirmation(Prompts[0].Type,Prompts[0].Context,true);
                }
            }
            // On a failed kindling ACE consumes the stone and returns an
            // unkindled piece. Rebuild from actual stock, never apply to Exarch.
            if(Kind==ETask::Combine&&Q.FullSet&&Task->Source>=9076&&Task->Source<=9078&&
                Now-Seq.Pending>5.&&!Received&&CanAct&&Quantity(C,Task->Source)<Seq.Before)
            {
                const uint32 Raw=9094+(Item-(Item<9082?9032:9082))/3;
                if(Ingredient(C,Raw))
                {
                    const int32 Failures=Seq.Retries+1;
                    if(Failures>6)return Halt(TEXT("Kindling failed repeatedly. Check War Magic before retrying."));
                    Seq.Plan(Run.Index,Run.Offer,QuestStock(C),Position.CellId);
                    Seq.Retries=Failures;Run.Change(EPhase::Hunt,Now);Run.Tried.Reset();Run.Patrol=0;
                    return Hold();
                }
            }
            if(Now-Seq.Pending>30.)return Halt(A.Status+TEXT(" • Missing server confirmation. No duplicate action sent."));
            if(Kind==ETask::Visit||Kind==ETask::Exchange)
            {
                A.Status+=TEXT(" • Waiting for NPC reply");
                if(DefendHere())return true;
            }
            return Hold();
        }
        if(Kind==ETask::Combine)
        {
            const int32 Source=Ingredient(C,Task->Source),Target=Ingredient(C,Task->Target);
            if(!Source||!Target)return Halt(A.Status+TEXT(" • Missing available ingredients"));
            if(Seq.FinishedWeapon&&Target!=Seq.WeaponGuid)return Halt(TEXT("Palenqual weapon changed before assembly."));
            A.Status=TEXT("Combining ")+ComponentName(Task->Source)+TEXT(" with ")+ComponentName(Task->Target);
            return SendTask(Source,Target,TEXT("apply_item"));
        }
        if(Trial&&Kind==ETask::Collect)
        {
            if(Seq.Destination.Portal!=9110)return Halt(TEXT("Unexpected trial destination."));
            Seq.Destination.Cell=(Block<<16)|uint16(Seq.Destination.Cell);
        }
        if(Kind==ETask::Collect&&Seq.Destination.Portal==9110&&!Trial)return Halt(TEXT("Training grounds entry not confirmed."));
    }
    const bool Search=Task&&(Task->Output==9026||Task->Output==9098||(Task->Kind==ETask::Attune&&Block!=0x177b));
    int32 FoundObject=0;
    if(Crest&&!Run.Sent&&!Run.WaitingForPortal)
    {
        auto Next=Tower::CrestSearch(Run.Patrol);
        double Best=200.;
        for(const auto& Pair:Session->GetWorldObjects())
        {
            const auto& O=Pair.Value;
            if(O.WeenieClassId!=25957||Run.EmptyChests.Contains(Pair.Key)||!O.IsSelectableWorldObject()||!Outdoor(O.Position))continue;
            const double Distance=Meters(Here,ACEWaypoint::Coordinates(O.Position));
            if(Distance>=Best)continue;
            Next.Cell=O.Position.CellId;Next.Point=O.Position.Location;
            Next.Outside=ACEWaypoint::Coordinates(O.Position);
            Next.Chest=25957;Best=Distance;FoundObject=Pair.Key;
        }
        if(Next.Cell!=Seq.Destination.Cell||Meters(Next.Outside,Seq.Destination.Outside)>1.)
            Run.Change(EPhase::Hunt,Now);
        Seq.Destination=Next;
    }
    if(Search)
    {
        const uint32 Wanted=Task->Output==9026?9020:(Task->Output==9098?7980:9071);
        auto Next=Wilderness(Task->Output,Run.Patrol);
        double Best=200.;
        for(const auto& Pair:Session->GetWorldObjects())
        {
            const auto& O=Pair.Value;
            if(!O.IsSelectableWorldObject()||!Outdoor(O.Position)||O.bIsPlayer||
                (O.WeenieClassId!=Wanted&&!(Wanted==7980&&O.WeenieClassId==7979)))continue;
            const double Distance=Meters(Here,ACEWaypoint::Coordinates(O.Position));
            if(Distance>=Best)continue;
            Next.Cell=O.Position.CellId;Next.Point=O.Position.Location;Next.Outside=ACEWaypoint::Coordinates(O.Position);
            FoundObject=Pair.Key;
            if(Wanted==7980)Next.Creature=O.WeenieClassId;
            Best=Distance;
        }
        if(Best<200.&&!Run.WaitingForPortal&&Meters(Next.Outside,Seq.Destination.Outside)>5.)
            Run.Change(EPhase::Hunt,Now);
        Seq.Destination=Next;
    }
    if(Task&&Task->Kind==ETask::Attune&&Block==0x177b)
    {
        Seq.Destination={9042,0,TEXT("Strange Humming Crystal"),Map(0x177b,180,179.749),0,{},0x177b0040,{180,179.749,560},0};
    }
    const FOffer* Offer=Task?&Seq.Objective:Final;
    const auto* Site=Task?&Seq.Destination:(Offer?CollectionSite(Offer->WCID):nullptr);
    const FCollectionSite* NextSite=nullptr;
    if((!Task||(Q.GatherAll&&Task->Kind==ETask::Collect))&&Site&&Run.Phase==EPhase::Hunt)
    {
        Site=CollectionLeg(Site,Position.CellId,NextSite);
        if(!Site)return Halt(TEXT("Invalid dungeon portal sequence."));
    }
    const bool InsideSite=Site&&Site->Contains(Position.CellId);
    const auto* ExitHive=Seq.FinishedWeapon&&!InsideSite?Palenqual::Hive(Position.CellId):nullptr;
    const bool GatherRubble=Seq.FinishedWeapon&&Task&&Task->Kind==ETask::Collect;
    const bool FindHive=GatherRubble&&!InsideSite&&!ExitHive&&!Seq.HivePortal;
    const bool TradeRubble=Seq.FinishedWeapon&&Task&&Task->Kind==ETask::Exchange;
    // A package can supply an outdoor circuit for an intermediate objective.
    // The live object still owns interaction range, identification and receipt.
    const uint32 Survey=FindHive?Seq.Destination.Portal:((Crest||Search)?Task->Search:0);
    if(Survey&&ObjectiveSearch(Survey))
    {
        Run.SearchTarget=Survey;
        if(!Run.Sent&&!Run.WaitingForPortal&&!Run.WaitingForGateway&&Run.SearchObject!=FoundObject)
        {
            Run.SearchObject=FoundObject;
            Run.Change(EPhase::Hunt,Now);
        }
        if(!Run.SearchObject)Site=nullptr;
    }
    else if(Run.SearchTarget)
    {
        Run.ResetSearch();Run.Patrol=0;
    }
    if(FindHive)Site=nullptr;
    if(Q.Gates.IsEmpty()&&!InDungeon&&!CanTravelTo(Position.CellId)&&!Building(Position.CellId))
        return Halt(TEXT("Left the supported route. Restart outdoors."));
    Run.NetworkCell=(InDungeon||IsHub(Position.CellId))?Position.CellId:0;
    if(!Q.Offers.IsEmpty()&&!Offer)return Halt(TEXT("No turn-in selected."));
    const auto* Held=Run.ItemGuid?C->FindWorldObject(Run.ItemGuid):nullptr;
    // A shard may reuse the input GUID for the reward. Require the
    // selected result class, its quantity increase and the NPC reply.
    const bool Consumed=!Held||!C->IsOwnedInventoryItem(*Held)||FMath::Max(1,Held->StackSize)<Run.StackBefore||
        (Offer&&Offer->Result&&Offer->Result!=Offer->WCID&&Held->WeenieClassId==Offer->Result);
    if(Q.NPC==38045&&Run.Phase==EPhase::Confirm&&Consumed&&Offer&&Offer->Result&&Quantity(C,Offer->Result)>Run.ResultBefore)
        Run.Reward=true;
    if(Run.Reward&&(!Offer||Q.HubCell||(Consumed&&(!Offer->Result||Quantity(C,Offer->Result)>Run.ResultBefore)&&
        (!Offer->Bonus||Quantity(C,Offer->Bonus)>Run.BonusBefore))))
    {
        if(Run.Followup!=INDEX_NONE&&Q.KillReward&&!Ingredient(C,Q.KillReward))
        {
            if(Now-Run.Sent>25.)return Halt(ComponentName(Q.KillReward)+TEXT(" missing. Check your packs."));
            return Hold();
        }
        A.RecordReward(UnixNow);
        SaveRewards(CachePath(UserDirectory(),A),A);
        if(Run.Fetishes&&!Seq.FinishedWeapon)
        {
            const auto Stock=A.WeaponStock(Q.ProducedItem());
            if(Stock.WeaponId!=Q.ProducedItem())return Halt(TEXT("Base weapon received. Check your packs before upgrading."));
            const auto Why=Palenqual::Plan(Seq,Q.ProducedItem(),Run.Fetishes,Stock,
                C->GetPlayerVitalsView().Level,A.Stamps,UnixNow);
            if(!Why.IsEmpty())return Halt(Why);
            Run.Reward=false;Run.ItemGuid=0;Run.Patrol=0;Run.Teleport=INDEX_NONE;
            Run.Change(EPhase::Hunt,Now);Run.Avoid.Reset();Run.Tried.Reset();
            A.Status=TEXT("Base weapon received. Preparing the selected fetishes.");
            return Hold();
        }
        if(Run.Followup!=INDEX_NONE)
        {
            const auto& FinishQuest=Catalog()[Run.Followup];
            if(FinishQuest.Research())
            {
                Run.Index=Run.Followup;Run.Followup=INDEX_NONE;Run.Kills=0;Run.Reward=false;
                Run.Sequence.Plan(Run.Index,0,QuestStock(C),Position.CellId,A.Stamps.FindRef(TEXT("jondorturnin")).Count);
                Run.Change(EPhase::Hunt,Now);Run.Patrol=0;Run.Teleport=INDEX_NONE;
                Run.Tried.Reset();Run.Avoid.Reset();
                return Hold();
            }
            Run.ItemGuid=FindOffering(C,FinishQuest.Offers[Run.FinalChoice],FinishQuest.HubCell!=0);
            if(!Run.ItemGuid)return Halt(TEXT("Follow-up item unavailable after exchange."));
            Run.Index=Run.Followup;Run.Offer=Run.FinalChoice;Run.Followup=INDEX_NONE;
            Run.Sequence={};Run.Tried.Reset();Run.Avoid.Reset();Run.Teleport=INDEX_NONE;
            Run.Reward=false;Run.Change(EPhase::Return,Now);
            A.Status=TEXT("Taking ")+FinishQuest.Offers[Run.Offer].Item+TEXT(" to ")+FinishQuest.Contact;
            Intent=MakeShared<FJsonObject>();return true;
        }
        if(const auto* Series=SeriesFor(A.Selected))
            return ContinueSeries(*Series,Q.DisplayName()+TEXT(" confirmed."));
        return Halt(Q.DisplayName()+TEXT(" complete. Reward confirmed by ")+Q.Contact+TEXT("."));
    }
    if(Run.Phase==EPhase::Confirm)
    {
        if(Now-Run.Sent>25)return Halt(TEXT("Turn-in unconfirmed. Check inventory and NPC dialogue before retrying."));
        A.Status=TEXT("Waiting for reward confirmation from ")+Q.Contact;
        if(DefendHere())return true;
        Intent=MakeShared<FJsonObject>();return true;
    }
    if(!Seq.FinishedWeapon)
        if(const FString Reason=A.Blocked(Run.Index,C->GetPlayerVitalsView().Level,UnixNow);!Reason.IsEmpty())return Halt(Reason);
    if(!Task&&Offer&&Run.Phase==EPhase::Hunt)
    {
        Run.ItemGuid=FindOffering(C,*Offer,Q.HubCell!=0);
        if(Run.ItemGuid)
        {
            // UCM takes corpse drops without a ground pickup request. The
            // hunt starts only when there is no eligible item in the pack.
            if(!Q.GatherAll&&(Q.TrophyHunt()||(Site&&Site->Creature)||(Run.Sent&&!Run.WaitingForPortal&&Quantity(C,Offer->WCID)>Seq.Before)))
                RecordPickup(Offer->WCID);
            Run.Change(EPhase::Return,Now);
        }
    }
    if(Offer&&Run.Phase==EPhase::Return)
    {
        const auto* Item=C->FindWorldObject(Run.ItemGuid);
        if(!Item||!Eligible(C,*Item,*Offer,Q.HubCell!=0))
            return Halt(Offer->Item+TEXT(" unavailable. No item given."));
    }
    auto ConfigurePolicy=[&](bool Engage=true)
    {
        Configure(Q,Run,*Profile,Position.Location.Z,Engage);
        // The next scripted lock may be in a different dungeon. Keep UCM's
        // normal door handling along the way, including the NPC's front door.
        const auto* ManagedGate=Seq.UnseenGate?Seq.UnseenGate:Seq.Lever?Seq.Lever:(Gate&&Gate->KeyClass?Gate:nullptr);
        const TArray<TSharedPtr<FJsonValue>>* Objects=nullptr;
        if(ManagedGate&&SnapshotData->TryGetArrayField(TEXT("route_objects"),Objects))
        {
            auto RouteObjects=*Objects;
            if(RouteObjects.RemoveAll([&](const auto& Row)
            {
                const TSharedPtr<FJsonObject>* Entry=nullptr;
                double Id=0;
                return Row&&Row->TryGetObject(Entry)&&(*Entry)->TryGetNumberField(TEXT("id"),Id)&&Id==ManagedGate->GateId;
            }))SnapshotData->SetArrayField(TEXT("route_objects"),MoveTemp(RouteObjects));
        }
        if(IsTower||Run.NetworkCell)Profile->SetNumberField(TEXT("waypoint_radius"),.2);
        RuntimeRoute=MakeShared<FJsonObject>();
        RuntimeRoute->SetArrayField(TEXT("route"),Profile->GetArrayField(TEXT("route")));
        RuntimeRoute->SetStringField(TEXT("profile"),TEXT("Auto Quest"));
        SnapshotData->RemoveField(TEXT("route_visible"));SnapshotData->RemoveField(TEXT("route_visible_pending"));
        SnapshotData->RemoveField(TEXT("follow_portal"));
        return true;
    };
    // The roof has a hole, not a walkable connection to the portal floor.
    // Walk off the inner lip, then release movement until we actually land.
    if(IsTower&&Task&&Task->Kind==ETask::Approach&&Task->Target==Tower::Shaft&&Block==0x709d)
    {
        const double Center=FVector2D::Distance(FVector2D(Position.Location),{36.,36.});
        if(Center<3.2&&(Position.Location.Z>252.||Run.WaitingAtSpawn))
        {
            if(!Run.WaitingAtSpawn)Run.WaitingAtSpawn=Now;
            if(Now-Run.WaitingAtSpawn>15.)return Halt(TEXT("Tower shaft landing not confirmed."));
            if(Position.Location.Z<252.||Center<.35)return Hold();
            Run.Gallery.Reset();
            const auto Aim=Map(Block,36,36);
            if(!Run.Walk||Run.Walk.GetValue()!=Aim){Run.Walk=Aim;++Run.Revision;}
            return ConfigurePolicy(false);
        }
    }
    auto Use=[&](int32 Id,bool Give)
    {
        Intent=MakeShared<FJsonObject>();
        bool Busy=false,Ready=true;
        SnapshotData->TryGetBoolField(TEXT("busy"),Busy);
        SnapshotData->TryGetBoolField(TEXT("ready"),Ready);
        if(Busy||!Ready)return true;
        MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
        // Use can start an automatic approach. Do not start a travel or
        // hand-in timeout until the approach itself is clear.
        if(RedirectInteraction(Id))return true;
        if(Give)
        {
            Run.StackBefore=FMath::Max(1,C->FindWorldObject(Run.ItemGuid)->StackSize);
            Run.ResultBefore=Quantity(C,Offer->Result);
            Run.BonusBefore=Quantity(C,Offer->Bonus);
            Run.Phase=EPhase::Confirm;
        }
        else if(Run.Plan[0].TravelExit){Run.WaitingForPortal=true;Run.Teleport=C->GetTeleportSeq();}
        Intent->SetStringField(TEXT("action"),Give?TEXT("give"):TEXT("use_world"));
        Intent->SetNumberField(TEXT("item"),uint32(Give?Run.ItemGuid:Id));
        if(Give){Intent->SetNumberField(TEXT("target"),uint32(Id));Intent->SetNumberField(TEXT("amount"),1);}
        Intent->SetStringField(TEXT("status"),A.Status);
        Run.Sent=Now;++Run.Attempts;Run.Walk.Reset();
        return true;
    };
    auto SkipPortal=[&]()
    {
        if(Run.PortalWCID==Timaru::Keeper)
            return Halt(TEXT("Timaru passage was not confirmed. Check Aun Firanauri's reply."));
        const FString Name=Run.Plan[0].Name;
        if(ExitHive&&Run.PortalWCID==CollectionSite(ExitHive->Trade.Input)->Portal-1)
            return Halt(TEXT("Hive surface portal unavailable. Resume with the collected rubble."));
        if(Seq.HivePortal)Seq.HivePortal=0;
        if(Run.Travel.Kind==ETravel::None)Run.Avoid.Add(Run.Plan[0].Coordinates.ToString());
        else Run.Tried.Add(Run.Travel.Key);
        Run.Change(Run.Phase,Now);
        A.Status=TEXT("Replanning without ")+Name;
        if(Run.Avoid.Num()>6)return Halt(TEXT("No reliable portal path. Check your Waypoint atlas."));
        Intent=MakeShared<FJsonObject>();return true;
    };
    // A collision portal can fire before the explicit Use decision. Replan
    // from the new cell in that case too, discarding the old walking point.
    if(!Run.WaitingForPortal&&Run.Teleport!=INDEX_NONE&&Run.Teleport!=C->GetTeleportSeq())
        Run.Change(Run.Phase,Now);
    if(Run.Recovering&&Run.Sent)
    {
        if(Now-Run.Sent>30.)return Halt(TEXT("Bound lifestone recall was not confirmed."));
        Intent=MakeShared<FJsonObject>();return true;
    }
    if(Run.WaitingForPortal)
    {
        if(C->GetTeleportSeq()!=Run.Teleport)
        {
            if(Run.PortalWCID==Timaru::Keeper&&!Timaru::OnPlateau(Position))
                return Halt(TEXT("Expected to arrive on the Timaru plateau. The trophy was not given."));
            if(Run.Plan.IsEmpty()||!Run.Plan[0].TravelExit||
                (Run.Travel.Destination&&!FCollectionSite::SameRegion(Run.Travel.Destination,Position.CellId))||
                Meters(Here,Run.Plan[0].TravelExit.GetValue())>150.)return Halt(TEXT("Unexpected portal exit. Check the route."));
            Run.Change(Run.Phase,Now);
        }
        else if(Now-Run.Sent>(Run.Travel.Kind==ETravel::Lifestone?30.:20.))return SkipPortal();
        else
        {
            if(Now-Run.Sent>3.&&DefendHere())return true;
            Intent=MakeShared<FJsonObject>();return true;
        }
    }
    Run.Teleport=C->GetTeleportSeq();
    if(InsideSite&&Run.Plan.IsEmpty()&&Position.Location.Z>Site->Arrival.Z+1.&&
        FVector::Dist2D(Position.Location,Site->Arrival)<1.&&Now-Run.LastProgress<4.)
    {
        A.Status=TEXT("Waiting for the dungeon landing");
        return Hold();
    }
    if(Run.WaitingForGateway)
    {
        if(Now-Run.TravelStarted>15.)return SkipPortal();
        // A nearby player can also summon a Gateway. Wait for the server to
        // consume our gem before acting on the new world object.
        if(const auto* Gem=C->FindWorldObject(Run.Travel.Item);
           Gem&&FMath::Max(1,Gem->StackSize)>=Run.GemStack)
        {Intent=MakeShared<FJsonObject>();return true;}
        const int32 Gateway=NewGateway(Session->GetWorldObjects(),Run,Here);
        if(!Gateway){Intent=MakeShared<FJsonObject>();return true;}
        A.Status=TEXT("Entering gateway from ")+Run.Travel.Name;
        Run.Portals.Grid.Destination=Gateway;
        Use(Gateway,false);
        if(Run.WaitingForPortal)Run.WaitingForGateway=false;
        return true;
    }
    // A successful use lets us walk back toward a distant door. It is
    // not evidence the door opened. Check it as soon as it streams in,
    // before any subsequent control or pickup.
    if(Seq.UnseenGate)
    {
        const auto State=GateState(*Seq.UnseenGate,Session->GetWorldObjects());
        if(State==EGateState::Mismatch)return Halt(TEXT("Unexpected linked door on this server."));
        if(State==EGateState::Closed)return Halt(TEXT("The remote lever was used but its door is closed."));
        if(State==EGateState::Open)Seq.UnseenGate=nullptr;
    }
    // A portal can lead directly to a gate. Resolve the previous travel
    // request first so it cannot be mistaken for an outstanding gate use.
    if(Gate&&InsideSite&&!Seq.UnseenGate)
    {
        if(Gate->PassedBelow&&Position.Location.Z<*Gate->PassedBelow)return Advance();
        const auto State=GateState(*Gate,Session->GetWorldObjects());
        if(State==EGateState::Mismatch)return Halt(TEXT("Unexpected gate on this server. No switch used."));
        if(State==EGateState::Open)return Advance();
        if(Run.Sent)
        {
            if(State==EGateState::Missing&&Seq.ConfirmedSwitch==Gate->SwitchId&&
               !Gate->Pressure&&!Gate->KeyClass&&Gate->SwitchId!=Gate->GateId)
            {
                Seq.UnseenGate=Gate;
                return Advance();
            }
            if(Now-Run.Sent>10.)return Halt(A.Status+TEXT(" • Gate did not open"));
            return Hold();
        }
    }
    const bool Hunt=Run.Phase==EPhase::Hunt;
    const bool EventHunt=Hunt&&Task&&Site&&Site->SpawnNPC&&Task->Kind==ETask::Collect;
    if(Hunt&&Site&&Site->Portal&&!InsideSite&&!Trial&&!GatherRubble&&(!Run.AllowGems||!DirectGem(C,Q.NPC==9056?9042:49563)))
        return Halt(TEXT("Return gem no longer available. Dungeon trip cancelled."));
    TArray<uint32,TInlineAllocator<3>> Needed,Enemies;
    if(Boss)for(int32 I=Seq.Cursor;I<Seq.Steps.Num();++I)
    {
        const uint32 Drop=Seq.Steps[I].Output;
        if(Tower::Tassel(Drop)&&!Quantity(C,Drop))
        {
            Needed.Add(Drop);
            Enemies.Add(Tower::Site(Q,Seq.Steps[I]).Creature);
        }
    }
    if(Hunt&&Offer)
    {
        // The Lua rule uses the display name, but a shard can give another
        // object that name. Keep unrelated loot out of this decision entirely.
        const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
        if(SnapshotData->TryGetArrayField(TEXT("contents"),Items))
        {
            const auto Matching=Items->FilterByPredicate([&](const auto& Row)
            {
                double WCID=0;
                return Row->AsObject()->TryGetNumberField(TEXT("wcid"),WCID)&&(Boss?Needed.Contains(uint32(WCID)):WCID==Offer->WCID);
            });
            SnapshotData->SetArrayField(TEXT("contents"),Matching);
        }
    }
    if(Run.Sent)
    {
        if(Now-Run.Sent<15.){Intent=MakeShared<FJsonObject>();return true;}
        if(Hunt&&Site)return Halt(TEXT("Pickup not confirmed. Check inventory and quest timers."));
        if(Run.Attempts>=2)return Halt(TEXT("No quest response from ")+Q.Contact);
        Run.Sent=0;
    }
    const bool LeaveTimaru=Hunt&&Run.Fetishes&&(!Task||FindHive)&&Timaru::OnPlateau(Position);
    const bool Searching=Hunt&&(((!Task||FindHive)&&!Q.Targets.IsEmpty())||(Run.SearchTarget&&!Site))&&!LeaveTimaru&&
        (Outdoor(Position)||Building(Position.CellId));
    if(Searching)Run.EnterPatrol(Here,Now);
    const uint32 Attacker=Searching&&Now-Session->GetLastAttackerTimeSeconds()<=4.
        ?uint32(Session->GetLastAttackerGuid()):0;
    TArray<FVector2D> Hazards;
    TOptional<FVector2D> Enemy;
    uint32 Sighting=0,SightingRoom=0;
    double SightingZ=0;
    FVector2D SightLocation=FVector2D::ZeroVector;
    double SightDistance=MAX_dbl;
    for(auto It=Run.DeferredSightings.CreateIterator();It;++It)
        if(It.Value()<=Now)It.RemoveCurrent();
    // The spawn can aggro into a different room or be killed before
    // the player gets upstairs. Use the reported floor for either case.
    auto TrackSpawn=[&](const FJsonObject& Row)
    {
        uint32 Id=0,Cell=0;
        double X,Y,Z,Distance;
        if(!Row.TryGetNumberField(TEXT("id"),Id)||!Id||Run.DeferredSightings.Contains(Id)||
            !Row.TryGetNumberField(TEXT("cell"),Cell)||(Cell>>16)!=(Site->Cell>>16)||
            !Row.TryGetNumberField(TEXT("distance"),Distance)||Distance>60.||Distance>=SightDistance||
            !Row.TryGetNumberField(TEXT("x"),X)||!Row.TryGetNumberField(TEXT("y"),Y)||
            !Row.TryGetNumberField(TEXT("z"),Z))return;
        Sighting=Id;SightLocation=Map(Cell>>16,X,Y);SightingRoom=Cell;SightingZ=Z;SightDistance=Distance;
    };
    double Range=100.,BlockDistance=2.5;
    int32 CloseCount=0;
    uint32 CloseAttacker=0,Blocker=0;
    TArray<TSharedPtr<FJsonValue>> Candidates,Nearby;
    const TArray<TSharedPtr<FJsonValue>>* Targets=nullptr;
    if(SnapshotData->TryGetArrayField(TEXT("targets"),Targets))for(const auto& Value:*Targets)
    {
        auto Obj=Value->AsObject();
        if(!Obj)continue;
        const double Distance=Obj->GetNumberField(TEXT("distance"));
        const uint32 WCID=uint32(Obj->GetNumberField(TEXT("wcid")));
        // Each hive generator rolls the common Noble (212) or the blue
        // quest variant. Clear the placeholder or it cannot roll again.
        const bool Placeholder=GatherRubble&&InsideSite&&WCID==212&&Distance<=30.&&
            FVector::Distance(Position.Location,Site->Point)<24.;
        const bool Match=Boss?InsideSite&&Enemies.Contains(WCID):
            Hunt&&((!Task&&Q.Matches(WCID))||Placeholder||(Site&&(InsideSite||!Site->Portal)&&Site->Creature&&Site->Creature==WCID));
        if(Distance>100.&&!(Match&&Run.Patrolling))continue;
        const uint32 Cell=uint32(Obj->GetNumberField(TEXT("cell")));
        const FVector2D At=Map(Cell>>16,Obj->GetNumberField(TEXT("x")),Obj->GetNumberField(TEXT("y")));
        bool Visible=true;
        Obj->TryGetBoolField(TEXT("line_of_sight"),Visible);
        if(Visible&&Match&&InsideSite&&(Cell>>16)==Block)
        {
            double Z=Position.Location.Z;
            Obj->TryGetNumberField(TEXT("z"),Z);
            if(BehindKeyedDoor(*Session,Position,{Obj->GetNumberField(TEXT("x")),Obj->GetNumberField(TEXT("y")),Z}))continue;
        }
        double Fraction=1.;
        Obj->TryGetNumberField(TEXT("health_fraction"),Fraction);
        if(Fraction<=0.)continue;
        if(Searching&&Visible&&Distance<=6.)++CloseCount;
        if(EventHunt&&Match&&(!Visible||Distance>30.))
        {
            TrackSpawn(*Obj);
            continue;
        }
        if(Match&&Run.Patrolling&&(!Visible||Distance>30.))
        {
            // Investigate a live outdoor sighting using the same terrain
            // planner as the patrol. Never grant combat through a ridge.
            const uint32 Id=uint32(Obj->GetNumberField(TEXT("id")));
            if(Distance<=240.&&Distance<SightDistance&&!Run.DeferredSightings.Contains(Id))
            {
                // The mob can be in a room above or below its map position.
                // Keep its actual floor and room for the entrance solver.
                double Z=0;
                const bool InRoom=Building(Cell)&&Obj->TryGetNumberField(TEXT("z"),Z);
                if(InRoom||(uint16(Cell)>0&&uint16(Cell)<=64))
                {
                    Sighting=Id;SightLocation=At;SightDistance=Distance;
                    SightingRoom=InRoom?Cell:0;SightingZ=Z;
                }
            }
            continue;
        }
        if(Match&&Visible)
        {
            // Use the server's name for the required creature. The site's
            // entrance name often describes the dungeon, not its occupants.
            if(Site&&WCID==Site->Creature&&!Boss)Obj->TryGetStringField(TEXT("name"),Run.LootCreatureName);
            Candidates.Add(Value);
            if(Distance<Range){Range=Distance;Enemy=At;}
            continue;
        }
        Hazards.Add(At);
        if(!Visible||Distance>6.)continue;
        if(!Searching){Candidates.Add(Value);continue;}
        // Keep bypassed creatures in the walking cost, out of UCM's
        // acquisition, appraisal, ring spell and target-lock decisions.
        Nearby.Add(Value);
        const uint32 Id=uint32(Obj->GetNumberField(TEXT("id")));
        if(Id==Attacker)CloseAttacker=Id;
        if(Run.Walk&&Distance<BlockDistance&&
            ((At-Here).GetSafeNormal()|(Run.Walk.GetValue()-Here).GetSafeNormal())>.7)
        {BlockDistance=Distance;Blocker=Id;}
    }
    if(Searching)
    {
        const auto& Vitals=C->GetPlayerVitalsView();
        TOptional<int32> BlockSerial;
        int32 Serial=0;
        if(SnapshotData->TryGetNumberField(TEXT("movement_blocked_serial"),Serial))BlockSerial=Serial;
        Run.Defense.Update(Now,Vitals.Health,Vitals.MaxHealth,CloseCount,CloseAttacker,BlockSerial,Blocker);
        Run.Defense.ObservePosition(Now,Here,Session->GetLastAttackerTimeSeconds(),Enemy?0:CloseAttacker);
        if(Run.Defense.Target)
        {
            const auto* Threat=Nearby.FindByPredicate([&](const auto& Value)
            {return uint32(Value->AsObject()->GetNumberField(TEXT("id")))==Run.Defense.Target;});
            if(Threat)Candidates={*Threat};
            else Run.Defense.Target=0;
        }
    }
    else Run.Defense={};
#if !UE_BUILD_SHIPPING
    if(Searching&&Now>=Run.NextTrace&&FParse::Param(FCommandLine::Get(),TEXT("TraceAutoQuest")))
    {
        UE_LOG(LogTemp,Display,TEXT("Quest search patrol=%d onFoot=%d nearbyOther=%d eligible=%d defense=%08x sight=%08x hp=%d"),
            Run.Patrol,int(Run.Patrolling),Nearby.Num(),Candidates.Num(),Run.Defense.Target,Sighting,C->GetPlayerVitalsView().Health);
        for(const auto& Obstacle:Run.Portals.Grid.Obstacles)
        {
            const double Distance=FVector::Dist2D(Position.Location,Obstacle.Base);
            if(Distance<30.)
                UE_LOG(LogTemp,Display,TEXT("Quest nearby portal=%08x distance=%.2f clearance=%.2f dz=%.2f"),
                    uint32(Obstacle.Guid),Distance,Obstacle.Clearance,Position.Location.Z-Obstacle.Base.Z);
        }
    }
#endif
    if(EventHunt)
    {
        if(const auto Body=Run.FocusSpawnLoot(*SnapshotData);Body&&!Enemy&&!Sighting)
        {
            bool Visible=true;
            Body->TryGetBoolField(TEXT("line_of_sight"),Visible);
            if(!Visible||Body->GetNumberField(TEXT("distance"))>30.)TrackSpawn(*Body);
        }
        A.Status+=FString(TEXT(" • "))+Site->Entrance;
    }
    SnapshotData->SetArrayField(TEXT("targets"),MoveTemp(Candidates));
    const FString Progress=Task?A.Status:Hunt&&Offer?TEXT("Collect ")+Offer->Item:
        Hunt?FString::Printf(TEXT("Hunt %s  %d/%d"),*Q.Name,Run.Kills,Q.Required):
        (Run.Phase==EPhase::Meet?TEXT("Speak to "):TEXT("Return to "))+Q.Contact;
    if(Run.Defense.Target)
    {
        // Hold the current search leg. A fresh snapshot releases the target
        // immediately on death, lost sight or leaving the six-metre radius.
        A.Status=Progress+TEXT(" • Defending");
        ConfigurePolicy();
        Profile->SetNumberField(TEXT("radius"),6);
        Profile->SetNumberField(TEXT("approach_range"),6);
        Profile->SetBoolField(TEXT("loot_priority"),false);
        return true;
    }
    Run.Track(Enemy?0:Sighting,SightLocation,Now,Enemy?0:SightingRoom,SightingZ);
    const auto SpawnPoint=EventHunt?Run.SpawnStop():FCollectionSite::FStop{};
    if(Enemy)
    {
        if(EventHunt)Seq.SpawnSince=0;
        Run.WaitingAtSpawn=0;
        Run.Plan.Reset();Run.Gallery.Reset();Run.ApproachPlanned=false;
        if(Range<28.)Run.Walk.Reset();
        else if(!Run.Walk||Meters(Run.Walk.GetValue(),Enemy.GetValue())>4.){Run.Walk=Enemy;++Run.Revision;}
        A.Status=Progress+TEXT(" • Target nearby");
        if(Now-Run.LastProgress>300.)return Halt(TEXT("No hunt progress for five minutes. Check UCM combat settings."));
        return ConfigurePolicy();
    }
    if(!Run.Plan.IsEmpty()&&Run.Plan[0].Name==TEXT("Portal to Town Network")&&Meters(Here,Run.Plan[0].Coordinates)<240.)
    {
        // World creation can follow the landing packet. Update a mapped leg
        // once a closer matching entrance actually comes into view.
        A.RefreshStones(Now);
        for(const auto& Stone:A.Stones)
            if(Stone.Seen&&Meters(Stone.Entrance,Run.Plan[0].Coordinates)<120.&&
               (Stone.WCID!=Run.PortalWCID||Meters(Stone.Entrance,Run.Plan[0].Coordinates)>4.))
            {Run.Plan.Reset();break;}
    }
    if(Run.Plan.IsEmpty())
    {
        const auto SearchPoints=Run.SearchRoute().Area(Run.SearchArea);
        if(Hunt&&!Site&&!SearchPoints.IsValidIndex(Run.Patrol))return Halt(TEXT("No acquisition route for this item."));
        const auto StopPoint=EventHunt?SpawnPoint:Site?Site->Stop(Run.Patrol):FCollectionSite::FStop{};
        const bool VisitKeeper=(!Hunt||TradeRubble)&&Timaru::NeedsPassage(Q,Position);
        const FVector2D Goal=VisitKeeper?Timaru::Entrance():Hunt&&Site?((InsideSite||EventHunt)?Map(StopPoint.Cell>>16,StopPoint.Point.X,StopPoint.Point.Y):Site->Outside):
            Run.SightId?Run.SightPoint:(Hunt?SearchPoints[Run.Patrol]:Q.Meeting);
        const bool ToSchool=Q.NPC==9056&&(!Hunt||(Task&&(Task->Output==9063||
            Task->Kind==ETask::Exchange||Task->Kind==ETask::EnterTrial)));
        const bool DirectReturn=(InDungeon&&(!InsideSite||!Hunt))||(ToSchool&&Block!=0xbc11);
        const bool LeaveCrystal=Block==0x177b&&Hunt&&Site&&Site->Portal==9106;
        TArray<FTravel> Options;
        if(!Run.Patrolling&&!InsideSite&&!DirectReturn&&!EventHunt)
        {
            Run.Access.Reset();
            for(const auto& Pair:A.Stamps)
                if(Pair.Key.StartsWith(TEXT("fachub"))&&Pair.Value.Locked(UnixNow))Run.Access.Add(Pair.Key);
            Options=Choices(C,Run,A.Links);
            A.RefreshStones(Now,true);
        }
        if(EventHunt)Run.Plan.Add({Goal,Site->Entrance,TEXT("Walk"),{}});
        else if(Briefing&&Block==0x8a02)
            Run.Plan.Add({Goal,HubQuest.Contact,TEXT("Walk"),{}});
        else if(HubQuest.HubCell&&Hunt&&Block==0x8a02)
        {
            if(!HubExit(Run,HubQuest.Access,Goal,C->GetPlayerVitalsView().Level))
                return Halt(TEXT("Facility Hub exit unavailable. Check Warden access."));
        }
        else if(LeaveTimaru)
        {
            // The eastern descent is outside the stockade. Take the network
            // entrance inside the village and replan from its actual exit.
            const auto Entrance=Map(0x1db6,181.401,93.5886);
            if(Run.Avoid.Contains(Entrance.ToString()))return Halt(TEXT("Timaru Town Network portal unavailable."));
            Run.Plan.Add({Entrance,TEXT("Portal to Town Network"),TEXT("Portal"),Map(0x0007,70,-80)});
            Run.PortalCell=0x1db6003c;Run.PortalWCID=42852;Run.Travel.Destination=0x00070145;
        }
        else if(ExitHive)
        {
            const auto& Stop=ExitHive->Surface;
            Run.Plan.Add({Map(Block,Stop.Point.X,Stop.Point.Y),TEXT("Surface Portal"),TEXT("Portal"),ExitHive->Exit});
            Run.PortalCell=Stop.Cell;
            Run.PortalWCID=CollectionSite(ExitHive->Trade.Input)->Portal-1;
        }
        else if(DirectReturn)
        {
            const int32 GemClass=ToSchool?9042:49563;
            const auto Gem=DirectGem(C,GemClass);
            if(!Run.AllowGems||Run.Tried.Contains(GemClass)||!Gem)
                return Halt(TEXT("Cannot confirm return travel. Bring the item to ")+Q.Contact+TEXT(" and restart."));
            Run.Travel=Gem.GetValue();
            Run.Plan.Add({Here,Run.Travel.Name,TEXT("Travel"),Run.Travel.Exit});
        }
        else if(Block==0xbc11&&!ToSchool&&Hunt&&Q.NPC==9056)
        {
            Run.Plan.Add({Map(0xbc11,83.785,74.029),TEXT("Mainland Portal"),TEXT("Portal"),Map(0xba11,180,156)});
            Run.PortalWCID=9072;Run.Travel.Destination=0xba110101;
        }
        else if(LeaveCrystal)
        {
            Run.Plan.Add({Map(0x177b,189.244,170.735),TEXT("Exit Portal"),TEXT("Portal"),Map(0x1979,180,156)});
            Run.PortalWCID=9069;Run.Travel.Destination=0x1979003f;
        }
        else if(Seq.HivePortal&&!InsideSite)
        {
            // A blocked path cleared the previous leg. Reacquire the live
            // entrance on the next decision instead of its search area.
            Seq.HivePortal=0;
            return Hold();
        }
        else if(InsideSite)
        {
            if(NextSite)
            {
                if(Run.Avoid.Contains(Goal.ToString()))return Halt(TEXT("Dungeon portal unavailable."));
                Run.Plan.Add({Goal,NextSite->Entrance,TEXT("Portal"),
                    Map(NextSite->EntryCell>>16,NextSite->Arrival.X,NextSite->Arrival.Y)});
                Run.PortalWCID=NextSite->Portal;
                Run.Travel.Destination=NextSite->EntryCell;
            }
            else Run.Plan.Add({Goal,Offer->Item,TEXT("Collection"),{}});
            Run.PortalCell=StopPoint.Cell;
        }
        else
        {
            // Keep the return gem available for the trip out of the dungeon.
            if(Hunt&&Site&&(Site->Portal||(IsTower&&Task&&!Task->Source)))Options.RemoveAll([](const FTravel& Trip){return Trip.Key==49563;});
            if(ToSchool&&Block==0xbc11)Run.Plan.Add({Goal,Q.Contact,TEXT("Walk"),{}});
            else Run.Plan=Plan(Here,Goal,Run,C->GetPlayerVitalsView().Level,Options,A.Stones);
            // A summoned gateway is placed three metres ahead. It can land
            // in the shop wall. Start the outgoing walk first and let the
            // planner choose again when there is room to summon outside.
            if(Run.Travel.Kind==ETravel::Summon&&Building(Position.CellId))
            {
                Run.Travel={};
                Run.Plan={{Goal,TEXT("Leaving building"),TEXT("ExitBuilding"),{}}};
            }
            // The final leg is a conversation. Firanauri can refuse access,
            // so wait for the server's teleport before targeting the recipient.
            if(VisitKeeper&&!Run.Plan.IsEmpty()&&!Run.Plan[0].TravelExit)
            {
                Run.Plan[0]={Goal,TEXT("Aun Firanauri the Gate Keeper"),TEXT("NPC"),Q.Meeting};
                Run.PortalWCID=Timaru::Keeper;
            }
            if(Hunt&&Site&&Site->Portal&&Run.Plan.Num()==1&&!Run.Plan[0].TravelExit&&Run.Plan[0].Type!=TEXT("ExitBuilding"))
            {
                if(Run.Avoid.Contains(Goal.ToString()))return Halt(TEXT("Dungeon portal unavailable."));
                Run.Plan[0]={Goal,Site->Entrance,TEXT("Portal"),Map(Site->EntryCell>>16,Site->Arrival.X,Site->Arrival.Y)};
                Run.PortalWCID=Site->Portal;
                Run.Travel.Destination=Site->EntryCell;
            }
        }
        Run.Gallery.Reset();Run.ApproachPlanned=false;Run.Overland=false;Run.RetryPath=0;
        if(Run.Recovering&&Run.AllowRescue&&!Run.NetworkCell&&!Run.Tried.Contains(-1)&&
            !Session->GetRecallDestination(4)&&Run.Travel.Kind==ETravel::None&&
            (Run.Plan.IsEmpty()||Meters(Here,Run.Plan[0].Coordinates)>100.))
        {
            A.Status=TEXT("Blocked. Recalling to bound lifestone...");
            Intent=MakeShared<FJsonObject>();
            Intent->SetStringField(TEXT("action"),TEXT("recall"));
            Intent->SetStringField(TEXT("destination"),TEXT("lifestone"));
            Intent->SetStringField(TEXT("status"),A.Status);
            Run.Tried.Add(-1);Run.Sent=Now;
            return true;
        }
        Run.Recovering=false;
        if(Run.Plan.IsEmpty()&&Run.Transferring&&Run.NextArea(Now))
        {
            A.Status=Progress+TEXT(" • Trying another reachable hunting area");
            return Hold();
        }
        if(Run.Plan.IsEmpty())return Halt(TEXT("Waypoint found no connected outdoor route to ")+ACEWaypoint::Format(Goal));
        if(Run.NetworkCell&&Run.Travel.Kind==ETravel::None&&(Run.Plan[0].TravelExit||Briefing||Q.HubCell||InsideSite))
        {
            if(!Run.Plan[0].TravelExit&&!InsideSite)Run.PortalCell=Briefing?HubQuest.HubCell:Q.HubCell;
            const auto Local=(Run.Plan[0].Coordinates+FVector2D(101.95,101.95))*240.
                -FVector2D((Block>>8)*192.,(Block&255)*192.);
            if(!ACEDungeonPath::Find(GetGameInstance()->GetSubsystem<UACEDatSubsystem>(),Run.NetworkCell,
                Position.Location,Run.PortalCell,Local,Run.Gallery,InsideSite||ExitHive))
                return Run.Plan[0].TravelExit?SkipPortal():Halt(TEXT("No walkable route to ")+Run.Plan[0].Name);
#if !UE_BUILD_SHIPPING
            if(FParse::Param(FCommandLine::Get(),TEXT("TraceAutoQuest")))
                for(const auto& P:Run.Gallery)UE_LOG(LogTemp,Display,TEXT("Dungeon route %08x -> %08x: %s"),
                    uint32(Run.NetworkCell),Run.PortalCell,*P.ToString());
#endif
        }
        Run.Best=MAX_dbl;Run.Walk.Reset();
    }
    if(Run.Travel.Kind!=ETravel::None)
    {
        const auto& Trip=Run.Travel;
        Intent=MakeShared<FJsonObject>();
        if(!CanAct)return Now-Run.LastProgress<30.?true:SkipPortal();
        MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
        // The proof can enter inventory before UCM finishes closing the
        // corpse. Finish that interaction before spending a travel attempt.
        uint32 Container=0;
        if(SnapshotData->TryGetNumberField(TEXT("container"),Container)&&Container)
        {
            if(Now-Run.LastProgress>=30.)return Halt(TEXT("Could not close the loot container before travel."));
            A.Status=TEXT("Closing loot before return travel");
            Intent->SetStringField(TEXT("status"),A.Status);
            Intent->SetStringField(TEXT("action"),TEXT("close_corpse"));
            Run.TravelReadyAt=FMath::Max(Run.TravelReadyAt,Now+1.);
            return true;
        }
        if(Now<Run.TravelReadyAt)
        {
            A.Status=TEXT("Finishing pickup before travel");
            return true;
        }
        if(DefendHere())return true;
        Run.Tried.Add(Trip.Key);
        A.Status=TEXT("Using ")+Trip.Name;
        if((Trip.Key==-1||Trip.Key==1635)&&Run.Plan.Num()>1&&Run.Plan[1].Name==TEXT("Portal to Town Network"))
            A.Status+=FString::Printf(TEXT(" • Town Network %.0f m from landing"),Meters(Trip.Exit,Run.Plan[1].Coordinates));
        if(Trip.Kind==ETravel::Spell)
        {
            if(!Session->GetKnownSpells().Contains(Trip.Key))return SkipPortal();
            Intent->SetStringField(TEXT("action"),TEXT("cast"));
            Intent->SetNumberField(TEXT("spell"),Trip.Key);
            Intent->SetNumberField(TEXT("target"),uint32(C->GetPlayerGuid()));
        }
        else if(Trip.Kind==ETravel::Lifestone)
        {
            Intent->SetStringField(TEXT("action"),TEXT("recall"));
            Intent->SetStringField(TEXT("destination"),TEXT("lifestone"));
        }
        else
        {
            const auto* Gem=C->FindWorldObject(Trip.Item);
            if(!Gem||!AvailableGem(C,*Gem,Trip.Key))return SkipPortal();
            if(Trip.Kind==ETravel::Summon)
            {
                Run.GemStack=FMath::Max(1,Gem->StackSize);
                for(const auto& Pair:Session->GetWorldObjects())
                    if(Pair.Value.WeenieClassId==1955)Run.ExistingGateways.Add(Pair.Key);
                A.Status=TEXT("Waiting for gateway from ")+Trip.Name;
                Run.WaitingForGateway=true;
                Run.SummonSpent=true;
            }
            Intent->SetStringField(TEXT("action"),TEXT("use_item"));
            Intent->SetNumberField(TEXT("item"),uint32(Trip.Item));
        }
        Intent->SetStringField(TEXT("status"),A.Status);
        Run.Sent=Run.TravelStarted=Now;
        Run.WaitingForPortal=!Run.WaitingForGateway;
        return true;
    }
    const auto& Leg=Run.Plan[0];
    if(Leg.Type==TEXT("ExitBuilding")&&Outdoor(Position))
    {
        Run.Change(Run.Phase,Now);
        return Hold();
    }
    const bool Portal=Leg.TravelExit.IsSet();
    const bool Keeper=Portal&&Run.PortalWCID==Timaru::Keeper;
    FVector2D Goal=Leg.Coordinates;
    // We already scanned the local monster snapshot.
    // Search points aren't interaction targets. Don't squeeze up to a cliff
    // or backtrack to touch an exact coordinate in a surveyed area.
    const bool RoomTarget=Run.Patrolling&&Run.SightId&&Run.SightRoom&&!Portal;
    const bool SingleSpawn=Run.Patrolling&&!Site&&!Run.SearchTarget&&Q.Patrol.Num()==1&&Q.AdditionalPatrols.IsEmpty();
    if(Run.Patrolling&&!Run.SearchObject&&!Portal&&Meters(Here,Goal)<=((Run.SightId||SingleSpawn)?4.:28.)&&
       (!RoomTarget||(uint32(Position.CellId)==Run.SightRoom&&FMath::Abs(Position.Location.Z-Run.SightZ)<1.5)))
    {
        // Cycling a one-point search resets the progress timer every tick
        // without changing the destination. Hold for a real spawn or loot.
        if(SingleSpawn&&!Run.SightId)
        {
            if(!Run.WaitingAtSpawn)Run.WaitingAtSpawn=Now;
            if(Now-Run.WaitingAtSpawn>300.)return Halt(TEXT("No quest target at the spawn for five minutes."));
            if(Run.Walk){Run.Walk.Reset();++Run.Revision;}
            A.Status=Progress+TEXT(" • Waiting for the quest target");
            return ConfigurePolicy();
        }
        Run.NextPatrolPoint(false,Now);
        A.Status=Progress+TEXT(" • Continuing search");
        return ConfigurePolicy();
    }
    if(Run.Patrolling&&!Portal&&Run.SearchLoop(Here,Goal))
    {
        MovementOwner.Empty();MoveExpires=0;
        if(!Run.NextPatrolPoint(true,Now))return Halt(TEXT("No reachable search areas. Check the terrain."));
        A.Status=Progress+TEXT(" • Bypassing repeated path");
        return ConfigurePolicy();
    }
    int32 Object=0;
    TOptional<double> TargetZ;
    uint32 TargetCell=0;
    if(RoomTarget){TargetCell=Run.SightRoom;TargetZ=Run.SightZ;}
    double Nearest=Portal?4.:45.;
    // Contacts can be reached before all intermediate path points are
    // consumed (a moving NPC, a short detour or a position correction).
    // A scripted visit can require an item receipt instead of a dialogue
    // match. Stop short of the live NPC for either kind of visit.
    const bool Visiting=Hunt&&Task&&(Task->Contact||Task->Kind==ETask::Visit||
        Task->Kind==ETask::Exchange||Task->Kind==ETask::Purchase||Task->Kind==ETask::EnterTrial);
    if((Portal||!Hunt||Visiting)&&Meters(Here,Goal)<120.)
    {
        for(const auto& Pair:Session->GetWorldObjects())
        {
            const auto& O=Pair.Value;
            if(O.bIsPlayer||!O.IsSelectableWorldObject()||
               (Run.NetworkCell?((!ExitHive&&!(NextSite&&InsideSite)&&!IsHub(O.Position.CellId))||!FCollectionSite::SameRegion(O.Position.CellId,Run.NetworkCell)):
                 (!Outdoor(O.Position)&&!Building(O.Position.CellId)&&!(IsTower&&O.Position.CellId==0x709d0102))))continue;
            if(Portal)
            {
                if(!Keeper&&!(O.ItemType&ACEItemType::Portal)&&!(O.ObjectDescriptionFlags&ACEObjectDescFlag::Portal))continue;
                if(O.WeenieClassId!=Run.PortalWCID||O.Name!=Leg.Name||(Seq.HivePortal&&Pair.Key!=Seq.HivePortal))continue;
            }
            else if(Visiting){if(O.WeenieClassId!=Task->Target||(Task->Contact&&O.Name!=Task->Contact->Name))continue;}
            else if(O.WeenieClassId!=Q.NPC||O.Name!=Q.Contact)continue;
            const auto At=ACEWaypoint::Coordinates(O.Position);
            const double Offset=Meters(At,Leg.Coordinates);
            if(Offset<Nearest){Nearest=Offset;Goal=At;Object=O.Guid;TargetZ=O.Position.Location.Z;TargetCell=O.Position.CellId;}
        }
    }
    // Only the matched instance on the current travel leg is intentional.
    // A new portal can invalidate the next step of an already planned walk.
    if(Portal&&!Keeper)Run.Portals.Grid.Destination=Object;
    if(!Run.NetworkCell&&Run.ApproachPlanned&&!Run.Gallery.IsEmpty()&&!Run.Portals.Grid.Obstacles.IsEmpty())
    {
        const FVector& Next=Run.Gallery[0];
        const FVector Local(FVector2D(Position.Location)+(FVector2D(Next)-Here)*240.,Next.Z);
        if(Run.Portals.Grid.Blocks(Position.Location,Local))
        {
            Run.Gallery.Reset();Run.ApproachPlanned=false;Run.Walk.Reset();
            MovementOwner.Empty();MoveExpires=0;
        }
    }
    // A short outdoor leg can still intersect a house. Include its perimeter,
    // internal collision faces and exterior doorways before authorizing Use.
    const bool OutdoorPickup=Hunt&&Site&&!Site->Portal&&!Portal;
    if(EventHunt)
    {
        TargetCell=SpawnPoint.Cell;
        TargetZ=SpawnPoint.Point.Z;
    }
    else if(OutdoorPickup&&!Object)
    {
        if(Task&&Task->Contact)TargetCell=Task->Contact->Cell;
        else if(Site->Cell)TargetCell=Site->Cell;
        if((!Search&&!IsTower)||Site->Point.Z!=0)TargetZ=Site->Point.Z;
    }
    const bool WrongSpawnFloor=EventHunt&&FMath::Abs(Position.Location.Z-SpawnPoint.Point.Z)>=1.5;
    if(!Run.NetworkCell&&!Run.ApproachPlanned&&Terrain&&Terrain->IsCellReady()&&
        (RoomTarget||WrongSpawnFloor||Meters(Here,Goal)>(Hunt&&!Site&&!Portal?4.:1.6)||(TargetZ&&FMath::Abs(Position.Location.Z-TargetZ.GetValue())>2.)))
    {
        // Patrol and travel points are search areas. A ridge or an ocean
        // cell can be in the way even when the final NPC is far away.
        Run.Overland=(Hunt&&!Portal&&!Site&&!RoomTarget)||Meters(Here,Goal)>76.;
        const auto Aim=Run.Overland?WalkPoint(Here,Goal,Hazards):Goal;
        const auto Local=FVector2D(Position.Location)+(Aim-Here)*240.;
        if(Run.Overland)TargetZ.Reset();
        bool Loading=false;
        const auto Objective=FVector2D(Position.Location)+(Goal-Here)*240.;
        if(Now<Run.RetryPath||!ACEDungeonPath::Approach(Terrain,Position.CellId,Position.Location,Local,TargetZ,Run.Gallery,Run.Overland,&Loading,Objective,TargetCell,Run.Portals.Grid,
            Object&&!Portal&&(Visiting||!Hunt)))
        {
            // A missing mesh needs a short retry. A fully sampled cliff
            // will not change if we keep issuing the same query every second.
            Run.Walk.Reset();MovementOwner.Empty();MoveExpires=0;
            if(Now>=Run.RetryPath&&Run.Patrolling&&!Portal&&(!Loading||Now-Run.LastProgress>2.))
            {
                if(!Run.NextPatrolPoint(true,Now))return Halt(TEXT("No reachable search areas. Check the terrain."));
                A.Status=Progress+TEXT(" • Trying a nearby search area");
                return ConfigurePolicy();
            }
            if(EventHunt&&Run.SightId&&!Loading&&Now>=Run.RetryPath&&Now-Run.LastProgress>2.)
            {
                Run.DeferredSightings.Add(Run.SightId,Now+30.);
                Run.Track(0,FVector2D::ZeroVector,Now);
                return ConfigurePolicy();
            }
            if(Now-Run.LastProgress>120.)return Halt(TEXT("No clear approach to ")+Leg.Name);
            if(Now>=Run.RetryPath)Run.RetryPath=Now+(Loading?.15:1.);
            A.Status=Progress+TEXT(" • Checking the approach");
            return ConfigurePolicy();
        }
        Run.ApproachPlanned=true;
        for(auto& P:Run.Gallery)
        {
            const FVector2D M=Map(uint32(Position.CellId)>>16,P.X,P.Y);
            P.X=M.X;P.Y=M.Y;
        }
        Run.Best=MAX_dbl;Run.Walk.Reset();
    }
    if(Hunt&&Site&&!Portal&&(InsideSite||Block==0xdb77))
    {
        const auto& World=Session->GetWorldObjects();
        if(Seq.Lever)
        {
            const auto& Control=*Seq.Lever;
            const auto State=GateState(Control,World);
            if(State==EGateState::Mismatch)return Halt(TEXT("Unexpected mechanism on this server."));
            if(State==EGateState::Open||(State==EGateState::Missing&&Seq.UsedGate&&Seq.ConfirmedSwitch==Control.SwitchId))
            {
                if(State==EGateState::Missing)Seq.UnseenGate=Seq.Lever;
                Seq.Lever=nullptr;Seq.UsedGate=0;Run.Change(Run.Phase,Now);return Hold();
            }
            if(Seq.UsedGate)
            {
                if(Now-Seq.UsedGate>8.)return Halt(TEXT("Lever pulled but door opening not confirmed."));
                return Hold();
            }
            A.Status=Control.Name;
            if(uint32(Position.CellId)==Control.Cell&&FVector2D::Distance(FVector2D(Position.Location),Control.Point)<=2.)
            {
                const auto* SwitchObject=World.Find(Control.SwitchId);
                if(!SwitchObject||!CanUseControl(Control,*SwitchObject,State))
                    return Halt(TEXT("The linked lever was not found."));
                if(Action(TEXT("use_world"),SwitchObject->Guid))
                {
                    Seq.UsedGate=Now;Seq.ConfirmedSwitch=0;
                    Intent->SetNumberField(TEXT("linked_gate"),Control.GateId);
                }
                return true;
            }
            if(Run.Gallery.IsEmpty())return Halt(TEXT("Could not approach the linked lever."));
        }
        else if(!Seq.UnseenGate)for(const auto& Pair:World)
        {
            const auto& Door=Pair.Value;
            if(!Door.IsDoor()||!Door.bHasPosition||(uint32(Door.Position.CellId)>>16)!=Block||
                FVector::Distance(Position.Location,Door.Position.Location)>5.)continue;
            if(Door.IsEthereal())
            {
                if(Seq.Gate==Pair.Key){Seq.Gate=0;Seq.UsedGate=0;Run.Inspected=0;}
                continue;
            }
            const uint32 Key=DoorKey(Door.WeenieClassId);
            const auto* Switch=ResetControl(Q,Seq,Pair.Key,Position.CellId);
            if(!Switch)Switch=Algo::FindBy(LinkedControls(),uint32(Pair.Key),&FGateStep::GateId);
            if(Gate&&uint32(Pair.Key)==Gate->GateId)continue;
            if(!Key&&!Switch)continue;
            // Check the next few metres of our actual route, including bends.
            FVector Prev=Position.Location;
            bool Crosses=false;
            double Ahead=0;
            for(auto Point:Run.Gallery)
            {
                if(!InsideSite)Point=FVector(FVector2D(Position.Location)+(FVector2D(Point)-Here)*240.,Point.Z);
                if(FMath::PointDistToSegmentSquared(Door.Position.Location,Prev,Point)<3.)
                {Crosses=true;break;}
                Ahead+=FVector::Distance(Prev,Point);Prev=Point;
                if(Ahead>8.)break;
            }
            if(!Crosses)continue;
            if(Switch)
            {
                if(Switch->GateClass!=Door.WeenieClassId||
                   !ACEDungeonPath::Find(Terrain,Position.CellId,Position.Location,Switch->Cell,Switch->Point,Run.Gallery))
                    return Halt(TEXT("No walkable route to the linked lever."));
                Seq.Lever=Switch;Seq.UsedGate=0;Run.Walk.Reset();Run.Best=MAX_dbl;
                Run.LastProgress=Now;
                return Hold();
            }
            if(FVector::Distance(Position.Location,Door.Position.Location)>3.)continue;
            if(Seq.Gate!=Pair.Key)
            {
                Seq.Gate=Pair.Key;Seq.UsedGate=0;Run.Inspected=0;
                Appraisals.Remove(Pair.Key);
            }
            if(Seq.UsedGate&&Now-Seq.UsedGate<2.)return Hold();
            const auto* Info=Appraisals.Find(Pair.Key);
            if(!Info||!Info->bSuccess||!Info->BoolProperties.Contains(3))
            {
                if(Now-Run.LastProgress>30.)return Halt(TEXT("Door lock state unavailable."));
                if(Now-Run.Inspected>=3.&&Action(TEXT("identify"),Pair.Key))Run.Inspected=Now;
                if(!Intent)return Hold();
                return true;
            }
            if(Info->BoolProperties.FindRef(3))
            {
                if(Seq.UsedGate)return Halt(TEXT("Door remained locked after key use."));
                const int32 Tool=Ingredient(C,Key);
                if(!Tool)return Halt(TEXT("Missing ")+ComponentName(Key)+TEXT(" for this door."));
                A.Status=TEXT("Unlocking ")+Door.Name;
                if(Action(TEXT("apply_item"),Tool,Pair.Key))
                {
                    Seq.UsedGate=Now;Appraisals.Remove(Pair.Key);Run.Inspected=0;
                }
                return true;
            }
            if(Action(TEXT("use_world"),Pair.Key))Intent->SetBoolField(TEXT("open_only"),true);
            return true;
        }
    }
    if(!Run.Gallery.IsEmpty())
    {
        auto DistanceToPoint=[&](const FVector& P)
        {
            if(Run.NetworkCell)return FVector::Distance(Position.Location,P);
            return FMath::Sqrt(FMath::Square(Meters(Here,FVector2D(P)))+FMath::Square(P.Z-Position.Location.Z));
        };
        // Never let the normal nine-metre use approach bypass a corner.
        // Only hand off early once inside the actual destination cell.
        // Scripted switches and locks have a fixed interaction point, not
        // a contact GUID. Leave the actual use and linked-door confirmation
        // to the normal gate step. Plates still require physical contact.
        if(!Seq.Lever)
        {
            const bool AtMechanism=Gate&&!Gate->Pressure&&Hunt&&!Portal&&InsideSite&&
                WithinTalkRange(Position,Gate->Cell,
                    FVector2D::Distance(FVector2D(Position.Location),Gate->Point),Gate->Floor);
            const bool AtContainer=Hunt&&!Portal&&InsideSite&&Site->Chest&&(!Task||Task->Kind==ETask::Collect)&&
                WithinTalkRange(Position,Site->Cell,Meters(Here,Goal),Site->Point.Z);
            if(AtMechanism||AtContainer||
               (Object&&(!Hunt||Visiting)&&(!Portal||Keeper)&&TargetZ&&
                WithinTalkRange(Position,TargetCell,Meters(Here,Goal),*TargetZ))||
               (Run.NetworkCell&&Object&&uint32(Position.CellId)==Run.PortalCell&&Meters(Here,Goal)<2.))
                Run.Gallery.Reset();
        }
        auto LocalPoint=[&](FVector P)
        {
            return Run.NetworkCell?P:FVector(FVector2D(Position.Location)+(FVector2D(P)-Here)*240.,P.Z);
        };
        while(!Run.Gallery.IsEmpty())
        {
            const bool Jump=(Run.NetworkCell||(IsTower&&Block==0x709d))&&Run.Gallery.Num()>=2&&
                ACEDungeonPath::JumpEdge(Position.CellId,LocalPoint(Run.Gallery[0]),LocalPoint(Run.Gallery[1]));
            // A sloped stair sample can differ slightly in height from the
            // character at the same XY. Never let the waypoint stop us short.
            const double Radius=Jump?(Run.NetworkCell?ACEDungeonPath::ApproachRadius(Run.Gallery):.45):.8;
            if(DistanceToPoint(Run.Gallery[0])>Radius)break;
            if(Jump)
            {
                if(!CanAct)return Hold();
                // Consecutive gaps can share one landing and takeoff. The
                // previous jump's coast still moves the feet during charging.
                // Recheck the approach each tick until the launch pose is stable.
                const auto* Controller=Cast<AACEPlayerController>(GetGameInstance()->GetFirstLocalPlayerController());
                if(Controller&&(Controller->IsPluginJumpPending()||Controller->IsLandingMotionActive()))return Hold();
                FACEPosition End=Position;End.Location=LocalPoint(Run.Gallery[1]);
                const auto Input=ACEDungeonPath::PlanJump(*C,Position.Location,LocalPoint(Run.Gallery[0]),End.Location);
                if(!Input)return Halt(TEXT("Insufficient jump range for the next ledge."));
                const auto [Charge,Forward]=*Input;
                A.Status=TEXT("Jumping to the next ledge");
                Hold();Run.JumpAt=Now;Run.Landing=End.Location;
                Intent->SetStringField(TEXT("action"),TEXT("jump"));
                // QueuePluginJump compares actor yaw. AC forward is local +Y,
                // so pointing Unreal's +X at the landing turns 90 degrees away.
                End.SetAceFacingFromUnrealDir2D(End.ToUnrealLocation()-Position.ToUnrealLocation());
                Intent->SetNumberField(TEXT("heading"),End.ToUnrealQuat().Rotator().Yaw);
#if !UE_BUILD_SHIPPING
                if(FParse::Param(FCommandLine::Get(),TEXT("TraceAutoQuest")))
                    UE_LOG(LogTemp,Display,TEXT("Quest jump %08x %s -> %s yaw=%.1f charge=%.2f forward=%.2f"),
                        uint32(Position.CellId),*Position.Location.ToString(),*End.Location.ToString(),End.ToUnrealQuat().Rotator().Yaw,Charge,Forward);
#endif
                Intent->SetNumberField(TEXT("charge"),Charge);
                Intent->SetNumberField(TEXT("forward"),Forward);
                return true;
            }
            Run.Gallery.RemoveAt(0);
            Run.Walk.Reset();Run.Best=MAX_dbl;
        }
        if(Run.Gallery.IsEmpty()&&Seq.Lever)return Hold();
        if(!Run.Gallery.IsEmpty())
        {
            const auto& P=Run.Gallery[0];
            Goal=Run.NetworkCell?Map(uint32(Run.NetworkCell)>>16,P.X,P.Y):FVector2D(P);
            if(!Run.Walk||Run.Walk.GetValue()!=Goal){Run.Walk=Goal;++Run.Revision;}
            A.Status=Progress+TEXT("\n")+(Run.SightId?TEXT("Approaching target"):Leg.Name)+FString::Printf(TEXT(" • %.0f m"),Meters(Here,Leg.Coordinates));
            const double Distance=DistanceToPoint(P);
            if(Distance<Run.Best-.5){Run.Best=Distance;Run.LastProgress=Now;}
            if(Now-Run.LastProgress>120.)
            {
                if(Run.Patrolling&&Run.NextPatrolPoint(true,Now))return ConfigurePolicy();
                return Portal?SkipPortal():Halt(TEXT("Approach blocked."));
            }
            return ConfigurePolicy();
        }
        Run.Walk.Reset();
        if(Run.Overland)
        {
            Run.ApproachPlanned=false;
            if(Meters(Here,Goal)>4.)return ConfigurePolicy();
        }
    }
    const double Remaining=Meters(Here,Goal);
    if(EventHunt&&Remaining<=3.&&!WrongSpawnFloor)
    {
        Run.Walk.Reset();
        const bool Occupied=Run.LootCorpse||C->GetOpenExternalContainerGuid()||!CanAct;
        switch(Run.CheckSpawn(Now,Occupied))
        {
            case FRun::ESpawnAction::Expired:
                return Halt(Progress+TEXT(" • No drop confirmed after two searches. Check the spawn and loot rights."));
            case FRun::ESpawnAction::Revisit:
                A.Status=Progress+TEXT(" • Checking back with ")+Q.Contact;
                return Hold();
            case FRun::ESpawnAction::Move:
                A.Status=Progress+TEXT(" • Checking next location");
                break;
            default:
                A.Status=Progress+(Occupied?TEXT(" • Waiting for action"):TEXT(" • Checking for target or corpse"));
                break;
        }
        return ConfigurePolicy();
    }
    if(Remaining<Run.Best-2.){Run.Best=Remaining;Run.LastProgress=Now;}
    const bool AtNoble=GatherRubble&&InsideSite&&Remaining<=3.&&FMath::Abs(Site->Point.Z-Position.Location.Z)<3.;
    if(!AtNoble&&Now-Run.LastProgress>120.)return Halt(TEXT("No route progress. Check for an obstruction and try again."));
    A.Status=Progress+TEXT("\n")+(Portal?Leg.Name+TEXT(" • "):FString())+ACEWaypoint::Format(Goal)
        +FString::Printf(TEXT("  %.0f m"),Remaining);
    const bool Give=!Portal&&!Hunt&&Offer;
    if(Hunt&&!Portal&&!EventHunt&&(InsideSite||OutdoorPickup)&&Remaining<=3.)
    {
        Run.Walk.Reset();
        if(Seq.UnseenGate)return Halt(TEXT("Could not verify the previous linked door."));
        if(!AtNoble&&Now-Run.LastProgress>110.)return Halt(Offer->Item+TEXT(" unavailable at the collection site."));
        if(Search&&!Run.SearchTarget)
        {
            if(!Run.WaitingAtSpawn)Run.WaitingAtSpawn=Now;
            if(Now-Run.WaitingAtSpawn>=(Site->Creature?8.:2.)&&(!Seq.Pending&&!Run.Sent))
            {
                ++Run.Patrol;Run.Change(EPhase::Hunt,Now);Seq.Destination={};return ConfigurePolicy();
            }
        }
        if(Crest&&!Site->Chest)
        {
            ++Run.Patrol;Run.Change(EPhase::Hunt,Now);return Hold();
        }
        if(Task&&Task->Kind==ETask::Approach)return ConfigurePolicy();
        if(Gate)
        {
            const auto& Step=*Gate;
            const auto& World=Session->GetWorldObjects();
            const auto State=GateState(Step,World);
            if(FMath::Abs(Position.Location.Z-Step.Floor)>1.5)
                return Halt(A.Status+TEXT(" • Wrong floor for this mechanism"));
            if(Step.Pressure)
            {
                // The plate is collision-activated. Never send Use on it.
                if(Remaining>.25)
                {
                    Run.Walk=Goal;++Run.Revision;
                    return ConfigurePolicy();
                }
                if(!Run.Sent)Run.Sent=Now;
                return Hold();
            }
            Hold();
            const auto* Source=World.Find(Step.SwitchId);
            if(Source&&(Source->WeenieClassId!=Step.SwitchClass||uint32(Source->Position.CellId)!=Step.Cell||
                FVector2D::Distance(FVector2D(Source->Position.Location),Step.Point)>1.))
                return Halt(A.Status+TEXT(" • Unexpected mechanism on this server"));
            if(!Source||!CanUseControl(Step,*Source,State))
            {A.Status+=TEXT(" • Waiting for mechanism and gate");return true;}
            if(FVector2D::Distance(FVector2D(Position.Location),Step.Point)>2.5)
                return Halt(A.Status+TEXT(" • Cannot safely reach mechanism"));
            bool Busy=false,Ready=true;
            SnapshotData->TryGetBoolField(TEXT("busy"),Busy);SnapshotData->TryGetBoolField(TEXT("ready"),Ready);
            if(Busy||!Ready||!CanAct)return true;
            Intent->SetStringField(TEXT("status"),A.Status);
            Intent->SetNumberField(TEXT("item"),Step.SwitchId);
            if(Step.KeyClass)
            {
                if(Run.KeyUsed&&Now-Run.KeyUsed<2.)return true;
                const auto* Info=Appraisals.Find(Step.GateId);
                if(!Info||!Info->bSuccess||!Info->BoolProperties.Contains(3))
                {
                    if(Run.Inspected&&Now-Run.Inspected<4.)return true;
                    Run.Inspected=Now;
                    Intent->SetStringField(TEXT("action"),TEXT("identify"));return true;
                }
                if(Info->BoolProperties.FindRef(3))
                {
                    if(Run.KeyUsed)return Halt(TEXT("Door still locked. No second key use attempted."));
                    for(const auto& Pair:World)if(Pair.Value.WeenieClassId==Step.KeyClass&&C->IsOwnedInventoryItem(Pair.Value))
                    {
                        Run.KeyUsed=Now;Run.Inspected=0;
                        Appraisals.Remove(Step.GateId);
                        Intent->SetStringField(TEXT("action"),TEXT("apply_item"));
                        Intent->SetNumberField(TEXT("item"),uint32(Pair.Key));
                        Intent->SetNumberField(TEXT("target"),Step.GateId);
                        return true;
                    }
                    return Halt(TEXT("Missing the required key."));
                }
            }
            Intent->SetStringField(TEXT("action"),TEXT("use_world"));
            Intent->SetNumberField(TEXT("linked_gate"),Step.GateId);
            Run.Sent=Now;Seq.ConfirmedSwitch=0;
            return true;
        }
        if(Task&&Task->Kind!=ETask::Collect)
        {
            const uint32 Wanted=Search&&Task->Kind==ETask::Attune?9071:Task->Target;
            for(const auto& Pair:Session->GetWorldObjects())
            {
                const auto& O=Pair.Value;
                if((Visiting&&Object&&Pair.Key!=Object)||O.WeenieClassId!=Wanted||O.bIsPlayer||!O.IsSelectableWorldObject()||
                    (Briefing&&uint32(O.Position.CellId)!=HubQuest.HubCell)||
                    Meters(Here,ACEWaypoint::Coordinates(O.Position))>3.||FMath::Abs(O.Position.Location.Z-Position.Location.Z)>3.)continue;
                if(Visiting&&DefendHere())return true;
                if(Task->Kind==ETask::Purchase)
                {
                    if(C->GetOpenVendorGuid()!=Pair.Key)
                    {
                        Action(TEXT("use_world"),Pair.Key);return true;
                    }
                    for(const auto& Stock:C->GetVendorMerchandise())
                        if(Stock.WeenieClassId==Task->Output&&Stock.Name==Offer->Item)
                            return SendTask(Stock.Guid,Pair.Key,TEXT("buy"));
                    return Halt(Offer->Item+TEXT(" is not in the vendor's stock."));
                }
                if(Wanted==9071){Action(TEXT("use_world"),Pair.Key);return true;}
                if(Task->Kind==ETask::ExitTrial||Task->Kind==ETask::Visit)
                    return SendTask(Pair.Key,0,TEXT("use_world"));
                const auto Source=Ingredient(C,Task->Source);
                if(!Source)return Halt(TEXT("Unavailable ingredient: ")+ComponentName(Task->Source));
                return SendTask(Source,Pair.Key,Task->Kind==ETask::Attune?TEXT("apply_item"):TEXT("give"));
            }
            return ConfigurePolicy();
        }
        if(Site->Creature)
        {
            // Leave UCM time to open the corpse, even on a dry drop.
            if(!Run.WaitingAtSpawn)Run.WaitingAtSpawn=Now;
            if(AtNoble)
            {
                A.Status=Progress+TEXT(" • Waiting for the Olthoi Noble or its rubble");
                Run.LastProgress=Now;
            }
            if(!Site->Circuit.IsEmpty()&&Now-Run.WaitingAtSpawn>=8.)
            {
                Run.Patrol=(Run.Patrol+1)%(Site->Circuit.Num()+1);
                Run.Change(EPhase::Hunt,Now);
            }
            return ConfigurePolicy();
        }
        int32 Chest=0;
        if(Site->Chest)
        {
            for(const auto& Pair:Session->GetWorldObjects())
            {
                const auto& O=Pair.Value;
                if(O.WeenieClassId==Site->Chest&&uint32(O.Position.CellId)==Site->Cell&&O.IsSelectableWorldObject()&&
                    FVector::Dist(O.Position.Location,Site->Point)<1.5&&FVector::Dist(Position.Location,O.Position.Location)<3.)
                {Chest=Pair.Key;break;}
            }
            if(!Chest)return ConfigurePolicy();
            if(C->GetOpenExternalContainerGuid()!=Chest)
            {
                if(Site->Key&&!Run.KeyUsed)
                {
                    const auto Key=Ingredient(C,Site->Key);
                    if(!Key)return Halt(TEXT("Missing ")+ComponentName(Site->Key));
                    if(Action(TEXT("apply_item"),Key,Chest))Run.KeyUsed=Now;
                    return true;
                }
                Action(TEXT("use_world"),Chest);return true;
            }
        }
        for(const auto& Pair:Session->GetWorldObjects())
        {
            const auto& Item=Pair.Value;
            if(Chest)
            {
                if(Item.ContainerId!=Chest||Item.WeenieClassId!=Offer->WCID||Item.Name!=Offer->Item)continue;
            }
            else if(!Item.IsWorldLootable()||Item.WeenieClassId!=Offer->WCID||Item.Name!=Offer->Item||
                (uint32(Item.Position.CellId)>>16)!=(Site->Cell>>16)||
                (uint16(Site->Cell)&&uint32(Item.Position.CellId)!=Site->Cell)||FVector::Distance(Item.Position.Location,Site->Point)>1.5||
                FVector::Distance(Item.Position.Location,Position.Location)>3.)continue;
            bool Busy=false,Ready=true;
            SnapshotData->TryGetBoolField(TEXT("busy"),Busy);SnapshotData->TryGetBoolField(TEXT("ready"),Ready);
            if(Busy||!Ready)return ConfigurePolicy();
            if(!Chest&&RedirectInteraction(Item.Guid))return true;
            const auto Pickup=C->PlanInventoryPickup(Item.Guid,0,1,false);
            if(!Pickup.Container)return Halt(TEXT("Make room in your packs for ")+Offer->Item);
            MovementOwner.Empty();MoveExpires=0;FaceHeading.Reset();
            C->SendPutItemInContainer(Item.Guid,Pickup.Container,0,false);
            // Inventory can update before the pickup animation ends, even
            // on a loose floor item with no container to close. A gem use
            // or a combine during this interval can be rejected as busy.
            Run.TravelReadyAt=Now+2.;
            A.Status=TEXT("Picking up ")+Offer->Item;
            Run.Sent=Now;Seq.Before=Quantity(C,Offer->WCID);
            Intent=MakeShared<FJsonObject>();return true;
        }
        if(Crest&&Chest)
        {
            if(!Run.WaitingAtSpawn)Run.WaitingAtSpawn=Now;
            if(Now-Run.WaitingAtSpawn>4.)
            {
                Run.EmptyChests.Add(Chest);
                if(!Run.SearchTarget)++Run.Patrol;
                Run.Change(EPhase::Hunt,Now);return Hold();
            }
            return Hold();
        }
        return ConfigurePolicy();
    }
    // ACE marks some portals (e.g. Hidden Entrance) as NotUsable.
    // Walk to the trigger and wait for a real teleport instead of sending Use.
    if(Portal&&!Keeper&&Object&&Remaining<=9.)
    {
        const auto* Entrance=C->FindWorldObject(Object);
        if(Entrance&&Entrance->ItemUseable==1)
        {
            if(!Run.Walk||Run.Walk.GetValue()!=Goal){Run.Walk=Goal;++Run.Revision;}
            if(Now-Run.LastProgress>15.)return SkipPortal();
            const bool Ready=ConfigurePolicy();
            Profile->SetNumberField(TEXT("waypoint_radius"),.2);
            return Ready;
        }
    }
    if(Object&&(Portal||!TradeRubble)&&Remaining<=(Give?2.:9.))
    {
        if(!Portal&&DefendHere())return true;
        if(Portal)
        {
            A.Status=Keeper?TEXT("Requesting passage from ")+Leg.Name:TEXT("Entering ")+Leg.Name;
        }
        else
        {
            Run.Speaker=Object;
            if(Give)A.Status=(Q.HubCell?TEXT("Showing "):TEXT("Giving "))+Offer->Item+TEXT(" to ")+Q.Contact;
            else A.Status=TEXT("Waiting for ")+Q.Contact;
        }
        return Use(Object,Give);
    }
    if(!Object&&Remaining<(Hunt&&Site&&!Portal?3.:4.))
    {
        Run.Walk.Reset();
        if(Portal||!Hunt)
        {
            if(Now-Run.LastProgress>10.)
            {
                if(Portal)return SkipPortal();
                return Halt(Q.Contact+TEXT(" was not found at the meeting point."));
            }
            return ConfigurePolicy();
        }
        if(!Run.NextPatrolPoint(false,Now))return Halt(TEXT("No outdoor search area reached."));
        return ConfigurePolicy();
    }
    if(!Run.Walk||Meters(Here,Run.Walk.GetValue())<2.||Remaining<Meters(Here,Run.Walk.GetValue())||
        (Object&&Remaining<35.&&Meters(Goal,Run.Walk.GetValue())>1.))
    {
        Run.Walk=WalkPoint(Here,Goal,Hazards);++Run.Revision;
    }
    return ConfigurePolicy();
}

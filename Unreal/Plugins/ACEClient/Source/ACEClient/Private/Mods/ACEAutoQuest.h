#pragma once

#include "Mods/ACEPluginSubsystem.h"
#include "Mods/ACEDungeonPath.h"

class UACEDatSubsystem;
class UACEClientSubsystem;

namespace ACEAutoQuest
{
    // One authored interaction with a server-observable result. Do not
    // infer a connection from the nearest object named "Lever".
    struct FGateStep
    {
        const TCHAR* Name;
        uint32 Cell;
        FVector2D Point;
        uint32 SwitchId, SwitchClass, GateId, GateClass;
        uint32 KeyClass=0;
        double Floor=0;
        bool Pressure=false;
        // Only set when a one-way descent proves we passed this gate.
        TOptional<double> PassedBelow={};
    };
    enum class EGateState { Missing, Closed, Open, Mismatch };
    EGateState GateState(const FGateStep& Step,const TMap<int32,FACEWorldObject>& World);
    bool CanUseControl(const FGateStep& Step,const FACEWorldObject& Source,EGateState State);
    struct FTarget
    {
        uint32 WCID;
        FString Name;
        FString Plural() const;
    };
    struct FOffer
    {
        uint32 WCID;
        FString Item;
        uint32 Result; // Zero for XP-only rewards and Warden inspections.
        FString Label;
        uint32 Bonus=0; // Additional guaranteed item, e.g. a Special Token.
        uint32 Alternative=0;
    };
    // Named intermediate conversations. A zero input means use the NPC.
    // A zero output is a dialogue-only prerequisite.
    struct FContactStep
    {
        uint32 NPC;
        const TCHAR* Name;
        uint32 Cell;
        FVector Point;
        uint32 Input,Output;
        const TCHAR* Reply;
        const TCHAR* Alternate=nullptr;
    };
    struct FSearchRoute
    {
        TArray<FVector2D> Patrol;
        // The package revision owns the shared outdoor routes.
        TArray<TConstArrayView<FVector2D>> AdditionalPatrols;
        TConstArrayView<FVector2D> Area(int32 Number) const
        {
            return Number==0?TConstArrayView<FVector2D>(Patrol):AdditionalPatrols[Number-1];
        }
    };
    const FSearchRoute* ObjectiveSearch(uint32 Target);
    struct FQuest : FSearchRoute
    {
        FString Name, Flag, Counter;
        int32 MinLevel;
        uint32 NPC;
        FString Contact;
        FVector2D Meeting;
        TArray<FTarget> Targets;
        int32 Required;
        TArray<FString> Accepted;
        FString Reward, Refused;
        TArray<FGateStep> Gates={};
        TArray<FOffer> Offers={};
        uint32 HubCell=0;
        FString Prerequisite={};
        FString StartArea={};
        bool FullSet=false;
        int32 MaxLevel=0; // Zero means no upper limit.
        uint32 SourceNPC=0; // Only link an explicitly chosen producer of the required item.
        TArray<FContactStep> Contacts={};
        uint32 KillReward=0; // Verified item awarded on completion of a kill task.
        uint32 ProducedItem() const { return Offers.Num()==1?Offers[0].Result:KillReward; }
        bool PalenqualWeapon() const { return ProducedItem()>=11238&&ProducedItem()<=11240; }
        bool GatherAll=false; // Collect the entire delivery before handing anything over.
        uint32 ContractId=0;
        FString Guide={},Label={}; // Wiki title and distinct picker label. Name remains the route identifier.
        FString Access;
        FContactStep Briefing{};
        FString PriorReply;
        TArray<FGateStep> Controls;
        const FString& DisplayName() const { return Label.IsEmpty()?Name:Label; }
        bool Research() const { return NPC==37610; }
        bool PetShop() const { return Offers.Num()==1&&Offers[0].WCID==33930; }
        bool NeedsFigurine() const { return NPC==10978; }
        bool TrophyHunt() const { return !Offers.IsEmpty()&&!Targets.IsEmpty(); }
        bool OneTime() const { return HubCell||NeedsFigurine()||Flag==TEXT("fledgemastertuskrepeat"); }
        int32 Preparation(int32 Offer) const;
        FString PickupFlag() const;
        bool Matches(uint32 WCID) const
        {
            return Targets.ContainsByPredicate([WCID](const FTarget& T){return T.WCID==WCID;});
        }
    };
    const TArray<FQuest>& Catalog();
    // Package revisions are immutable. Switch only after stopping the previous run.
    bool LoadPackage(const FString& Directory,FString& Error);
    const FString& PackageRoot();
    bool ValidatePackage(const FString& Directory,FString& Error);
    uint64 PackageRevision();
    TConstArrayView<FGateStep> LinkedControls();
    uint32 DoorKey(uint32 Door);
    TConstArrayView<FVector> AvoidDoors(uint32 Block);
    TConstArrayView<FGateStep> ExitControls();
    struct FChoice { int32 Index,Offer; };
    // Series occupy a separate picker namespace. FRun always uses real quest indices.
    struct FQuestSeries
    {
        FString Name,Description;
        TArray<FChoice> Steps;
    };
    struct FSeriesProgress
    {
        int32 Next=INDEX_NONE,Completed=0;
        bool Partial() const {return Completed>0&&Next!=INDEX_NONE;}
    };
    inline int32 SeriesSelection(int32 I){return -2-I;}
    TConstArrayView<FQuestSeries> QuestSeries();
    const FQuestSeries* SeriesFor(int32 Selection);
    // Only used when the exact selected proof or old token is absent.
    FChoice AcquisitionChoice(int32 Index,int32 Offer);
    FVector2D Map(uint32 Block,double X,double Y);
    bool WithinTalkRange(const FACEPosition& Player,uint32 TargetCell,double Distance,double TargetZ);
    namespace Timaru
    {
        constexpr uint32 Keeper=11406;
        inline FVector2D Entrance(){return Map(0x1db6,76.6208,134.649);}
        bool OnPlateau(const FACEPosition& Position);
        bool NeedsPassage(const FQuest& Quest,const FACEPosition& Position);
    }
    // Cell-local dungeon coordinates must stay separate from the outdoor atlas.
    struct FCollectionSite
    {
        struct FStop {uint32 Cell;FVector Point;};
        uint32 Item, Portal;
        const TCHAR* Entrance;
        FVector2D Outside;
        uint32 EntryCell;
        FVector Arrival;
        uint32 Cell;
        FVector Point;
        uint32 Creature;
        TArray<FStop> Circuit={};
        uint32 Chest=0,Key=0;
        // Outdoor encounter triggered by an immediately preceding conversation.
        uint32 SpawnNPC=0;
        static bool SameRegion(uint32 A,uint32 B)
        {
            if((A>>16)!=(B>>16))return false;
            if((A>>16)!=0xd1)return true;
            // Ancient Caves reuses XY on three disconnected floors. These
            // are the connected cell ranges reached from its three portals.
            auto Floor=[](uint16 Id){return Id<0x718?0:Id<0xd02?1:2;};
            return Floor(uint16(A))==Floor(uint16(B));
        }
        bool Contains(uint32 Id) const {return Portal&&uint16(Id)>=256&&SameRegion(Cell,Id);}
        FStop Stop(int32 Index) const {return Circuit.IsValidIndex(Index-1)?Circuit[Index-1]:FStop{Cell,Point};}
    };
    const FCollectionSite* CollectionSite(uint32 Item,uint32 Camp=0);
    const FCollectionSite* CollectionLeg(const FCollectionSite* Goal,uint32 Cell,const FCollectionSite*& Next);
    TConstArrayView<FCollectionSite> CollectionSites();
    bool IsTrial(uint32 Cell);
    enum class ETask { Collect, Combine, Exchange, Purchase, EnterTrial, ExitTrial, Attune, Visit, Approach, Gate };
    struct FTask
    {
        ETask Kind;
        uint32 Output;
        int32 Count=1;
        uint32 Source=0,Target=0;
        int32 Quest=INDEX_NONE;
        uint32 Camp=0; // Some haft classes drop in more than one camp.
        const FContactStep* Contact=nullptr; // Points into the immutable catalog.
        const FGateStep* Mechanism=nullptr;
        uint32 Search=0;
    };
    namespace Tower
    {
        enum : uint32 { Ridge, Stair, Shaft, Entry };
        inline constexpr uint32 Pickups[]={25977,25979,25980,25958,25959,25960};
        bool Tassel(uint32 Item);
        FCollectionSite Site(const FQuest& Q,const FTask& Task);
        bool AtStop(const FTask& Task,const FCollectionSite& Site,uint32 Cell,FVector Here);
        FCollectionSite CrestSearch(int32 Index);
    }
    struct FSequence
    {
        TArray<FTask> Steps;
        int32 Cursor=0;
        int32 Selection=INDEX_NONE,Choice=0;
        FOffer Objective={};
        FString Error;
        FCollectionSite Destination={};
        int32 SourceGuid=0,TargetGuid=0,Before=0;
        double Pending=0,NextUse=0;
        bool Confirmed=false;
        bool CombineBusy=false;
        int32 BusyRetries=0;
        double SpawnSince=0;
        bool RetriedSpawn=false;
        int32 Retries=0,Gate=0;
        int32 RepliesDue=0;
        bool NeedsSpirits=false;
        uint32 FinishedWeapon=0;
        int32 WeaponGuid=0;
        int32 HivePortal=0;
        double UsedGate=0;
        const FGateStep* Lever=nullptr;
        uint32 ConfirmedSwitch=0;
        const FGateStep* UnseenGate=nullptr;
        const FTask* Current() const {return Steps.IsValidIndex(Cursor)?&Steps[Cursor]:nullptr;}
        void Plan(int32 Index,int32 Offer,const TMap<uint32,int32>& Owned,uint32 Cell,int32 Submitted=0);
        void Advance();
        bool RetrySpawnVisit();
    private:
        void ResetStep();
    };
    FString ComponentName(uint32 Id);
    FString ComponentFlag(uint32 Id);
    int64 PickupDelay(uint32 Id);
    struct FStamp
    {
        int32 Count=0, Max=-1;
        int64 Last=0, Delay=0;
        bool Locked(int64 Now) const {return (Max>0 && Count>=Max) || Last+Delay>Now;}
    };
    namespace Palenqual
    {
        struct FBoon
        {
            const TCHAR* Name;
            const TCHAR* Effect[3]; // Stave, Hoeroa, Kalindan
            int32 Level;
            const TCHAR* Timer;
            FContactStep Trade;
            FCollectionSite::FStop Surface;
            FVector2D Exit;
        };
        TConstArrayView<FBoon> Boons();
        const FBoon* Hive(uint32 Cell);
        const FBoon* ForRubble(uint32 Item);
        uint32 Weapon(uint32 Base,uint32 Mask);
        FString WeaponName(uint32 Id);
        struct FStock
        {
            uint32 WeaponId=0,Attached=0;
            int32 Guid=0;
            bool Ambiguous=false;
            uint32 Rubble=0,Totems=0;
            void Add(uint32 Base,uint32 Item,int32 Id);
        };
        FString Plan(FSequence& Out,uint32 Base,uint32 Mask,const FStock& Stock,
            int32 Level,const TMap<FString,FStamp>& Stamps,int64 Now);
    }
    enum class EPhase { Meet, Hunt, Return, Confirm };
    enum class ETravel { None, Summon, Direct, Spell, Lifestone };
    struct FStone
    {
        TOptional<FVector2D> Location;
        FVector2D Entrance=FVector2D::ZeroVector;
        uint32 WCID=0;
        bool Seen=false;
    };
    struct FTravel
    {
        ETravel Kind=ETravel::None;
        int32 Key=0; // Gem class, recall spell, or -1 for the bound stone
        int32 Item=0;
        FString Name;
        FVector2D Exit=FVector2D::ZeroVector;
        uint32 Destination=0,Original=0;
        double Cost=0;
    };
    // Scoped to one outdoor search. A patrol waypoint change must not
    // discard evidence of a recent hit or replay a movement obstruction.
    struct FHuntDefense
    {
        struct FHit { double Time; int32 Amount; };
        TArray<FHit> Hits;
        int32 Health=0, MaxHealth=0;
        TOptional<int32> LastBlock;
        uint32 Target=0;
        double Until=0;
        FVector2D LastPosition=FVector2D::ZeroVector;
        double StationarySince=0;
        void ObservePosition(double Now,FVector2D Here,double LastAttack,uint32 CloseAttacker);
        void Update(double Now,int32 HP,int32 MaxHP,int32 CloseCount,uint32 CloseAttacker,
            TOptional<int32> BlockSerial,uint32 Blocker);
    };
    // A final kill can advance to Return before the corpse is created.
    // Keep the pickup with the run, independent of route and phase changes.
    struct FRareLoot
    {
        double CheckUntil=0,Deadline=0,RetryAt=0;
        uint32 Corpse=0,Item=0,ClassId=0;
        int32 Expected=0;
        TSet<uint32> Collected;
        TArray<FString> Announced;
        void Observe(const FString& Player,const FString& Text,double Now);
        bool Decide(const FJsonObject& Snapshot,double Now,TSharedPtr<FJsonObject>& Intent,FString& Status);
    };
    struct FOutdoorPortals
    {
        ACEDungeonPath::FPortals Grid;
        uint32 Block=0;
        TOptional<FVector> Detour;
        FVector Goal=FVector::ZeroVector;
        double RetryAt=0;
        int32 PendingCorpse=0;
        double CorpseUntil=0;
        // Short-lived local collision evidence, independent of live portals.
        struct FContact {FVector Point;double Until;};
        TArray<FContact> Contacts;
        bool NoteContact(FVector Point,double Now);
        void Refresh(const FACEPosition& Player,const TMap<int32,FACEWorldObject>& World,UACEDatSubsystem* Dat);
        FVector Local(const FACEPosition& Position) const;
        bool Redirect(const FACEPosition& Player,const FACEPosition& To,UACEDatSubsystem* Dat,double Now,TSharedPtr<FJsonObject>& Intent);
        void Steer(const FACEPosition& Player,const TMap<int32,FACEWorldObject>& World,UACEDatSubsystem* Dat,
            double Now,int32 Open,FRareLoot& Rares,TSharedPtr<FJsonObject>& Intent);
    };

    struct FRun
    {
        FSequence Sequence;
        uint32 Fetishes=0;
        FHuntDefense Defense;
        FRareLoot Rares;
        // Retain the interrupted approach while UCM clears the way. An
        // open container or a new quest step ends this preference.
        uint32 LootCorpse=0;
        double LootUntil=0;
        FString LootCreatureName;
        bool DefendLoot(const FQuest& Quest,FJsonObject& Snapshot,FJsonObject& Profile,
            uint32 Attacker,double AttackAge,double Now);
        FOutdoorPortals Portals;
        int32 Index=INDEX_NONE, Kills=0, Patrol=0, Attempts=0, Revision=0;
        int32 Offer=0, ItemGuid=0, ResultBefore=0, BonusBefore=0, StackBefore=0;
        int32 Followup=INDEX_NONE, FinalChoice=INDEX_NONE;
        double WaitingAtSpawn=0;
        enum class ESpawnAction { Wait, Move, Revisit, Expired };
        ESpawnAction CheckSpawn(double Now,bool Occupied);
        TSharedPtr<FJsonObject> FocusSpawnLoot(FJsonObject& Snapshot) const;
        FCollectionSite::FStop SpawnStop() const;
        bool Patrolling=false,Transferring=false,SurveyProgress=false;
        int32 SearchArea=0;
        uint32 SearchTarget=0;
        int32 SearchObject=0;
        const FSearchRoute& SearchRoute() const;
        TSet<int32> Surveyed;
        TOptional<FVector2D> LastAreaCheck;
        void ResetSearch();
        bool NextArea(double Now);
        TSet<int32> Searched,EmptyChests;
        int32 BlockedPoints=0;
        FVector2D SearchPosition=FVector2D::ZeroVector;
        FVector2D ClosestPosition=FVector2D::ZeroVector,LastWalkPosition=FVector2D::ZeroVector;
        double ClosestDistance=MAX_dbl,WalkedSinceProgress=0;
        int32 WalkRevision=INDEX_NONE;
        double BestWalkDistance=MAX_dbl,LastWalkAttempt=0,StalledSeconds=0;
        uint32 RetryBlock=0;
        FVector RetryPosition=FVector::ZeroVector;
        int32 InteriorRetries=0;
        uint32 SightId=0;
        uint32 SightRoom=0;
        double SightZ=0;
        FVector2D SightPoint=FVector2D::ZeroVector;
        TMap<uint32,double> DeferredSightings;
        EPhase Phase=EPhase::Meet;
        bool Reward=false, Failed=false, WaitingForPortal=false, AcceptedFigurine=false;
        bool PriorHubReward=false;
        uint32 PortalWCID=0;
        int32 NetworkCell=0;
        double Started=0, Sent=0, LastProgress=0, Best=MAX_dbl;
#if !UE_BUILD_SHIPPING
        double NextTrace=0;
#endif
        int32 Teleport=INDEX_NONE;
        int32 Speaker=0;
        FDelegateHandle Dialogue;
        TOptional<FVector2D> Walk;
        TArray<FACEWaypointLandmark> Plan;
        TSet<FString> Avoid;
        TSet<int32> Tried;
        TSet<int32> ExistingGateways;
        int32 GemStack=0;
        TSet<FString> Access;
        FTravel Travel;
        uint32 PortalCell=0;
        TArray<FVector> Gallery;
        bool ApproachPlanned=false,Overland=false;
        int32 GateIndex=0;
        double KeyUsed=0,Inspected=0;
        double RetryPath=0,JumpAt=0;
        FVector Landing=FVector::ZeroVector;
        bool WaitingForGateway=false,Recovering=false,AllowGems=true,AllowRescue=false,SummonSpent=false;
        double TravelStarted=0,TravelReadyAt=0;
        void EnterPatrol(FVector2D Here,double Now);
        bool SearchLoop(FVector2D Here,FVector2D Goal);
        bool WaypointStalled(const FJsonObject* Intent,double Now);
        bool RetryWalk(const FACEPosition& Player,double Now);
        bool RecoverLanding(const FACEPosition& Player,double Now);
        void Track(uint32 Id,FVector2D At,double Now,uint32 Room=0,double Z=0);
        bool NextPatrolPoint(bool Blocked,double Now);
        bool RecoverBlockedRoute();
        void LocateHive(const FACEPosition& Position,const TMap<int32,FACEWorldObject>& World,double Now);
        void Change(EPhase Next,double Now);
    };
    TSharedPtr<FJsonObject> Point(FVector2D Map,double Height);
    TArray<FACEWaypointLandmark> Plan(FVector2D Here,FVector2D Goal,FRun& Run,int32 Level,
        TConstArrayView<FTravel> Choices={},TConstArrayView<FStone> Stones={});
    bool IsHub(uint32 Cell);
    bool HubExit(FRun& Run,const FString& Access,FVector2D Goal,int32 Level);
    bool CanTravelTo(uint32 Cell);
    TArray<FTravel> Choices(UACEClientSubsystem* Client,const FRun& Run,const TMap<int32,FVector2D>& Links={});
    bool AvailableGem(UACEClientSubsystem* Client,const FACEWorldObject& Item,int32 Class);
    TOptional<FTravel> DirectGem(UACEClientSubsystem* Client,int32 Class);
    int32 NewGateway(const TMap<int32,FACEWorldObject>& Objects,const FRun& Run,FVector2D Here);
    FVector2D WalkPoint(FVector2D Here,FVector2D Goal,const TArray<FVector2D>& Hazards);
    void Configure(const FQuest& Quest,const FRun& Run,FJsonObject& Profile,double Height,bool Engage);
    bool DefendAtContact(const FQuest& Quest,const FRun& Run,FJsonObject& Snapshot,FJsonObject& Profile,
        uint32 Attacker,double Age);
}

struct FACEAutoQuestState
{
    TWeakPtr<class FACESession> Session;
    FString Server;
    int32 Player=0, Selected=INDEX_NONE, SelectedOffer=0;
    uint32 SelectedFetishes=0;
    ACEAutoQuest::Palenqual::FStock WeaponStock(uint32 Base) const;
    TMap<FString,ACEAutoQuest::FStamp> Stamps;
    double Requested=0, Received=0;
    bool Unsupported=false, Running=false, AllowGems=true, AllowRescue=false;
    bool RewardsDirty=false;
    FString Status;
    ACEAutoQuest::FRun Run;
    // The two stable portal ties can outlive a login. Never persist the
    // last-used portal or reuse another character's observations.
    TMap<int32,FVector2D> Links;
    FString LinkFile;
    int32 WatchingRecall=0;
    double WatchUntil=0.;
    void LoadPortalLinks(const FString& Root);
    void SavePortalLinks() const;
    void CheckRecall(double Now);
    ACEAutoQuest::FStone Stones[2]; // sanctuary and linked lifestone
    FString StoneStatus;
    double NextStoneCheck=0;
    void RefreshStones(double Now,bool Force=false);
    int32 PendingLink=0;
    TOptional<FVector2D> PendingExit;
    double LinkDeadline=0;
    void ObserveLinkCast(int32 Spell,int32 Target,double Now);

    void Finish(const FString& Reason);
    bool Checking(double Now) const;
    void RecordReward(int64 UnixNow);
    void FlushRewards(const FString& Root);
    void SuggestSeries();
    ACEAutoQuest::FSeriesProgress SeriesProgress(const ACEAutoQuest::FQuestSeries& Series) const;
    int32 NextStep(const ACEAutoQuest::FQuestSeries& Series) const {return SeriesProgress(Series).Next;}
    FString ActionLabel() const;
    FString Progress(const ACEAutoQuest::FQuestSeries& Series) const;
    FString Blocked(int32 Index,int32 Level,int64 UnixNow) const;
    void Observe(const FString& Text,const FString& Sender,int32 Type,double Now);
};

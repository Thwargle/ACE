#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEPluginVM.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

namespace ACEAutoQuest
{
namespace Package
{
using FRow=TSharedPtr<FJsonObject>;
using FRows=TArray<TSharedPtr<FJsonValue>>;
static const FRows& Rows(const FRow& R,const TCHAR* Field)
{
    static const FRows Empty;
    const FRows* Values=nullptr;
    return R&&R->TryGetArrayField(Field,Values)?*Values:Empty;
}
static double Number(const FRow& R,const TCHAR* Field,double Default=0)
{
    double Value;
    return R&&R->TryGetNumberField(Field,Value)&&FMath::IsFinite(Value)?Value:Default;
}
static uint32 Id(const FRow& R,const TCHAR* Field,uint32 Default=0)
{
    uint32 Value;
    return R&&R->TryGetNumberField(Field,Value)?Value:Default;
}
static FString String(const FRow& R,const TCHAR* Field)
{
    FString Text;
    if(R)R->TryGetStringField(Field,Text);
    return Text;
}
static FVector2D XY(const FRow& R){return {Number(R,TEXT("X")),Number(R,TEXT("Y"))};}
static FVector Point(const FRow& R)
{
    return {Number(R,TEXT("PointX")),Number(R,TEXT("PointY")),Number(R,TEXT("PointZ"))};
}

struct FComponent { FString Name,Flag; int64 Delay; };
struct FRevision
{
    FString Directory,Problem;
    FACEPluginVM Policy;
    TArray<FQuest> Quests;
    TArray<FQuestSeries> Series;
    TArray<TArray<FVector2D>> Atlas;
    TMap<uint32,FSearchRoute> Objectives;
    TArray<FCollectionSite> Sites;
    TMap<uint32,FComponent> Components;
    TMap<uint32,uint32> Keys;
    TMap<uint32,TArray<FVector>> Avoid;
    TArray<FGateStep> Exits,Linked;
    TSharedPtr<FJsonObject> Camps=MakeShared<FJsonObject>();
    // Legacy contact and site APIs expose constant string pointers. Own the
    // storage together with the revision, including through plan execution.
    TArray<FString> Strings;
    const TCHAR* Text(const FRow& R,const TCHAR* Field)
    {
        Strings.Add(String(R,Field));
        return *Strings.Last();
    }
    FContactStep Contact(const FRow& R)
    {
        return {Id(R,TEXT("NPC")),Text(R,TEXT("Name")),Id(R,TEXT("Cell")),Point(R),
            Id(R,TEXT("Input")),Id(R,TEXT("Output")),Text(R,TEXT("Reply")),
            R&&R->HasField(TEXT("Alternate"))?Text(R,TEXT("Alternate")):nullptr};
    }
    bool Gates(const FRow& J,const TCHAR* Key,TArray<FGateStep>& Out)
    {
        for(const auto& V:Rows(J,Key))
        {
            auto R=V->AsObject();
            FGateStep G{Text(R,TEXT("Name")),Id(R,TEXT("Cell")),XY(R),Id(R,TEXT("SwitchId")),
                Id(R,TEXT("SwitchClass")),Id(R,TEXT("GateId")),Id(R,TEXT("GateClass")),
                Id(R,TEXT("KeyClass")),Number(R,TEXT("Floor")),!!Id(R,TEXT("Pressure"))};
            if(!G.Cell||!G.GateId||!G.GateClass||!G.SwitchId||!G.SwitchClass)return false;
            if(R->HasField(TEXT("PassedBelow")))G.PassedBelow=Number(R,TEXT("PassedBelow"));
            Out.Add(G);
        }
        return true;
    }
    bool Read(const FRow& Root)
    {
        if(Id(Root,TEXT("Schema"))!=1||!Gates(Root,TEXT("Exits"),Exits)||!Gates(Root,TEXT("LinkedDoors"),Linked))return false;
        for(const auto& V:Rows(Root,TEXT("AvoidDoors")))
        {
            auto R=V->AsObject();
            const uint32 Block=Id(R,TEXT("Block"));
            if(!Block||Block>0xffff||!R->HasField(TEXT("X"))||!R->HasField(TEXT("Y"))||!R->HasField(TEXT("Z")))return false;
            auto& Points=Avoid.FindOrAdd(Block);
            if(Points.Num()>=64)return false;
            Points.Emplace(XY(R),Number(R,TEXT("Z")));
        }
        const FRow* Doors=nullptr;
        if(!Root->TryGetObjectField(TEXT("Doors"),Doors))return false;
        for(const auto& Pair:(*Doors)->Values)
        {
            uint32 Door=0,Key=0;
            if(!LexTryParseString(Door,*Pair.Key)||!Pair.Value->TryGetNumber(Key)||!Door||!Key)return false;
            Keys.Add(Door,Key);
        }
        for(const auto& V:Rows(Root,TEXT("Components")))
        {
            auto R=V->AsObject();
            Components.Add(Id(R,TEXT("WCID")),FComponent{String(R,TEXT("Name")),String(R,TEXT("Flag")),Id(R,TEXT("Delay"),72000)});
        }
        for(const auto& V:Rows(Root,TEXT("Sites")))
        {
            auto R=V->AsObject();
            FCollectionSite S{Id(R,TEXT("Item")),Id(R,TEXT("Portal")),Text(R,TEXT("Entrance")),XY(R),
                Id(R,TEXT("EntryCell")),{Number(R,TEXT("ArrivalX")),Number(R,TEXT("ArrivalY")),Number(R,TEXT("ArrivalZ"))},
                Id(R,TEXT("Cell")),Point(R),Id(R,TEXT("Creature")),{},Id(R,TEXT("Chest")),Id(R,TEXT("Key"))};
            if(!S.Item||!*S.Entrance||S.Outside.GetAbsMax()>102.)return false;
            S.SpawnNPC=Id(R,TEXT("SpawnNPC"));
            if(S.SpawnNPC&&(S.Portal||!S.Creature||!S.Cell))return false;
            for(const auto& Value:Rows(R,TEXT("Circuit")))
            {
                auto Stop=Value->AsObject();
                if(S.SpawnNPC&&(!Id(Stop,TEXT("Cell"))||(Id(Stop,TEXT("Cell"))>>16)!=(S.Cell>>16)))return false;
                S.Circuit.Add({Id(Stop,TEXT("Cell")),FVector(XY(Stop),Number(Stop,TEXT("Z")))});
            }
            const auto Name=FString::FromInt(S.Item);
            if(S.Portal&&!Camps->HasField(Name))Camps->SetNumberField(Name,S.Portal);
            Sites.Add(MoveTemp(S));
        }
        // Shared routes are compact EW,NS pairs in the package. Parse once,
        // even when dozens of reward choices hunt the same population.
        for(const auto& V:Rows(Root,TEXT("PatrolAtlas")))
        {
            FString Line;
            if(!V->TryGetString(Line)||Line.IsEmpty())return false;
            auto& Path=Atlas.AddDefaulted_GetRef();
            TCHAR* Context=nullptr;
            for(TCHAR* Pair=FCString::Strtok(Line.GetCharArray().GetData(),TEXT(" "),&Context);
                Pair;Pair=FCString::Strtok(nullptr,TEXT(" "),&Context))
            {
                TCHAR* Comma=FCString::Strchr(Pair,',');
                if(!Comma)return false;
                *Comma=0;
                FVector2D P;
                if(!LexTryParseString(P.X,Pair)||!LexTryParseString(P.Y,Comma+1)||P.ContainsNaN()||P.GetAbsMax()>102.)return false;
                Path.Add(P);
            }
            if(Path.IsEmpty())return false;
        }
        auto ReadRoute=[&](const FRow& J,FSearchRoute& Q)
        {
            for(const auto& V:Rows(J,TEXT("Patrol")))
            {
                const FRow* Stop=nullptr;
                FVector2D P;
                if(!V->TryGetObject(Stop)||!(*Stop)->TryGetNumberField(TEXT("X"),P.X)||
                    !(*Stop)->TryGetNumberField(TEXT("Y"),P.Y)||P.ContainsNaN()||P.GetAbsMax()>102.)return false;
                Q.Patrol.Add(P);
            }
            TSet<int32> References;
            for(const auto& V:Rows(J,TEXT("AdditionalPatrols")))
            {
                int32 Route;
                if(Q.Patrol.IsEmpty()||!V->TryGetNumber(Route)||!Atlas.IsValidIndex(Route)||References.Contains(Route))return false;
                References.Add(Route);
                Q.AdditionalPatrols.Add(Atlas[Route]);
            }
            return true;
        };
        for(const auto& Entry:Rows(Root,TEXT("ObjectiveSearches")))
        {
            const FRow* J=nullptr;
            FSearchRoute Route;
            if(!Entry->TryGetObject(J)||!ReadRoute(*J,Route)||Route.Patrol.IsEmpty()||Rows(*J,TEXT("Targets")).IsEmpty())return false;
            for(const auto& V:Rows(*J,TEXT("Targets")))
            {
                const FRow* Target=nullptr;
                if(!V->TryGetObject(Target))return false;
                const uint32 Key=Id(*Target,TEXT("WCID"));
                if(!Key||Objectives.Contains(Key))return false;
                Objectives.Add(Key,Route);
            }
        }
        for(const auto& Entry:Rows(Root,TEXT("Quests")))
        {
            auto J=Entry->AsObject();
            FQuest Q{};
            Q.Name=String(J,TEXT("Name"));Q.Flag=String(J,TEXT("Flag"));Q.Counter=String(J,TEXT("Counter"));
            Q.MinLevel=Id(J,TEXT("MinLevel"));Q.NPC=Id(J,TEXT("NPC"));Q.Contact=String(J,TEXT("Contact"));Q.Meeting=XY(J);
            Q.Required=Id(J,TEXT("Required"));Q.Reward=String(J,TEXT("Reward"));Q.Refused=String(J,TEXT("Refused"));
            Q.HubCell=Id(J,TEXT("HubCell"));Q.Prerequisite=String(J,TEXT("Prerequisite"));Q.StartArea=String(J,TEXT("StartArea"));
            Q.FullSet=!!Id(J,TEXT("FullSet"));Q.MaxLevel=Id(J,TEXT("MaxLevel"));Q.SourceNPC=Id(J,TEXT("SourceNPC"));
            Q.KillReward=Id(J,TEXT("KillReward"));Q.GatherAll=!!Id(J,TEXT("GatherAll"));Q.ContractId=Id(J,TEXT("ContractId"));
            Q.Guide=String(J,TEXT("Guide"));Q.Label=String(J,TEXT("Label"));
            if(!Q.NPC||Q.Name.IsEmpty()||Q.Contact.IsEmpty()||Q.Meeting.GetAbsMax()>102.)return false;
            if(Q.HubCell)
            {
                const FRow* Briefing=nullptr;
                if(!J->TryGetObjectField(TEXT("Briefing"),Briefing))return false;
                Q.Access=String(J,TEXT("Access"));
                Q.Briefing=Contact(*Briefing);
                Q.PriorReply=String(*Briefing,TEXT("AlreadyRewarded"));
                if(!Q.Access.StartsWith(TEXT("fachub"))||Q.Briefing.NPC!=Q.NPC||Q.Briefing.Cell!=Q.HubCell||!*Q.Briefing.Reply)return false;
            }
            for(const auto& V:Rows(J,TEXT("Accepted")))Q.Accepted.Add(V->AsString());
            if(!ReadRoute(J,Q))return false;
            for(const auto& V:Rows(J,TEXT("Targets")))
            {
                auto R=V->AsObject();
                Q.Targets.Add({Id(R,TEXT("WCID")),String(R,TEXT("Name"))});
            }
            for(const auto& V:Rows(J,TEXT("Offers")))
            {
                auto R=V->AsObject();
                if(!Id(R,TEXT("WCID")))return false;
                Q.Offers.Add({Id(R,TEXT("WCID")),String(R,TEXT("Item")),Id(R,TEXT("Result")),
                    String(R,TEXT("Label")),Id(R,TEXT("Bonus")),Id(R,TEXT("Alternative"))});
            }
            for(const auto& V:Rows(J,TEXT("Contacts")))
            {
                auto Stop=Contact(V->AsObject());
                if(!Stop.NPC||!*Stop.Name||!*Stop.Reply)return false;
                Q.Contacts.Add(Stop);
            }
            if(!Gates(J,TEXT("Gates"),Q.Gates)||!Gates(J,TEXT("Controls"),Q.Controls))return false;
            if(Q.Offers.IsEmpty()&&Q.Patrol.IsEmpty()&&!Q.Research())return false;
            if(Q.Research()&&Q.Contacts.Num()<11)return false;
            Quests.Add(MoveTemp(Q));
        }
        // Optional package-defined runs. Never bind to array positions or to a
        // particular campaign. Fail a broken update before replacing the live revision.
        for(const auto& Field:Root->Values)
        {
            if(!FStringView(*Field.Key).EndsWith(TEXT("Run")))continue;
            const FRow* Row=nullptr;
            if(!Field.Value->TryGetObject(Row))return false;
            FQuestSeries Group;
            Group.Name=String(*Row,TEXT("Name")).TrimStartAndEnd();
            Group.Description=String(*Row,TEXT("Description"));
            if(Group.Name.IsEmpty()||Series.ContainsByPredicate([&](const auto& S){return S.Name==Group.Name;}))return false;
            TSet<FString> Seen;
            for(const auto& V:Rows(*Row,TEXT("Steps")))
            {
                const FRow* Step=nullptr;
                if(!V->TryGetObject(Step))return false;
                const FString Flag=String(*Step,TEXT("Flag"));
                if(Flag.IsEmpty()||Seen.Contains(Flag))return false;
                Seen.Add(Flag);
                const uint32 Proof=Id(*Step,TEXT("Proof"));
                if(!Proof&&(*Step)->HasField(TEXT("Proof")))return false;
                FChoice Match{INDEX_NONE,0};
                for(int32 I=0;I<Quests.Num();++I)
                {
                    const auto& Q=Quests[I];
                    if(Q.Flag!=Flag||Q.PalenqualWeapon())continue;
                    const int32 Offer=Q.Offers.IndexOfByPredicate([Proof](const FOffer& O){return O.WCID==Proof;});
                    if(Proof?Offer==INDEX_NONE:!Q.Offers.IsEmpty())continue;
                    if(Match.Index!=INDEX_NONE)return false;
                    Match={I,Proof?Offer:0};
                }
                if(Match.Index==INDEX_NONE)return false;
                Group.Steps.Add(Match);
            }
            if(Group.Steps.IsEmpty())return false;
            Series.Add(MoveTemp(Group));
        }
        Series.Sort([](const auto& A,const auto& B){return A.Name<B.Name;});
        return !Quests.IsEmpty()&&!Sites.IsEmpty()&&!Components.IsEmpty();
    }

    bool Load(const FString& Dir,FString& Error)
    {
        Error=TEXT("Update Auto Quest in Plugin Manager. A complete v0.2 or later package is required.");
        FString Json,Script;
        for(const auto* Path:{TEXT("data/catalog.json"),TEXT("data/portals.txt"),TEXT("data/travel.txt"),TEXT("main.lua")})
        {
            const int64 Size=IFileManager::Get().FileSize(*(Dir/Path));
            if(Size<=0||Size>8*1024*1024)return false;
        }
        FRow Root;
        if(!FFileHelper::LoadFileToString(Json,*(Dir/TEXT("data/catalog.json")))||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root)||!Read(Root)||
            !FFileHelper::LoadFileToString(Script,*(Dir/TEXT("main.lua")))||!Policy.Load(Script,Error))return false;
        Directory=Dir;Error.Empty();
        return true;
    }
};
static TUniquePtr<FRevision>& Current()
{
    static TUniquePtr<FRevision> Revision;
    return Revision;
}
static FRevision& Active()
{
    auto& Data=Current();
    if(!Data)
    {
        Data=MakeUnique<FRevision>();
#if WITH_DEV_AUTOMATION_TESTS
        if(GIsAutomationTesting)
        {
            auto Plugin=IPluginManager::Get().FindPlugin(TEXT("ACEClient"));
            if(Plugin&&!Data->Load(Plugin->GetBaseDir()/TEXT("ClientMods/autoquest"),Data->Problem))
                UE_LOG(LogTemp,Error,TEXT("Auto Quest package error: %s"),*Data->Problem);
        }
#endif
    }
    return *Data;
}
}

static uint64 Generation=1;
bool ValidatePackage(const FString& Directory,FString& Error)
{
    Package::FRevision Candidate;
    return Candidate.Load(Directory,Error);
}
bool LoadPackage(const FString& Directory,FString& Error)
{
    auto Next=MakeUnique<Package::FRevision>();
    if(!Next->Load(Directory,Error))return false;
    Package::Current()=MoveTemp(Next);
    ++Generation;
    return true;
}
const FString& PackageRoot(){return Package::Active().Directory;}
uint64 PackageRevision(){return Generation;}
TConstArrayView<FGateStep> LinkedControls(){return Package::Active().Linked;}
const TArray<FQuest>& Catalog(){return Package::Active().Quests;}
const FSearchRoute* ObjectiveSearch(uint32 Target){return Package::Active().Objectives.Find(Target);}
TConstArrayView<FQuestSeries> QuestSeries(){return Package::Active().Series;}
const FQuestSeries* SeriesFor(int32 Selection)
{
    if(Selection>=INDEX_NONE)return nullptr;
    const auto Groups=QuestSeries();
    const int32 I=-2-Selection;
    return Groups.IsValidIndex(I)?&Groups[I]:nullptr;
}
TConstArrayView<FCollectionSite> CollectionSites(){return Package::Active().Sites;}
TConstArrayView<FGateStep> ExitControls(){return Package::Active().Exits;}
TConstArrayView<FVector> AvoidDoors(uint32 Block)
{
    if(const auto* Points=Package::Active().Avoid.Find(Block))return *Points;
    return {};
}
uint32 DoorKey(uint32 Door){return Package::Active().Keys.FindRef(Door);}
FString ComponentName(uint32 Item){return Package::Active().Components.FindRef(Item).Name;}
FString ComponentFlag(uint32 Item){return Package::Active().Components.FindRef(Item).Flag;}
int64 PickupDelay(uint32 Item)
{
    const auto* Row=Package::Active().Components.Find(Item);
    return Row?Row->Delay:72000;
}

void FSequence::Plan(int32 Index,int32 Offer,const TMap<uint32,int32>& Owned,uint32 Cell,int32 Submitted)
{
    using namespace Package;
    *this={};Selection=Index;Choice=Offer;
    Error=TEXT("Invalid Auto Quest plan. Update the plugin and try again.");
    if(!Catalog().IsValidIndex(Index))return;
    const auto& Q=Catalog()[Index];
    const uint32 Goal=Q.Offers.IsValidIndex(Offer)?Q.Offers[Offer].WCID:0;
    auto Input=MakeShared<FJsonObject>();
    Input->SetNumberField(TEXT("npc"),Q.NPC);
    Input->SetNumberField(TEXT("goal"),Goal);
    Input->SetNumberField(TEXT("cell"),Cell);
    Input->SetNumberField(TEXT("credit"),Submitted);
    Input->SetNumberField(TEXT("gates"),Q.Gates.Num());
    Input->SetNumberField(TEXT("controls"),Q.Controls.Num());
    Input->SetBoolField(TEXT("full"),Q.FullSet);
    Input->SetBoolField(TEXT("gather"),Q.GatherAll);
    Input->SetBoolField(TEXT("trial"),IsTrial(Cell));
    auto Stock=MakeShared<FJsonObject>();
    for(const auto& Pair:Owned)if(Pair.Value>0)Stock->SetNumberField(FString::FromInt(Pair.Key),Pair.Value);
    Input->SetObjectField(TEXT("stock"),Stock);
    Input->SetObjectField(TEXT("camps"),Active().Camps);
    FRows Contacts;
    auto Inside=[Cell](uint32 Item){auto* Site=CollectionSite(Item);return Site&&Site->Contains(Cell);};
    bool InSite=Inside(Goal);
    for(const auto& Stop:Q.Contacts)
    {
        auto V=MakeShared<FJsonObject>();
        V->SetNumberField(TEXT("input"),Stop.Input);
        V->SetNumberField(TEXT("output"),Stop.Output);
        Contacts.Add(MakeShared<FJsonValueObject>(V));
        if(Stop.Input&&Inside(Stop.Input))InSite=true;
    }
    Input->SetBoolField(TEXT("inside"),InSite);
    Input->SetArrayField(TEXT("contacts"),Contacts);
    FRow Intent;
    FString Detail;
    if(!Active().Policy.Step(Input,MakeShared<FJsonObject>(),Intent,Detail))
    {
        Error=TEXT("Auto Quest planning failed. ")+Detail;
        return;
    }
    const FRow* State=nullptr;
    if(!Intent||!Intent->TryGetObjectField(TEXT("state"),State)||!(*State)->HasField(TEXT("steps")))return;
    const auto& Values=Rows(*State,TEXT("steps"));
    if(Values.Num()>256)return;
    TArray<FTask> PlanSteps;
    static const TMap<FString,ETask> Types={
        {TEXT("collect"),ETask::Collect},{TEXT("approach"),ETask::Approach},
        {TEXT("visit"),ETask::Visit},{TEXT("purchase"),ETask::Purchase},
        {TEXT("enter"),ETask::EnterTrial},{TEXT("exit"),ETask::ExitTrial},
        {TEXT("attune"),ETask::Attune},{TEXT("combine"),ETask::Combine},{TEXT("exchange"),ETask::Exchange}};
    for(const auto& V:Values)
    {
        const auto R=V->AsObject();
        const auto Kind=String(R,TEXT("kind"));
        const int32 I=int32(Id(R,TEXT("index")))-1;
        if(Kind==TEXT("contact"))
        {
            if(!Q.Contacts.IsValidIndex(I))return;
            const auto& Stop=Q.Contacts[I];
            PlanSteps.Add({Stop.Input?ETask::Exchange:ETask::Visit,Id(R,TEXT("output"),Stop.Output),
                1,Stop.Input,Stop.NPC,INDEX_NONE,0,&Stop});
        }
        else if(Kind==TEXT("gate")||Kind==TEXT("control"))
        {
            const bool Attached=Kind==TEXT("control");
            if(!(Attached?Q.Controls:Q.Gates).IsValidIndex(I))return;
            FTask Step{ETask::Gate,0};
            if(Attached)Step.Mechanism=&Q.Controls[I];else Step.Target=I;
            PlanSteps.Add(Step);
        }
        else
        {
            const auto* Type=Types.Find(Kind);
            if(!Type)return;
            FTask Step{*Type,Id(R,TEXT("output")),int32(Id(R,TEXT("count"),1)),
                Id(R,TEXT("source")),Id(R,TEXT("target")),INDEX_NONE,Id(R,TEXT("camp"))};
            Step.Search=Id(R,TEXT("search"));
            if(Step.Search&&!ObjectiveSearch(Step.Search))return;
            if(Step.Count<=0||Step.Count>10000)return;
            if(*Type==ETask::Exchange)
            {
                Step.Quest=Catalog().IndexOfByPredicate([&](const FQuest& Other){
                    return Other.NPC==Step.Target&&Other.Offers.Num()==1&&Other.Offers[0].WCID==Step.Source&&Other.Offers[0].Result==Step.Output;});
                if(Step.Quest==INDEX_NONE)return;
            }
            PlanSteps.Add(Step);
        }
    }
    (*State)->TryGetBoolField(TEXT("spirits"),NeedsSpirits);
    RepliesDue=Id(*State,TEXT("replies"));
    Steps=MoveTemp(PlanSteps);
    Error.Empty();
}
}

#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEWaypointAtlas.h"
#include "Mods/ACEWaypoint.h"
#include "ACEClientSubsystem.h"
#include "ACEDatSubsystem.h"
#include "ACEInventoryRules.h"
#include "ACESession.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"

namespace ACEAutoQuest
{
bool IsHub(uint32 Cell)
{
    return (Cell&65535)>=0x100 && ((Cell>>16)==7 || (Cell>>16)==0x8a02);
}

bool CanTravelTo(uint32 Cell)
{
    return IsHub(Cell) || ((Cell&65535)>0 && (Cell&65535)<=64);
}

struct FPortal
{
    FACEWaypointLandmark Place;
    uint32 WCID;
    int32 Minimum,Maximum;
    uint32 EntranceCell=0;
    FString Requires;
    uint32 Landing=0;
};

struct FAtlas
{
    TArray<FPortal> Links;
    TMap<int32,FTravel> Gems;
    TMap<uint32,FVector2D> Destinations;
    TMap<uint32,FVector2D> TownExits;

    FAtlas()
    {
        const FString Root=PackageRoot()/TEXT("data");
        TArray<FString> Lines;
        FFileHelper::LoadFileToStringArray(Lines,*(Root/TEXT("portals.txt")));
        for(const auto& Line:Lines)
        {
            TArray<FString> V;Line.ParseIntoArray(V,TEXT("\t"),false);
            if(V.Num()!=9)continue;
            const FVector2D Entry(FCString::Atod(*V[4]),FCString::Atod(*V[5])),Exit(FCString::Atod(*V[6]),FCString::Atod(*V[7]));
            if(Entry.ContainsNaN()||Exit.ContainsNaN()||Entry.GetAbsMax()>102.||Exit.GetAbsMax()>102.)continue;
            const uint32 Id=FCString::Atoi(*V[0]);
            Links.Add(FPortal{{Entry,V[1],TEXT("Portal"),Exit},Id,FCString::Atoi(*V[2]),FCString::Atoi(*V[3]),uint32(FCString::Atoi64(*V[8])),{}});
            Destinations.Add(Id,Exit);
            if(V[1]==TEXT("Portal to Town Network"))TownExits.Add(Id,Exit);
        }
        Lines.Reset();
        FFileHelper::LoadFileToStringArray(Lines,*(Root/TEXT("travel.txt")));
        for(const auto& Line:Lines)
        {
            TArray<FString> V;Line.ParseIntoArray(V,TEXT("\t"),false);
            if(V.Num()!=13)continue;
            const int32 Id=FCString::Atoi(*V[1]);
            const uint32 Portal=FCString::Atoi(*V[3]);
            const uint32 Start=uint32(FCString::Atoi64(*V[6])),End=uint32(FCString::Atoi64(*V[9]));
            const FVector2D Exit=Map(End>>16,FCString::Atod(*V[10]),FCString::Atod(*V[11]));
            if(Id<=0||!CanTravelTo(End)||Exit.ContainsNaN()||Exit.GetAbsMax()>102.)continue;
            if(V[0]==TEXT("exit")&&IsHub(Start))
            {
                const auto At=Map(Start>>16,FCString::Atod(*V[7]),FCString::Atod(*V[8]));
                Links.Add(FPortal{{At,V[2],TEXT("Portal"),Exit},Portal,FCString::Atoi(*V[4]),FCString::Atoi(*V[5]),
                    Start,V[12]==TEXT("-")?FString():V[12].ToLower(),End});
            }
            else if(V[0]==TEXT("summon")||V[0]==TEXT("direct"))
            {
                const bool Summon=V[0]==TEXT("summon");
                // Pay for summon + use and prefer a nearby permanent portal to spending a gem.
                Gems.Add(Id,FTravel{Summon?ETravel::Summon:ETravel::Direct,Id,0,V[2],Exit,End,Portal,Summon?102.:60.});
            }
            if(Portal)Destinations.Add(Portal,Exit);
        }
    }
};

static const FAtlas& Atlas()
{
    static uint64 Loaded=0;
    static TUniquePtr<FAtlas> Data;
    if(!Data||Loaded!=PackageRevision())
    {
        Loaded=PackageRevision();
        Data=MakeUnique<FAtlas>();
    }
    return *Data;
}

bool HubExit(FRun& Run,const FString& Access,FVector2D Goal,int32 Level)
{
    if(Access.IsEmpty()||!Run.Access.Contains(Access))return false;
    const FPortal* BestExit=nullptr;
    for(const auto& P:Atlas().Links)
    {
        if(P.Requires!=Access||Level<P.Minimum||(P.Maximum&&Level>P.Maximum)||
            Run.Avoid.Contains(P.Place.Coordinates.ToString())||!P.Place.TravelExit)continue;
        if(!BestExit||FVector2D::Distance(Goal,*P.Place.TravelExit)<FVector2D::Distance(Goal,*BestExit->Place.TravelExit))
            BestExit=&P;
    }
    if(!BestExit)return false;
    Run.Plan.Add(BestExit->Place);
    Run.PortalCell=BestExit->EntranceCell;
    Run.PortalWCID=BestExit->WCID;
    Run.Travel.Destination=BestExit->Landing;
    return true;
}

bool AvailableGem(UACEClientSubsystem* Client,const FACEWorldObject& Item,int32 Class)
{
    const auto* Gem=Atlas().Gems.Find(Class);
    if(!Gem||Item.WeenieClassId!=Class||Item.Name!=Gem->Name||!Item.Guid||
        !ACEInventoryRules::IsUsable(Item.ItemUseable)||!Client->IsOwnedInventoryItem(Item))return false;
    const auto& Offered=Client->GetSession()->GetTradeSelfItems();
    return !Offered.Contains(Item.Guid)&&!Offered.Contains(Item.ContainerId);
}

TOptional<FTravel> DirectGem(UACEClientSubsystem* Client,int32 Class)
{
    const auto* Gem=Atlas().Gems.Find(Class);
    if(Gem&&Gem->Kind==ETravel::Direct)
        for(const auto& Pair:Client->GetSession()->GetWorldObjects())
            if(Pair.Value.WeenieClassId==Class&&AvailableGem(Client,Pair.Value,Class))
            {
                FTravel Trip=*Gem;Trip.Item=Pair.Key;
                return Trip;
            }
    return {};
}

TArray<FTravel> Choices(UACEClientSubsystem* Client,const FRun& Run,const TMap<int32,FVector2D>& Links)
{
    TArray<FTravel> Result;
    auto Session=Client->GetSession();
    if(!Session)return Result;
    const auto& Data=Atlas();
    // /ls uses Sanctuary. The spell uses LinkedLifestone. Most ACE shards
    // omit these qualities on login, so also accept a witnessed recall landing.
    struct FRecall { int32 Spell,Position,DID;const TCHAR* Name; };
    static const FRecall Recalls[]={
        {48,8,31,TEXT("Primary Portal Recall")},{2647,16,48,TEXT("Secondary Portal Recall")},
        {2645,9,47,TEXT("Portal Recall")},{1635,15,0,TEXT("Lifestone Recall")},{-1,4,0,TEXT("Bound lifestone")}
    };
    for(const auto& R:Recalls)
    {
        if(Run.Tried.Contains(R.Spell)||(R.Spell>0&&!Session->GetKnownSpells().Contains(R.Spell)))continue;
        FTravel Option;
        Option.Kind=R.Spell>0?ETravel::Spell:ETravel::Lifestone;
        Option.Key=R.Spell;Option.Name=R.Name;Option.Cost=R.Spell>0?54.:108.;
        if(const auto* P=Session->GetRecallDestination(R.Position))
        {
            if(!P->IsValid()||!CanTravelTo(P->CellId))continue;
            Option.Exit=ACEWaypoint::Coordinates(*P);Option.Destination=P->CellId;
        }
        else if(R.DID&&Session->GetPlayerVitals().QualityDataIds.Contains(R.DID))
        {
            const auto* Exit=Data.Destinations.Find(Session->GetPlayerVitals().QualityDataIds.FindRef(R.DID));
            if(!Exit)continue;
            Option.Exit=*Exit;
        }
        else if(const auto* Linked=Links.Find(R.Spell))Option.Exit=*Linked;
        else continue;
        Result.Add(Option);
    }
    if(!Run.NetworkCell&&Run.AllowGems)
    {
        for(const auto& Pair:Session->GetWorldObjects())
        {
            const auto& Item=Pair.Value;
            const auto* Gem=Data.Gems.Find(Item.WeenieClassId);
            // Reserve the Lyceum recall for an explicit Eaushi turn-in.
            if(!Gem||Gem->Key==9042||Run.Tried.Contains(Gem->Key)||(Gem->Kind==ETravel::Summon&&Run.SummonSpent)||
                !AvailableGem(Client,Item,Gem->Key))continue;
            if(auto* Same=Result.FindByPredicate([&](const FTravel& T){return T.Key==Gem->Key;}))
                Same->Item=uint32(Item.Guid)<uint32(Same->Item)?Item.Guid:Same->Item;
            else Result.Add_GetRef(*Gem).Item=Item.Guid;
        }
    }
    return Result;
}

bool Timaru::OnPlateau(const FACEPosition& Position)
{
    // The plateau spans two landblocks. The Town Network drop and
    // Firanauri are at 90 m directly below the 120 m village.
    const uint32 Block=uint32(Position.CellId)>>16;
    if(Block!=0x1db6&&Block!=0x1eb6)return false;
    const FVector P=Position.Location;
    const double X=P.X+(Block==0x1eb6?192.:0.);
    return X>=96.&&X<=240.&&P.Y>=48.&&P.Y<=192.&&P.Z>=119.5;
}

bool Timaru::NeedsPassage(const FQuest& Quest,const FACEPosition& Position)
{
    return (Quest.NPC==24054||Quest.NPC==24055||Quest.NPC==24052)&&!OnPlateau(Position);
}

TArray<FACEWaypointLandmark> Plan(FVector2D Here,FVector2D Goal,FRun& Run,int32 Level,
    TConstArrayView<FTravel> Options,TConstArrayView<FStone> Stones)
{
    FACEWaypointLandmark Destination{Goal,TEXT("Objective"),TEXT("NPC"),{}};
    Run.PortalWCID=0;Run.PortalCell=0;Run.Travel={};Run.Gallery.Reset();
    if(Run.Phase==EPhase::Hunt&&Run.Patrolling)return {Destination};
    static const TArray<ACEWaypointAtlas::FRegion> Regions=[]
    {
        auto Areas=ACEWaypointAtlas::MapRegions();
        for(uint32 Hub:{7u,0x8a02u})
            Areas.Insert(ACEWaypointAtlas::FRegion{FBox2D(Map(Hub,-5,-192),Map(Hub,192,5)),{}},0);
        return Areas;
    }();
    TArray<FACEWaypointLandmark> Links;
    TArray<double> Costs;
    for(const auto& Option:Options)
    {
        if(Run.Tried.Contains(Option.Key)||Option.Kind==ETravel::None||Option.Exit.ContainsNaN()||Option.Exit.GetAbsMax()>102.)continue;
        Links.Add({Here,Option.Name,TEXT("Travel"),Option.Exit});
        Costs.Add(Option.Cost/240.);
    }
    // Shards can relocate the entrance near a stone. Prefer the observed
    // entrance to a nearby atlas duplicate, retaining its actual gallery exit.
    for(const auto& Stone:Stones)
    {
        if(!Stone.Seen||Run.Avoid.Contains(Stone.Entrance.ToString()))continue;
        if(const auto* Exit=Atlas().TownExits.Find(Stone.WCID))
            Links.Add({Stone.Entrance,TEXT("Portal to Town Network"),TEXT("Portal"),*Exit});
    }
    for(const auto& Portal:Atlas().Links)
    {
        if(Portal.Minimum>Level||(Portal.Maximum&&Level>Portal.Maximum)||
            (!Portal.Requires.IsEmpty()&&!Run.Access.Contains(Portal.Requires))||
            Run.Avoid.Contains(Portal.Place.Coordinates.ToString()))continue;
        if(Atlas().TownExits.Contains(Portal.WCID)&&Stones.ContainsByPredicate([&](const FStone& Stone)
            {return Stone.Seen&&FVector2D::Distance(Stone.Entrance,Portal.Place.Coordinates)<.5;}))continue;
        Links.Add(Portal.Place);
    }
    auto Steps=ACEWaypointAtlas::FindRoute(Here,Destination,Links,Regions,[]{return false;},48./240.,Costs);
    if(Steps.Num()>1)
    {
        if(Steps[0].Type==TEXT("Travel"))
        {
            for(const auto& T:Options)if(T.Name==Steps[0].Name&&T.Exit==Steps[0].TravelExit.GetValue()){Run.Travel=T;break;}
        }
        else
        {
            for(const auto& Stone:Stones)
                if(Stone.Seen&&Stone.Entrance==Steps[0].Coordinates&&Steps[0].Name==TEXT("Portal to Town Network"))
                {Run.PortalWCID=Stone.WCID;break;}
            if(!Run.PortalWCID)for(const auto& Portal:Atlas().Links)
                if(Portal.Place.Coordinates==Steps[0].Coordinates&&Portal.Place.Name==Steps[0].Name)
                {Run.PortalWCID=Portal.WCID;Run.PortalCell=Portal.EntranceCell;break;}
        }
    }
    return Steps;
}

// Portal gems create a short-lived Gateway, not a copy of the original
// portal's WCID. Never select a pre-existing gateway or guess between two.
int32 NewGateway(const TMap<int32,FACEWorldObject>& Objects,const FRun& Run,FVector2D Here)
{
    int32 Found=0;
    for(const auto& Pair:Objects)
    {
        const auto& O=Pair.Value;
        if(O.WeenieClassId!=1955||O.bIsPlayer||!O.IsSelectableWorldObject()||!(O.ItemType&ACEItemType::Portal)||
            Run.ExistingGateways.Contains(O.Guid)||IsHub(O.Position.CellId)||!CanTravelTo(O.Position.CellId))continue;
        const double Distance=FVector2D::Distance(Here,ACEWaypoint::Coordinates(O.Position))*240.;
        if(Distance<1.5||Distance>4.5)continue;
        if(Found)return 0;
        Found=O.Guid;
    }
    return Found;
}

}

void FACEAutoQuestState::LoadPortalLinks(const FString& Root)
{
    if(!LinkFile.IsEmpty()||!Player||Server.IsEmpty())return;
    LinkFile=Root/TEXT("AutoQuest")/FString::Printf(TEXT("%s-%08x.portals"),*FMD5::HashAnsiString(*Server),uint32(Player));
    TArray<FString> Rows;
    if(!FFileHelper::LoadFileToStringArray(Rows,*LinkFile))return;
    for(const auto& Row:Rows)
    {
        TArray<FString> Fields;
        Row.ParseIntoArrayWS(Fields);
        if(Fields.Num()!=3||(Fields[0]!=TEXT("48")&&Fields[0]!=TEXT("2647")))continue;
        FVector2D Exit;
        if(!LexTryParseString(Exit.X,*Fields[1])||!LexTryParseString(Exit.Y,*Fields[2])||
            Exit.ContainsNaN()||Exit.GetAbsMax()>102.)continue;
        Links.Add(FCString::Atoi(*Fields[0]),Exit);
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("TraceAutoQuest")))
        UE_LOG(LogTemp,Display,TEXT("AutoQuest restored portal ties primary=%d secondary=%d"),
            int(Links.Contains(48)),int(Links.Contains(2647)));
}

void FACEAutoQuestState::SavePortalLinks() const
{
    if(LinkFile.IsEmpty())return;
    FString Rows;
    for(int32 Spell:{48,2647})
        if(const auto* P=Links.Find(Spell))
            Rows+=FString::Printf(TEXT("%d %.9f %.9f\n"),Spell,P->X,P->Y);
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(LinkFile),true);
    FFileHelper::SaveStringToFile(Rows,*LinkFile);
}

void FACEAutoQuestState::CheckRecall(double Now)
{
    const auto Active=Session.Pin();
    if(!Active||Active->GetPlayerGuid()!=Player||Now>WatchUntil){WatchingRecall=0;return;}
    // The session records only completed portal transitions. Never infer
    // the landing from the origin, a cast request or a fizzle.
    const auto* P=Active->GetRecallDestination(WatchingRecall==48?8:16);
    if(!P)return;
    const int32 Spell=WatchingRecall;
    WatchingRecall=0;
    if(P->IsValid()&&ACEAutoQuest::CanTravelTo(P->CellId))
    {
        const auto Exit=ACEWaypoint::Coordinates(*P);
        if(const auto* Old=Links.Find(Spell);Old&&Old->Equals(Exit,1.e-7))return;
        Links.Add(Spell,Exit);
    }
    else if(!Links.Remove(Spell))return;
    SavePortalLinks();
}

void FACEAutoQuestState::ObserveLinkCast(int32 Spell,int32 Target,double Now)
{
    PendingLink=0;PendingExit.Reset();
    const int32 Recall=Spell==47?48:Spell==2646?2647:Spell==2644?1635:0;
    if(!Recall)return;
    if(Links.Remove(Recall)&&Recall!=1635)SavePortalLinks();
    auto Client=Session.Pin();
    if(!Client||Client->GetPlayerGuid()!=Player)return;
    const auto* Object=Client->GetWorldObjects().Find(Target);
    if(!Object||!Object->IsSelectableWorldObject())return;
    if(Recall==1635)
    {
        if(!Object->IsLifeStone()||!ACEAutoQuest::CanTravelTo(Object->Position.CellId))return;
        PendingExit=ACEWaypoint::Coordinates(Object->Position);
    }
    else
    {
        if(!(Object->ItemType&ACEItemType::Portal))return;
        const auto* Destination=ACEAutoQuest::Atlas().Destinations.Find(Object->WeenieClassId);
        if(!Destination)return;
        PendingExit=*Destination;
    }
    PendingLink=Recall;
    LinkDeadline=Now+10.;
}

void FACEAutoQuestState::RefreshStones(double Now,bool Force)
{
    using namespace ACEAutoQuest;
    if(!Force&&Now<NextStoneCheck)return;
    NextStoneCheck=Now+1.;
    StoneStatus.Reset();
    const auto Active=Session.Pin();
    if(!Active||Active->GetPlayerGuid()!=Player||Active->GetState()!=EACESessionState::InWorld)return;
    for(int32 I=0;I<2;++I)
    {
        auto& Stone=Stones[I];
        TOptional<FVector2D> Location;
        if(const auto* P=Active->GetRecallDestination(I?15:4))
        {
            if(P->IsValid()&&CanTravelTo(P->CellId)&&!IsHub(P->CellId))Location=ACEWaypoint::Coordinates(*P);
        }
        else if(I&&Links.Contains(1635))Location=Links[1635];
        if(!Location){Stone={};continue;}
        const auto At=Location.GetValue();
        if(!Stone.Location||!Stone.Location.GetValue().Equals(At,1./240.))
        {
            Stone={};Stone.Location=At;
            double Best=1.; // One map unit, 240 metres.
            for(const auto& P:Atlas().Links)
            {
                if(!Atlas().TownExits.Contains(P.WCID))continue;
                const double D=FVector2D::Distance(At,P.Place.Coordinates);
                if(D<=Best){Best=D;Stone.WCID=P.WCID;Stone.Entrance=P.Place.Coordinates;}
            }
        }
        const auto& PlayerPos=Active->GetPlayerPosition();
        if(CanTravelTo(PlayerPos.CellId)&&!IsHub(PlayerPos.CellId)&&FVector2D::Distance(At,ACEWaypoint::Coordinates(PlayerPos))<=1.5)
        {
            double Best=1.;
            for(const auto& Pair:Active->GetWorldObjects())
            {
                const auto& O=Pair.Value;
                if(!Atlas().TownExits.Contains(O.WeenieClassId)||O.bIsPlayer||O.Name!=TEXT("Portal to Town Network")||
                    !O.IsSelectableWorldObject()||!CanTravelTo(O.Position.CellId)||IsHub(O.Position.CellId)||
                    (!(O.ItemType&ACEItemType::Portal)&&!(O.ObjectDescriptionFlags&ACEObjectDescFlag::Portal)))continue;
                const auto Entry=ACEWaypoint::Coordinates(O.Position);
                const double D=FVector2D::Distance(At,Entry);
                if(D<=Best){Best=D;Stone.WCID=O.WeenieClassId;Stone.Entrance=Entry;Stone.Seen=true;}
            }
        }
        if(!StoneStatus.IsEmpty())StoneStatus+=TEXT("\n");
        StoneStatus+=I?TEXT("Linked stone "):TEXT("Bound stone ");
        StoneStatus+=ACEWaypoint::Format(At);
        if(Stone.WCID)
            StoneStatus+=FString::Printf(TEXT(" • Town Network %.0f m (%s)"),FVector2D::Distance(At,Stone.Entrance)*240.,
                Stone.Seen?TEXT("seen"):TEXT("mapped"));
        else StoneStatus+=TEXT(" • No known Town Network within 240 m");
    }
}

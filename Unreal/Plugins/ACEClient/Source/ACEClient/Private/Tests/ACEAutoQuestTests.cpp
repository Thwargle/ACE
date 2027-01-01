#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Algo/Find.h"
#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEAutoCraft.h"
#include "Mods/ACEDungeonPath.h"
#include "ACEDatSubsystem.h"
#include "Dat/ACELandblockMeshBuilder.h"
#include "Engine/GameInstance.h"
#include "Misc/CommandLine.h"
#include "Mods/ACEPluginVM.h"
#include "Mods/ACEWaypoint.h"
#include "ACEOpcodes.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestResumeTest,"ACE.Plugins.AutoQuest.SeriesResume",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestResumeTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    const int32 Menu=SeriesSelection(QuestSeries().IndexOfByPredicate([](const auto& Group)
        {return Group.Name==TEXT("All Facility Hub Quests in Order");}));
    const auto* Group=SeriesFor(Menu);
    if(!TestTrue(TEXT("Complete Facility Hub catalog"),Group&&Group->Steps.Num()==22))return false;
    const auto Quest=[&](int32 I)->const FQuest& {return Catalog()[Group->Steps[I].Index];};
    FACEAutoQuestState State;
    State.Requested=10.;
    const auto Row=[&](const FString& Flag,int32 Count,const FString& Sender=FString())
    {
        State.Observe(FString::Printf(TEXT("%s - %d solves (1798781664)\"PERMANENT\" 1 0"),*Flag,Count),
            Sender,ACEChatMessageType::Broadcast,11.);
    };
    Row(Quest(0).Access,1);
    Row(Quest(0).Flag,1,TEXT("Another player"));
    Row(Quest(1).Flag,0);
    State.SuggestSeries();
    TestTrue(TEXT("Access, chat and zero solves do not start a series"),State.Selected==INDEX_NONE&&
        State.SeriesProgress(*Group).Completed==0&&State.ActionLabel()==TEXT("Complete"));
    // Individual runs and other clients can have earned rewards in any order.
    for(int32 I=18;I>=0;--I)if(I!=2)Row(Quest(I).Flag,1);
    Row(Quest(1).Flag,1);
    State.Selected=Group->Steps.Last().Index;
    State.SuggestSeries();
    TestEqual(TEXT("Keep an explicit choice"),State.Selected,Group->Steps.Last().Index);
    State.Selected=INDEX_NONE;
    State.SuggestSeries();
    TestTrue(TEXT("Select without starting"),State.Selected==Menu&&!State.Running&&State.ActionLabel()==TEXT("Resume"));
    TestTrue(TEXT("Count out-of-order rewards once and resume at the gap"),State.NextStep(*Group)==2&&
        State.Progress(*Group).Contains(TEXT("18/22 complete"))&&State.Progress(*Group).Contains(Quest(2).DisplayName()));
    Row(Quest(2).Flag,1);
    TestTrue(TEXT("Resume the reported 19 of 22 at Dryreach"),State.RewardsDirty&&State.NextStep(*Group)==19&&
        State.Progress(*Group).Contains(TEXT("19/22 complete"))&&State.Progress(*Group).Contains(TEXT("Dryreach")));
    for(int32 I=19;I<22;++I)Row(Quest(I).Flag,1);
    State.Selected=INDEX_NONE;
    State.SuggestSeries();
    TestTrue(TEXT("A finished series is not suggested"),State.Selected==INDEX_NONE&&State.NextStep(*Group)==INDEX_NONE);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestSequenceTest,"ACE.Plugins.AutoQuest.Sequences",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestSequenceTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    const auto& All=Catalog();
    const int Armor=All.IndexOfByPredicate([](const FQuest& Q){return Q.FullSet;});
    if(!TestTrue(TEXT("Six armor variants"),Armor>=0&&All[Armor].Offers.Num()==6))return false;
    FSequence Seq;
    for(int I=0;I<6;++I)
    {
        Seq.Plan(Armor,I,{},0xbc000001);
        const auto& Tasks=Seq.Steps;
        const int Stones=I<3?3:6;
        if(!TestEqual(TEXT("All armor stages"),Tasks.Num(),20+Stones))return false;
        TestTrue(TEXT("Get access, then gather enough stones"),
            Tasks[0].Output==9026&&Tasks[1].Output==9098&&Tasks[2].Output==9059&&
            Tasks[3].Output==9042&&Tasks[4].Output==uint32(9076+I%3)&&Tasks[4].Count==Stones);
        for(int J=0;J<3;++J)
        {
            const uint32 Piece=(J+1)%3;
            const int K=5+4*J;
            TestTrue(TEXT("One slip and one confirmed exit per wing"),
                Tasks[K].Output==9063&&Tasks[K+1].Kind==ETask::EnterTrial&&
                Tasks[K+2].Output==9043+Piece&&Tasks[K+3].Kind==ETask::ExitTrial);
            TestTrue(TEXT("All crystals before first trade"),
                Tasks[17+J].Source==9043+Piece&&Tasks[17+J].Output==9094+Piece&&All.IsValidIndex(Tasks[17+J].Quest));
            TestEqual(TEXT("Correct finished piece"),Tasks[Tasks.Num()-3+J].Output,All[Armor].Offers[I].WCID+3*Piece);
        }
    }
    Seq.Plan(Armor,3,{{9032,1},{9085,1},{9096,1},{9076,3}},0xbc110014);
    TestTrue(TEXT("Resume after assembly without touching a completed Exarch coat"),
        Seq.Steps.Num()==3&&Seq.Steps[0].Target==9096&&Seq.Steps[1].Target==9085&&Seq.Steps[2].Target==9088);
    Seq.Plan(Armor,0,{{9044,1},{9045,1},{9063,1},{9076,3}},0xbc110014);
    TestTrue(TEXT("Two crystals and a slip leave just the east trial before all three trades"),
        Seq.Steps.Num()==9&&Seq.Steps[0].Kind==ETask::EnterTrial&&Seq.Steps[1].Output==9043&&
        Seq.Steps[2].Kind==ETask::ExitTrial&&Seq.Steps[3].Kind==ETask::Exchange);
    const int Recruiter=All.IndexOfByPredicate([](const FQuest& Q){return Q.NPC==11810&&Q.Name.StartsWith(TEXT("Tumerok Banner"));});
    if(!TestTrue(TEXT("Banner recruiter"),Recruiter>=0))return false;
    int Recipes=0;
    for(int Choice=0;Choice<All[Recruiter].Offers.Num();++Choice)
    {
        const auto& O=All[Recruiter].Offers[Choice];
        if(O.WCID<11737||O.WCID>11790)continue;
        TestEqual(TEXT("Matching exchange name"),ComponentName(O.WCID),O.Item);
        Seq.Plan(Recruiter,Choice,{},0);
        if(CollectionSite(O.WCID))continue;
        if(!TestTrue(*O.Item,Seq.Steps.Num()==3||Seq.Steps.Num()==5))return false;
        const auto& First=Seq.Steps[0];
        const auto* Camp=CollectionSite(First.Output);
        if(!TestNotNull(TEXT("Clan camp"),Camp))return false;
        bool Combining=false;
        TSet<uint32> Stock;
        for(const auto& Step:Seq.Steps)
        {
            TestFalse(*O.Item,ComponentName(Step.Output).IsEmpty());
            if(Step.Kind==ETask::Collect)
            {
                const auto* Site=CollectionSite(Step.Output,Step.Camp);
                TestTrue(*O.Item,!Combining&&Site&&Site->Portal==Camp->Portal);
            }
            else
            {
                Combining=true;
                TestTrue(*O.Item,Step.Kind==ETask::Combine&&Stock.Remove(Step.Source)&&Stock.Remove(Step.Target));
            }
            Stock.Add(Step.Output);
        }
        TestTrue(*O.Item,Stock.Num()==1&&Stock.Contains(O.WCID));
        if(Seq.Steps.Num()==5)
        {
            const auto Hafted=Seq.Steps[3].Output;
            const auto Ornament=Seq.Steps[2].Output;
            Seq.Plan(Recruiter,Choice,{{Hafted,1}},0);
            TestTrue(TEXT("Resume with the assembled base"),Seq.Steps.Num()==2&&
                Seq.Steps[0].Output==Ornament&&Seq.Steps[1].Output==O.WCID);
        }
        Seq.Plan(Recruiter,Choice,{{O.WCID,1}},0);
        TestTrue(TEXT("Finished design skips all crafting"),Seq.Steps.IsEmpty());
        ++Recipes;
    }
    TestEqual(TEXT("All hafted and reinforced recipes"),Recipes,48);
    const auto* Insignia=CollectionSite(3695);
    TestTrue(TEXT("Insignia comes from a standard bearer"),Insignia&&Insignia->Creature==11876&&Insignia->Portal==23893);
    // ACE's level branches share names but return different item classes.
    for(const auto& Pair:TMap<uint32,uint32>{{26660,27108},{26662,27112},{26664,27106},
        {26666,27110},{27118,27114},{27121,27116}})
    {
        for(const int32 Level:{35,36})
        {
            int32 Matches=0;
            for(const auto& Q:All)
            {
                if(Q.NPC!=27117||Q.Offers.Num()!=1||Q.Offers[0].WCID!=Pair.Key||
                    Level<Q.MinLevel||(Q.MaxLevel&&Level>Q.MaxLevel))continue;
                ++Matches;
                TestEqual(*Q.Name,Q.Offers[0].Result,Pair.Value-(Level==35?1u:0u));
            }
            TestEqual(TEXT("Exactly one translator reward per level"),Matches,1);
        }
    }
    const auto* Bone=CollectionSite(33988);
    const FCollectionSite* Next=nullptr;
    if(!TestNotNull(TEXT("Fossilized bone"),Bone))return false;
    for(auto Cell:{0xd10e92u,0xd109c7u,0xd102b7u})
    {
        const auto* Leg=CollectionLeg(Bone,Cell,Next);
        if(!TestTrue(TEXT("Resolve same-block cave levels"),Leg&&Leg->EntryCell==Cell&&
            (Cell==Bone->EntryCell?!Next:Next&&Next->Portal==Leg->Item)))return false;
    }
    int Count=0,Collectable=0,InPackOnly=0;
    for(const auto& Q:All)if(Q.HubCell)
    {
        ++Count;bool CanGather=false;
        for(int I=0;I<Q.Offers.Num();++I)
        {
            const int Stage=Q.Preparation(I);
            const auto& Entry=Stage==INDEX_NONE?Q:All[Stage];
            const auto Id=Entry.Offers[Stage==INDEX_NONE?I:0].WCID;
            const bool Available=CollectionSite(Id)||Entry.TrophyHunt()||Id==8366;
            CanGather|=Available;
            if(Available)++Collectable;
            else
            {
                // The translator only awards these variants below the
                // Warden's level. Existing copies are still valid proof.
                TestTrue(*Q.Name,Q.NPC==42126&&(Id==27107||Id==27109||Id==27111||Id==27113||Id==27115));
                ++InPackOnly;
            }
        }
        TestTrue(*Q.Name,CanGather);
    }
    TestEqual(TEXT("Warden acquisition plans"),Count,22);
    TestEqual(TEXT("Proofs available from scratch"),Collectable,34);
    TestEqual(TEXT("Lower-level Blackmire proofs"),InPackOnly,5);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestTimerTest,"ACE.Plugins.AutoQuest.TimersAndDialogue",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestTimerTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FACEAutoQuestState State;
    State.Requested=100;
    const FString Row=TEXT("desertcactuskilltask - 2 solves (1400000000)\"Desert Cactus\" -1 1200");
    State.Observe(Row,TEXT("Player"),ACEChatMessageType::Tell,101);
    TestTrue(TEXT("Player messages cannot supply timers"),State.Stamps.IsEmpty());
    State.Observe(Row,TEXT(""),ACEChatMessageType::Broadcast,102);
    TestTrue(TEXT("Allow all quest rows to arrive"),State.Checking(102.5));
    TestFalse(TEXT("No end marker required"),State.Checking(104));
    const int32 Desert=Catalog().IndexOfByPredicate([](const FQuest& Q){return Q.Matches(52290);});
    const int32 Aun=Catalog().IndexOfByPredicate([](const FQuest& Q){return Q.NeedsFigurine();});
    TestFalse(TEXT("Server-scaled timer honored"),State.Blocked(Desert,180,1400001199).IsEmpty());
    TestTrue(TEXT("Timer expires at boundary"),State.Blocked(Desert,180,1400001200).IsEmpty());
    TestFalse(TEXT("Level gate checked separately"),State.Blocked(Desert,179,1400001200).IsEmpty());
    State.Observe(TEXT("championkillquest1 - 1 solves (1400000001)\"\" -1 72000"),TEXT(""),0,103);
    TestTrue(TEXT("Aun kill credit is not a completed quest"),State.Blocked(Aun,275,1400000020).IsEmpty());
    State.Observe(TEXT("arantahkill1 - 1 solves (1400000001)\"\" 1 0"),TEXT(""),0,104);
    TestFalse(TEXT("One-time quest cannot be repeated"),State.Blocked(Aun,275,1900000000).IsEmpty());
    State={};State.Requested=10;
    State.Observe(TEXT("The command \"myquests\" is not currently enabled on this server."),TEXT(""),0,11);
    TestTrue(TEXT("Disabled queries distinguished from an empty log"),State.Unsupported&&!State.Received&&!State.Checking(11));
    for(int32 I=0;I<Catalog().Num();++I)
    {
        const auto& Q=Catalog()[I];State={};State.Running=true;State.Run.Index=I;
        if(!Q.Gates.IsEmpty())continue;
        State.Run.Sent=120;
        if(Q.Research())
        {
            State.Run.Phase=EPhase::Hunt;
            State.Run.Sequence.Plan(I,0,{{37616,1}},0,3);
            State.Run.Speaker=10;State.Run.Sequence.Pending=1;
            State.Observe(TEXT("Excellent! This is just what I was looking for."),Q.Contact,ACEChatMessageType::Tell,121);
            TestFalse(TEXT("Wait for the returned manifesto"),State.Run.Sequence.Confirmed);
            State.Observe(Q.Reward,Q.Contact,ACEChatMessageType::Tell,122);
            TestTrue(TEXT("Only a copied book earns credit"),State.Run.Sequence.Confirmed&&!State.Run.Reward);
            continue;
        }
        if(Q.NeedsFigurine())
        {
            State.Run.Phase=EPhase::Confirm;
            State.Observe(TEXT("You have gained a skill point!"),TEXT(""),0,121);
            TestFalse(TEXT("No credit without turn-in dialogue"),State.Run.Reward);
            State.Observe(Q.Reward,Q.Contact,ACEChatMessageType::Tell,122);
            TestFalse(TEXT("First dialogue is not a skill reward"),State.Run.Reward);
            State.Observe(TEXT("You have gained a skill point!"),TEXT(""),0,136);
        }
        else if(Q.NPC==38045&&!Q.SourceNPC)
        {
            State.Run.Phase=EPhase::Confirm;
            State.Observe(TEXT("Very well, if you do not wish to keep"),Q.Contact,ACEChatMessageType::Tell,122);
            TestFalse(TEXT("Repair waits for replacement item"),State.Run.Reward);
            State.Finish(TEXT("Stopped"));
            continue;
        }
        else if(!Q.Offers.IsEmpty())
        {
            State.Run.Phase=EPhase::Return;
            State.Observe(Q.Reward,Q.Contact,ACEChatMessageType::Tell,121);
            TestFalse(TEXT("No reward before giving"),State.Run.Reward);
            State.Run.Phase=EPhase::Confirm;
            State.Observe(Q.Reward,Q.Contact,ACEChatMessageType::Tell,122);
        }
        else
        {
            State.Observe(Q.Accepted[0],TEXT("Wrong contact"),ACEChatMessageType::Tell,121);
            TestTrue(TEXT("Ignore other NPCs"),State.Run.Phase==EPhase::Meet);
            State.Observe(Q.Accepted[0],Q.Contact,ACEChatMessageType::Tell,122);
            TestTrue(*Q.Name,State.Run.Phase==EPhase::Hunt);
            State.Observe(TEXT("You have killed 25 Gromnies! Your task is complete!"),TEXT(""),0,123);
            TestTrue(TEXT("Ignore simultaneous unrelated tasks"),State.Run.Phase==EPhase::Hunt);
            const FString Plural=I==Desert?FString(TEXT("Desert Cacti")):Q.Targets[0].Plural();
            if(Q.Required>1)
            {
                State.Observe(FString::Printf(TEXT("You have killed 1 %s! You must kill %d to complete your task."),*Plural,Q.Required),TEXT(""),0,124);
                TestEqual(TEXT("First confirmed kill"),State.Run.Kills,1);
                TestEqual(TEXT("Keep live credit for a restart"),State.Stamps.FindRef(Q.Counter).Count,1);
            }
            State.Observe(FString::Printf(TEXT("You have killed %d %s! Your task is complete!"),Q.Required,*Plural),TEXT(""),0,125);
            TestTrue(TEXT("Must still turn in"),State.Run.Phase==EPhase::Return&&!State.Run.Reward);
            State.Observe(Q.Reward,Q.Contact,ACEChatMessageType::Tell,126);
            TestFalse(TEXT("Cannot finish before speaking to NPC again"),State.Run.Reward);
            State.Run.Sent=127;State.Observe(Q.Reward,Q.Contact,ACEChatMessageType::Tell,128);
        }
        TestTrue(TEXT("Reward confirmation"),State.Run.Reward);
        State.Finish(TEXT("Complete"));
        TestFalse(TEXT("Stop discards the route"),State.Running||State.Run.Reward||State.Run.Index!=INDEX_NONE);
    }
    return true;
}

// Export the actual selectable combinations (including generated entries).
// Run with -AutoQuestAudit. No character state is read or written.
static bool WriteAutoQuestAudit()
{
    using namespace ACEAutoQuest;
    FString Output=TEXT("id\tchoice\tquest\tnpc\tcontact\tlevel\tmaximum\tflag\tcounter\tcount\tarea\tprerequisite\titem\tinput\tresult\treward\tsource\tmode\tobjectives\ttimers\ttargets\taccess\tcontacts\tguide\tlabel\tcontract\talternate\tbonus\n");
    for(int32 I=0;I<Catalog().Num();++I)
    {
        const auto& Q=Catalog()[I];
        for(int32 J=0;J<FMath::Max(1,Q.Offers.Num());++J)
        {
            const FOffer Choice=Q.Offers.IsValidIndex(J)?Q.Offers[J]:FOffer{};
            const auto Resolved=AcquisitionChoice(I,J);
            const auto& Route=Catalog()[Resolved.Index];
            const uint32 Input=Route.Offers.IsValidIndex(Resolved.Offer)?Route.Offers[Resolved.Offer].WCID:0;
            const int32 Preparation=Route.Preparation(Resolved.Offer);
            const bool Staged=Catalog().IsValidIndex(Preparation);
            const int32 Stage=Staged?Preparation:Resolved.Index;
            const auto& Entry=Catalog()[Stage];
            const uint32 Item=Staged&&!Entry.Offers.IsEmpty()?Entry.Offers[0].WCID:Input;
            FSequence Sequence;
            Sequence.Plan(Stage,Staged?0:Resolved.Offer,{},0);
            TArray<FString> Objectives,Timers,Targets,Access,Visits;
            auto Describe=[&](uint32 Id)
            {
                if(!Id)return;
                Objectives.AddUnique(LexToString(Id));
                const auto Flag=ComponentFlag(Id);
                if(!Flag.IsEmpty())Timers.AddUnique(Flag);
                if(const auto* Site=CollectionSite(Id))
                {
                    Access.AddUnique(Site->Entrance);
                    if(Site->Creature)Targets.AddUnique(LexToString(Site->Creature));
                }
            };
            for(const auto& Visit:Entry.Contacts)
                Visits.Add(FString::Printf(TEXT("%u:%u:%u:%s"),Visit.NPC,Visit.Input,Visit.Output,Visit.Name));
            if(Q.Research())
            {
                for(const auto& Task:Catalog())if(Task.NPC==37602)
                {
                    Timers.Add(Task.Counter);Timers.Add(Task.Flag);
                    for(const auto& Target:Task.Targets)Targets.Add(LexToString(Target.WCID));
                }
                for(const auto* Key:{TEXT("jondorturnin"),TEXT("temoscepterwait"),TEXT("jawaqheadwait"),TEXT("spoketojondor"),TEXT("societyflag")})
                    Timers.Add(Key);
            }
            if(Entry.KillReward)
            {
                Describe(Entry.KillReward);
                Timers.AddUnique(Entry.Counter);
                Timers.AddUnique(Entry.Prerequisite);
            }
            Describe(Item);
            for(const auto& Task:Sequence.Steps)
            {
                Describe(Task.Output);
                if(!Q.Gates.IsEmpty())
                {
                    const auto Site=Tower::Site(Q,Task);
                    Access.AddUnique(Site.Entrance);
                    if(Site.Creature)Targets.AddUnique(LexToString(Site.Creature));
                }
            }
            for(const auto& Target:Entry.Targets)Targets.AddUnique(LexToString(Target.WCID));
            const TCHAR* Mode=!Q.Gates.IsEmpty()?TEXT("Tower"):
                Q.Research()?TEXT("Sequence"):!Item?TEXT("Kill task"):Entry.TrophyHunt()?TEXT("Trophy hunt"):
                (!Sequence.Steps.IsEmpty()||Entry.KillReward)?TEXT("Sequence"):CollectionSite(Item)?TEXT("Collection"):TEXT("Bring item");
            const TArray<FString> Fields={LexToString(I),LexToString(J),Q.Name,LexToString(Q.NPC),Q.Contact,
                LexToString(Q.MinLevel),LexToString(Q.MaxLevel),Q.Flag,Q.Counter,LexToString(Entry.Required),Q.StartArea,Q.Prerequisite,
                LexToString(Choice.WCID),Choice.Item,LexToString(Choice.Result),Choice.Label,Staged?Entry.Name:FString(),
                Mode,FString::Join(Objectives,TEXT(",")),FString::Join(Timers,TEXT(",")),FString::Join(Targets,TEXT(",")),
                FString::Join(Access,TEXT(" / ")),FString::Join(Visits,TEXT("|")),Q.Guide,Q.DisplayName(),Q.ContractId?LexToString(Q.ContractId):FString(),
                Input!=Choice.WCID?LexToString(Input):FString(),Choice.Bonus?LexToString(Choice.Bonus):FString()};
            Output+=FString::Join(Fields,TEXT("\t"))+TEXT("\n");
        }
    }
    return FFileHelper::SaveStringToFile(Output,*(FPaths::ProjectSavedDir()/TEXT("AutoQuestAudit.tsv")),
        FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestCatalogTest,"ACE.Plugins.AutoQuest.Catalog",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestCatalogTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    TSet<FString> Names,Labels,HubFlags,Counters;
    if(FParse::Param(FCommandLine::Get(),TEXT("AutoQuestAudit")))
        TestTrue(TEXT("Write Auto Quest audit"),WriteAutoQuestAudit());
    TestEqual(TEXT("Major stone pickup"),PickupDelay(6125),int64(3600));
    TestEqual(TEXT("Castle log pickup"),PickupDelay(32714),int64(1123200));
    TestEqual(TEXT("Brentsella pickup"),PickupDelay(4797),int64(518400));
    TestEqual(TEXT("Braid Mansion pickup"),PickupDelay(30496),int64(72000));
    TestEqual(TEXT("Water Temple bottle pickup"),PickupDelay(5126),int64(518400));
    int32 Alternatives=0;
    for(int32 I=0;I<Catalog().Num();++I)
    {
        const auto& Q=Catalog()[I];
        for(int32 J=0;J<Q.Offers.Num();++J)
        {
            const auto Via=AcquisitionChoice(I,J);
            if(Via.Index==I&&Via.Offer==J)continue;
            ++Alternatives;
            const auto& Source=Catalog()[Via.Index];
            const auto& Proof=Source.Offers[Via.Offer];
            TestEqual(TEXT("Same recipient"),Source.NPC,Q.NPC);
            TestEqual(TEXT("Same principal reward"),Proof.Result,Q.Offers[J].Result);
            TestEqual(TEXT("Same quest credit"),Source.Flag,Q.Flag);
            TestEqual(TEXT("Only original retired tokens give a bonus"),Q.Offers[J].Bonus!=0,Q.NPC!=42126);
            TestTrue(TEXT("No false bonus"),!Proof.Bonus);
            FSequence Seq;
            Seq.Plan(Via.Index,Via.Offer,{},0);
            TestTrue(*Q.Name,Seq.Current()||CollectionSite(Proof.WCID)||Source.Preparation(Via.Offer)!=INDEX_NONE);
        }
    }
    TestEqual(TEXT("Five alternate proofs and twelve retired token exchanges"),Alternatives,17);
    int32 Proofs=0,Banners=0,Trophies=0,Notes=0;
    for(int32 I=0;I<Catalog().Num();++I)
    {
        const auto& Q=Catalog()[I];
        TestFalse(*Q.Name,Names.Contains(Q.Name));Names.Add(Q.Name);
        TestFalse(*Q.DisplayName(),Labels.Contains(Q.DisplayName()));Labels.Add(Q.DisplayName());
        if(!Q.Gates.IsEmpty())continue;
        FACEAutoQuestState State;
        State.Run.Index=I;State.Requested=1;
        TestFalse(*Q.Name,State.Blocked(I,Q.MinLevel-1,500).IsEmpty());
        // Rothe checks the Mark only when it is handed to him, never
        // when accepting the independent Gladiator kill task.
        if(Q.NPC==5177||Q.NPC==5180||Q.Flag==TEXT("rithwiccelcyndring")||Q.NPC==16892||Q.NPC==19354)
        {
            FACEAutoQuestState Denied;
            Denied.Running=true;Denied.Run.Index=I;Denied.Run.Phase=EPhase::Confirm;Denied.Run.Sent=1;
            Denied.Observe(Q.Refused,Q.Contact,ACEChatMessageType::Tell,2);
            TestTrue(*Q.Name,Denied.Run.Failed&&!Denied.Run.Reward&&!Denied.Stamps.Contains(Q.Flag));
        }
        if(Q.NPC==5177||Q.NPC==5180)
        {
            FSequence Wrong;
            Wrong.Plan(I,0,{{Q.NPC==5177?5173u:5172u,1}},0);
            TestEqual(TEXT("Other Thank You Note cannot skip the route"),Wrong.Steps.Num(),3);
        }
        if(Q.SourceNPC)
        {
            const int32 Source=Q.Preparation(0);
            if(!TestTrue(*Q.Name,Catalog().IsValidIndex(Source)))return false;
            const auto& Producer=Catalog()[Source];
            TestTrue(*Q.Name,Producer.NPC==Q.SourceNPC&&Producer.ProducedItem()==Q.Offers[0].WCID&&
                Producer.MinLevel<=Q.MinLevel&&Producer.Preparation(0)==INDEX_NONE);
        }
        if(Q.Research())
        {
            FSequence Papers;
            Papers.Plan(I,0,{},0);
            TestTrue(TEXT("Fresh research requires the Blight Spirit quest"),Papers.NeedsSpirits);
            for(int32 Bits=0;Bits<7;++Bits)
            {
                Papers.Plan(I,0,{{37614,1},{37615,1},{37616,1}},0,Bits);
                int32 Mask=Bits;
                for(const auto& Task:Papers.Steps)
                {
                    if(!TestTrue(TEXT("Copy held manifesto"),Task.Target==37610&&Task.Source>=37614&&Task.Source<=37616))return false;
                    const int32 Flag=1<<(Task.Source-37614);
                    TestFalse(TEXT("Never resubmit credited book"),(Mask&Flag)!=0);
                    Mask|=Flag;
                }
                TestEqual(TEXT("Complete all seven credit masks"),Mask,7);
            }
            Papers.Plan(I,0,{{37618,1},{37613,1},{80302,1}},0);
            TestFalse(TEXT("Existing key and letters skip those kills"),Papers.NeedsSpirits||
                Papers.Steps.ContainsByPredicate([](const FTask& T){return T.Output==37613||T.Output==80300;}));
        }
        else if(Q.PetShop())
        {
            FSequence Delivery;
            Delivery.Plan(I,0,{},0);
            if(!TestTrue(*Q.Name,Delivery.Steps.Num()==9&&Delivery.RepliesDue==4&&Delivery.Steps.Last().Output==33930))return false;
            FRun Journey;
            FVector2D Previous=Q.Meeting;
            for(int32 J=0;J<Delivery.Steps.Num();++J)
            {
                const auto& Stop=*Delivery.Steps[J].Contact;
                if(J>=1&&J<=4)TestEqual(TEXT("Exact response to Larinne"),Stop.Output,Delivery.Steps[J+4].Source);
                const auto Next=Map(Stop.Cell>>16,Stop.Point.X,Stop.Point.Y);
                if(Q.NPC==33935&&Next!=Previous)
                    TestFalse(*FString::Printf(TEXT("Pet shop trip to %s"),Stop.Name),Plan(Previous,Next,Journey,Q.MinLevel).IsEmpty());
                Previous=Next;
            }
            Delivery.Plan(I,0,{{33933,1},{33928,1},{33929,1}},0);
            TestTrue(TEXT("One reply submitted, one ready, two letters left"),Delivery.RepliesDue==3&&
                Delivery.Steps.Num()==5&&Delivery.Current()->Target==5197&&Delivery.Steps.Last().Output==33930);
            Delivery.Plan(I,0,{{33934,1}},0);
            TestTrue(TEXT("Any last reply can earn the token"),Delivery.RepliesDue==1&&
                Delivery.Current()->Source==33934&&Delivery.Current()->Output==33930);
            Delivery.Plan(I,0,{{33930,1}},0);
            TestTrue(TEXT("Use an existing token"),Delivery.Steps.IsEmpty());
        }
        else if(Q.GatherAll)
        {
            const int32 N=Q.Contacts.Num();
            for(const auto& Step:Q.Contacts)
            {
                if(!Step.Input)continue;
                TestTrue(*Q.Name,Catalog().ContainsByPredicate([&](const FQuest& Single)
                {
                    return !Single.GatherAll&&Single.NPC==Step.NPC&&Single.Offers.Num()==1&&
                        Single.Offers[0].WCID==Step.Input&&Single.Offers[0].Result==Step.Output&&
                        Single.PickupFlag()==ComponentFlag(Step.Input);
                }));
                if(Step.Output)TestFalse(*Q.Name,ComponentName(Step.Output).IsEmpty());
            }
            FACEAutoQuestState Dialogue;
            Dialogue.Running=true;Dialogue.Run.Index=I;Dialogue.Run.Phase=EPhase::Hunt;
            auto& Delivery=Dialogue.Run.Sequence;
            Delivery.Plan(I,0,{},0);
            int32 Replies=0;
            while(const auto* Step=Delivery.Current())
            {
                if(const auto* Contact=Step->Contact)
                {
                    Delivery.Pending=1;Dialogue.Run.Speaker=42;
                    Dialogue.Observe(Contact->Reply,TEXT("Other"),ACEChatMessageType::Tell,2);
                    Dialogue.Observe(TEXT("Hello"),Contact->Name,ACEChatMessageType::Tell,3);
                    TestFalse(TEXT("Ignore unrelated dialogue during delivery"),Delivery.Confirmed);
                    Dialogue.Observe(Contact->Reply,Contact->Name,ACEChatMessageType::Tell,4);
                    TestTrue(*Q.Name,Delivery.Confirmed&&!Dialogue.Run.Reward);
                    ++Replies;
                }
                Delivery.Advance();
            }
            TestEqual(TEXT("All intermediate replies before final delivery"),Replies,N);
            const auto Trophy=Q.Offers[0].WCID;
            TestTrue(*Q.Name,Catalog().ContainsByPredicate([&](const FQuest& Single)
            {
                return !Single.GatherAll&&Single.NPC==Q.NPC&&Single.Offers.Num()==1&&Single.Offers[0].WCID==Trophy&&
                    Single.PickupFlag()==Q.PickupFlag()&&Single.Offers[0].Result==Q.Offers[0].Result;
            }));
            FSequence Job;
            TMap<uint32,int32> Access;
            if(Q.NPC==28094)
            {
                Job.Plan(I,0,{},0);
                if(!TestTrue(TEXT("Fortress before Hidden Entrance"),Job.Steps.Num()==20&&Job.Steps[0].Output==28073))return false;
                Job.Plan(I,0,{},0x017d016d);
                TestTrue(TEXT("Do not leave for blueprints when inside Burun Hold"),Job.Steps.Num()==19&&Job.Steps[0].Output==28120);
                Access.Add(28073,1);
            }
            Job.Plan(I,0,Access,0);
            const int32 Intro=Q.NPC==28094?0:1;
            const int32 Exchanges=N-Intro;
            if(!TestTrue(*Q.Name,Job.Steps.Num()==Intro+2*Exchanges+1&&
                Job.Current()->Kind==(Intro?ETask::Visit:ETask::Collect)))return false;
            TMap<uint32,int32> Stock{{Trophy,1}};
            for(int32 J=Intro;J<N;++J)
            {
                const auto Item=Q.Contacts[J].Input;
                TestTrue(*Q.Name,Job.Steps[J].Kind==ETask::Collect&&Job.Steps[J].Output==Item&&
                    !ComponentName(Item).IsEmpty()&&CollectionSite(Item)&&!ComponentFlag(Item).IsEmpty());
                TestTrue(*Q.Name,Job.Steps[Exchanges+1+J].Contact==&Q.Contacts[J]&&Job.Steps[Exchanges+1+J].Source==Item);
                Stock.Add(Item,1);
            }
            TestTrue(*Q.Name,Job.Steps[N].Output==Trophy&&CollectionSite(Trophy)&&
                (Q.NPC==5195?CollectionSite(Trophy)->Chest!=0:Q.NPC==28094?CollectionSite(Trophy)->Portal==28100:CollectionSite(Trophy)->Creature!=0));
            Access.Add(Trophy,1);Job.Plan(I,0,Access,0);
            TestTrue(TEXT("Final item alone cannot skip supplies"),Job.Steps.Num()==2*Exchanges&&Job.Current()->Kind==ETask::Collect);
            Job.Plan(I,0,Stock,0);
            TestTrue(TEXT("With everything in packs go straight to deliveries"),Job.Steps.Num()==Exchanges&&Job.Current()->Kind==ETask::Exchange);
            Job.Plan(I,0,{},CollectionSite(Trophy)->EntryCell);
            TestTrue(TEXT("Resume inside dungeon"),Job.Current()&&Job.Current()->Kind==ETask::Collect);
        }
        else if(!Q.Contacts.IsEmpty())
        {
            FACEAutoQuestState Dialogue;
            Dialogue.Running=true;Dialogue.Run.Index=I;Dialogue.Run.Phase=EPhase::Hunt;
            auto& Sequence=Dialogue.Run.Sequence;
            Sequence.Plan(I,0,{},0);
            const bool Water=Q.Offers.Num()==1&&Q.Offers[0].WCID==5126;
            uint32 Held=0;
            for(int32 J=0;J<Q.Contacts.Num();++J)
            {
                const auto& Visit=Q.Contacts[J];
                if(!TestTrue(*Q.Name,Sequence.Current()&&Sequence.Current()->Contact==&Visit&&Visit.Input==Held))return false;
                Sequence.Pending=1;Dialogue.Run.Speaker=10;
                Dialogue.Observe(Visit.Reply,TEXT("Other"),ACEChatMessageType::Tell,2);
                Dialogue.Observe(TEXT("Hello"),Visit.Name,ACEChatMessageType::Tell,3);
                TestFalse(TEXT("Ignore unrelated dialogue"),Sequence.Confirmed);
                Dialogue.Observe(Visit.Reply,Visit.Name,ACEChatMessageType::Tell,4);
                TestTrue(*Q.Name,Sequence.Confirmed&&!Dialogue.Run.Reward);
                Held=Visit.Output;
                if(Held)
                {
                    TestFalse(*Q.Name,ComponentName(Held).IsEmpty());
                    FSequence Resume;
                    Resume.Plan(I,0,{{Held,1}},0);
                    TestEqual(*Q.Name,Resume.Steps.Num(),Q.Contacts.Num()-J-1+(Water?1:0));
                }
                Sequence.Advance();
                TestFalse(TEXT("Clear stale reply"),Sequence.Confirmed);
            }
            if(Water)
            {
                const auto* Site=CollectionSite(5126);
                TestTrue(TEXT("Shin Ro key opens the Water Temple chest"),Site&&Site->Key==Held&&Site->Chest==5756&&
                    Sequence.Current()&&Sequence.Current()->Output==5126&&Sequence.Current()->Kind==ETask::Collect);
                FSequence Loaded;
                Loaded.Plan(I,0,{{1248,1}},0);
                TestEqual(TEXT("Unrelated key cannot skip the letter"),Loaded.Steps.Num(),3);
                Loaded.Plan(I,0,{{5126,1}},0);
                TestTrue(TEXT("Take a held bottle straight to Shin Ro"),Loaded.Steps.IsEmpty());
                Held=5126;
            }
            if(Q.NPC==37603)
            {
                TestTrue(TEXT("Visit the landing before hunting the rat"),Sequence.Current()&&Sequence.Current()->Kind==ETask::Approach);
                FSequence WithKey;
                WithKey.Plan(I,0,{{37613,1}},0);
                TestTrue(TEXT("Key skips the rat but still opens the chest"),WithKey.Steps.Num()==3&&
                    WithKey.Steps.Last().Kind==ETask::Collect&&WithKey.Steps.Last().Output==80301);
            }
            TestTrue(*Q.Name,Q.Offers.IsEmpty()?!Held:
                (Held?Held==Q.Offers[0].WCID:CollectionSite(Q.Offers[0].WCID)!=nullptr));
        }
        if(Q.NPC==32650)TestTrue(*Q.Name,Q.Prerequisite.IsEmpty());
        if(!Q.Prerequisite.IsEmpty()&&!Q.TrophyHunt())
        {
            TestEqual(TEXT("Can acquire prerequisite"),State.Blocked(I,Q.MinLevel,500).IsEmpty(),!Q.Contacts.IsEmpty());
            State.Observe(Q.Prerequisite+TEXT(" - 1 solves (100)\"\" 1 0"),TEXT(""),0,2);
        }
        TestTrue(*Q.Name,State.Blocked(I,Q.MinLevel,500).IsEmpty());
        if(Q.MaxLevel)
        {
            TestTrue(*Q.Name,State.Blocked(I,Q.MaxLevel,500).IsEmpty());
            TestFalse(*Q.Name,State.Blocked(I,Q.MaxLevel+1,500).IsEmpty());
        }
        TestTrue(*Q.Name,Q.NPC&&(Q.NPC==38045||!Q.Reward.IsEmpty())&&!Q.Contact.IsEmpty());
        if(!Q.Flag.IsEmpty())
        {
            State.Observe(Q.Flag+TEXT(" - 2 solves (100)\"\" -1 300"),TEXT(""),0,3);
            TestFalse(*Q.Name,State.Blocked(I,275,399).IsEmpty());
            TestTrue(*Q.Name,State.Blocked(I,275,400).IsEmpty());
            State.RecordReward(501);
            TestEqual(TEXT("Shard timer survives hand-in"),State.Stamps.FindRef(Q.Flag).Delay,int64(300));
            TestEqual(TEXT("Server count incremented"),State.Stamps.FindRef(Q.Flag).Count,3);
        }
        if(Q.HubCell)
        {
            HubFlags.Add(Q.Flag);Proofs+=Q.Offers.Num();
            TestEqual(TEXT("Warden cell"),Q.HubCell>>16,0x8a02u);
            State.Stamps.Reset();State.RecordReward(500);
            TestFalse(TEXT("Warden reward permanent"),State.Blocked(I,275,1000000).IsEmpty());
        }
        if(Q.Name.StartsWith(TEXT("Tumerok Banner")))Banners+=Q.Offers.Num();
        TSet<uint32> Accepted;
        for(const auto& O:Q.Offers)
        {
            TestTrue(*Q.Name,O.WCID&&!O.Item.IsEmpty()&&!O.Label.IsEmpty()&&!Accepted.Contains(O.WCID));
            Accepted.Add(O.WCID);
        }
        if(Q.TrophyHunt()&&Q.Counter.IsEmpty()&&!Q.HubCell&&!Q.NeedsFigurine()&&Q.Offers[0].Result)
        {
            ++Trophies;
            TestTrue(*Q.Name,Q.Patrol.Num()>=(Q.NPC==31364?1:3)&&Q.Offers.Num()==1&&Q.Offers[0].Result);
            State.Running=true;State.Run.Phase=EPhase::Hunt;
            State.Observe(TEXT("You have killed 1 ")+Q.Targets[0].Plural()+TEXT("! Your task is complete!"),{},0,5);
            TestTrue(TEXT("Wait for the actual drop"),State.Run.Phase==EPhase::Hunt&&!State.Run.Reward);
        }
        if(!Q.GatherAll&&!Q.SourceNPC&&(Q.NPC==28094||Q.NPC==25682))
        {
            ++Notes;
            const auto* Final=CollectionSite(Q.Offers[0].WCID);
            const FCollectionSite* Next=nullptr;
            const auto* First=CollectionLeg(Final,0,Next);
            if(!TestTrue(*Q.Name,First&&First->Portal==(Q.NPC==28094?28096u:25684u)))return false;
            for(auto* Leg=First;Leg;Leg=Next)
            {
                if(!TestTrue(*Q.Name,CollectionLeg(Final,Leg->EntryCell,Next)==Leg&&
                    (Next?Leg->Item==Next->Portal:Leg==Final)))return false;
            }
            const FString Flag=Q.PickupFlag();
            TestFalse(*Q.Name,Flag.IsEmpty()||Counters.Contains(Flag));Counters.Add(Flag);
        }
        if(Q.Counter.IsEmpty())continue;
        TestFalse(*Q.Name,Counters.Contains(Q.Counter));Counters.Add(Q.Counter);
        TestTrue(*Q.Name,Q.Required>0&&Q.Patrol.Num()>1&&!Q.Targets.IsEmpty());
        FRun Travel;
        TestFalse(*(Q.Name+TEXT(" outbound")),Plan(Q.Meeting,Q.Patrol[0],Travel,Q.MinLevel).IsEmpty());
        TestFalse(*(Q.Name+TEXT(" return")),Plan(Q.Patrol.Last(),Q.Meeting,Travel,Q.MinLevel).IsEmpty());
        for(const auto& Target:Q.Targets)
        {
            State.Running=true;State.Run.Phase=EPhase::Hunt;State.Run.Kills=0;
            TestTrue(*Target.Name,Q.Matches(Target.WCID));
            State.Observe(FString::Printf(TEXT("You have killed %d %s extra! Your task is complete!"),Q.Required,*Target.Plural()),TEXT(""),0,5);
            TestEqual(TEXT("No partial name credit"),State.Run.Kills,0);
            State.Observe(FString::Printf(TEXT("You have killed %d %s! Your task is complete!"),Q.Required,*Target.Plural()),TEXT(""),0,6);
            TestTrue(*Target.Name,State.Run.Phase==EPhase::Return&&State.Run.Kills==Q.Required);
        }
    }
    TestEqual(TEXT("All ACE Warden flags"),HubFlags.Num(),22);
    TestEqual(TEXT("Accepted Warden proof classes"),Proofs,39);
    TestEqual(TEXT("Recruiters and framers"),Banners,177);
    TestEqual(TEXT("Outdoor item exchanges"),Trophies,217);
    TestEqual(TEXT("Individual reports and notes"),Notes,15);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEQuestContactDefenseTest,"ACE.Plugins.AutoQuest.ContactDefense",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEQuestContactDefenseTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FRun Run;
    Run.Change(EPhase::Hunt,10.);
    Run.Walk=FVector2D(73.711,-8.977);
    Run.Sequence.Pending=11.;
    Run.Sequence.SourceGuid=123;
    FJsonObject Profile,Snapshot;
    auto Attacker=MakeShared<FJsonObject>();
    constexpr uint32 Id=0x81003409;
    Attacker->SetNumberField(TEXT("id"),Id);
    Attacker->SetNumberField(TEXT("distance"),1.7);
    auto Bystander=MakeShared<FJsonObject>();
    Bystander->SetNumberField(TEXT("id"),99);
    Bystander->SetNumberField(TEXT("distance"),1.);
    Snapshot.SetArrayField(TEXT("targets"),{MakeShared<FJsonValueObject>(Bystander),MakeShared<FJsonValueObject>(Attacker)});
    const FQuest Q{};
    TestFalse(TEXT("Stale hit"),DefendAtContact(Q,Run,Snapshot,Profile,Id,4.));
    Attacker->SetBoolField(TEXT("line_of_sight"),false);
    TestFalse(TEXT("Behind bars"),DefendAtContact(Q,Run,Snapshot,Profile,Id,.5));
    Attacker->SetBoolField(TEXT("line_of_sight"),true);
    Attacker->SetNumberField(TEXT("distance"),7.);
    TestFalse(TEXT("Do not chase"),DefendAtContact(Q,Run,Snapshot,Profile,Id,.5));
    Attacker->SetNumberField(TEXT("distance"),1.7);
    TestTrue(TEXT("Respond to the recent attacker while awaiting dialogue"),DefendAtContact(Q,Run,Snapshot,Profile,Id,.5));
    const auto& Rows=Snapshot.GetArrayField(TEXT("targets"));
    TestTrue(TEXT("Only the attacker"),Rows.Num()==1&&Rows[0]->AsObject()==Attacker);
    TestTrue(TEXT("Hold position without overriding receipt"),Profile.GetArrayField(TEXT("route")).IsEmpty()&&
        !Profile.GetBoolField(TEXT("navigation"))&&!Profile.GetBoolField(TEXT("approach"))&&
        Run.Walk.IsSet()&&Run.Sequence.Pending==11.&&Run.Sequence.SourceGuid==123);
    Attacker->SetNumberField(TEXT("health_fraction"),0.);
    TestFalse(TEXT("Release on death"),DefendAtContact(Q,Run,Snapshot,Profile,Id,1.));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestDefenseTest,"ACE.Plugins.AutoQuest.OutdoorDefense",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestDefenseTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FRun Run;
    Run.Change(EPhase::Hunt,10.);
    auto& D=Run.Defense;
    auto Check=[&](const TCHAR* What,double Now,int32 Health,int32 Count,uint32 Attacker,uint32 Expected)
    {
        D.Update(Now,Health,100,Count,Attacker,{},0);
        TestEqual(What,D.Target,Expected);
    };
    Check(TEXT("Start with no health baseline"),10.,100,5,7,0);
    Check(TEXT("A pack alone is safe to bypass"),11.,100,5,7,0);
    Check(TEXT("Six percent from a lone enemy is below burst threshold"),12.,94,1,7,0);
    Check(TEXT("Earlier damage ages out"),17.,88,1,7,0);
    Check(TEXT("Significant hits add up over four seconds"),18.,82,1,7,7);
    Run.Change(EPhase::Hunt,19.);
    Check(TEXT("Changing search areas preserves defense"),20.,84,1,7,7);
    Check(TEXT("Evading cannot renew defense indefinitely"),23.,84,1,7,0);
    Check(TEXT("Do not pick an arbitrary bystander on health loss"),24.,65,4,0,0);
    Check(TEXT("Low health and a fresh hit warrant defense"),25.,64,1,8,8);
    Run.Change(EPhase::Return,25.5);
    TestEqual(TEXT("Defense ends with the hunt"),D.Target,0u);
    D.Update(26.,100,100,1,8,1,9);
    D.Update(27.,60,60,1,8,1,9);
    TestEqual(TEXT("Loss of a max-health buff is not an attack"),D.Target,0u);
    D.ObservePosition(30.,{0,0},30.,7);
    D.ObservePosition(33.,{.02,0},32.,7);
    TestEqual(TEXT("Walk past evaded attacks"),D.Target,0u);
    D.ObservePosition(36.,{.02,0},32.,7);
    TestEqual(TEXT("No stale retaliation after stopping"),D.Target,0u);
    D.ObservePosition(36.5,{.02,0},36.,7);
    TestEqual(TEXT("Defend against the nearby attacker while stationary at full health"),D.Target,7u);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestRareTest,"ACE.Plugins.AutoQuest.RarePickup",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestRareTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FRun Run;
    Run.Phase=EPhase::Hunt;
    auto& Rare=Run.Rares;
    FJsonObject World;
    FString Status;
    TSharedPtr<FJsonObject> Intent;
    auto Step=[&](double Now)
    {
        Intent.Reset();
        if(!Rare.Decide(World,Now,Intent,Status))return FString(TEXT("stopped"));
        if(!Intent)return FString(TEXT("resume"));
        FString Action;
        if(!Intent->TryGetStringField(TEXT("action"),Action))return FString(TEXT("wait"));
        return Action;
    };
    auto Is=[&](const TCHAR* Message,double Now,const TCHAR* Expected,uint32 Id=0)
    {
        const auto Result=Step(Now);
        TestEqual(Message,Result,FString(Expected));
        if(Id)TestTrue(TEXT("Correct inventory or corpse GUID"),Intent&&Intent->HasField(TEXT("item"))&&Intent->GetNumberField(TEXT("item"))==Id);
    };
    auto Body=MakeShared<FJsonObject>();
    Body->SetNumberField(TEXT("id"),0x81639d86u);
    Body->SetNumberField(TEXT("distance"),28.);
    Body->SetNumberField(TEXT("observed_age"),1.);
    World.SetArrayField(TEXT("corpses"),{MakeShared<FJsonValueObject>(Body)});
    Rare.Observe(TEXT("+Hunter"),TEXT("Hunter Two has discovered the Ruby!"),100.);
    Is(TEXT("Ignore another player's discovery"),100.,TEXT("resume"));
    Rare.CheckUntil=103.;
    Is(TEXT("Appraise fresh corpse after own kill"),100.,TEXT("identify"),0x81639d86u);
    Body->SetBoolField(TEXT("identified"),true);
    Body->SetBoolField(TEXT("rare"),true);
    Is(TEXT("Never open a stranger's rare corpse"),104.,TEXT("resume"));
    Body->SetBoolField(TEXT("own_kill"),true);
    Body->SetBoolField(TEXT("rare"),false);
    Is(TEXT("Ordinary loot remains with the quest policy"),105.,TEXT("resume"));
    Rare.Observe(TEXT("+Hunter"),TEXT("Hunter has discovered the Ruby!"),106.);
    Run.Change(EPhase::Return,107.);
    Is(TEXT("Hold turn-in while waiting for the announced rare"),107.,TEXT("wait"));
    Body->SetBoolField(TEXT("rare"),true);
    Is(TEXT("Approach own rare despite disabled profile looting"),108.,TEXT("open_corpse"),0x81639d86u);
    World.SetNumberField(TEXT("container"),0x81639d86u);
    World.SetBoolField(TEXT("container_is_corpse"),true);
    Is(TEXT("Wait for contents"),109.,TEXT("wait"));
    World.SetBoolField(TEXT("contents_ready"),true);
    auto MakeItem=[](uint32 Id,uint32 WCID,int32 Count)
    {
        auto Row=MakeShared<FJsonObject>();
        Row->SetNumberField(TEXT("id"),Id);
        Row->SetNumberField(TEXT("wcid"),WCID);
        Row->SetNumberField(TEXT("count"),Count);
        return Row;
    };
    auto Ordinary=MakeItem(91,10960,1),Drop=MakeItem(92,30183,1),Pack=MakeItem(93,30183,2);
    Ordinary->SetStringField(TEXT("name"),TEXT("Clay Figurine"));
    Drop->SetNumberField(TEXT("icon_underlay"),0x06005b0c);
    World.SetArrayField(TEXT("inventory"),{MakeShared<FJsonValueObject>(Pack)});
    World.SetArrayField(TEXT("contents"),{MakeShared<FJsonValueObject>(Ordinary),MakeShared<FJsonValueObject>(Drop)});
    Is(TEXT("Rare precedes figurine and ignores profile rules"),110.,TEXT("loot"),92);
    Is(TEXT("Do not duplicate a pending transfer"),111.,TEXT("wait"));
    Is(TEXT("Retry when the rare is still in the corpse"),113.,TEXT("loot"),92);
    World.SetArrayField(TEXT("contents"),{MakeShared<FJsonValueObject>(Ordinary)});
    Is(TEXT("Disappearance alone cannot complete pickup"),114.,TEXT("wait"));
    Pack->SetNumberField(TEXT("count"),3);
    Is(TEXT("Inventory merge confirms pickup"),115.,TEXT("close_corpse"));
    TestTrue(TEXT("Leave quest item available for UCM"),Intent&&!Intent->HasField(TEXT("completed")));
    World.SetNumberField(TEXT("container"),0);
    Is(TEXT("Resume without opening the same corpse again"),116.,TEXT("resume"));
    Rare={};
    Is(TEXT("Appraisal alone detects rare if chat filtered"),117.,TEXT("open_corpse"),0x81639d86u);
    World.SetNumberField(TEXT("container"),0x81639d86u);
    World.SetArrayField(TEXT("contents"),{MakeShared<FJsonValueObject>(Drop)});
    Is(TEXT("Request pickup for unannounced rare"),118.,TEXT("loot"),92);
    auto Unconfirmed=Rare;
    World.SetArrayField(TEXT("inventory"),{MakeShared<FJsonValueObject>(Drop)});
    World.SetNumberField(TEXT("container"),0);
    Is(TEXT("Inventory GUID confirms pickup after corpse closes"),119.,TEXT("wait"));
    Is(TEXT("Continue after direct inventory pickup"),120.,TEXT("resume"));
    Rare=Unconfirmed;
    World.SetArrayField(TEXT("inventory"),{});
    Is(TEXT("Never walk away after a failed rare pickup"),170.,TEXT("stopped"));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestPalenqualTest,"ACE.Plugins.AutoQuest.Palenqual",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestPalenqualTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    ACEAutoCraft::FCatalog Recipes;
    if(!TestTrue(TEXT("Load ACE cookbook"),Recipes.Load(IPluginManager::Get().FindPlugin(TEXT("ACEClient"))->
        GetBaseDir()/TEXT("ClientMods/autocraft/catalog.json"))))return false;
    int32 Options=0,Resumes=0;
    FSequence Seq;
    for(const auto& Q:Catalog())if(Q.PalenqualWeapon())
    {
        const auto Base=Q.ProducedItem();
        for(uint32 Mask=0;Mask<32;++Mask)
        {
            const bool Valid=FPlatformMath::CountBits(Mask)==3;
            TestEqual(TEXT("Require three choices"),Palenqual::Plan(Seq,Base,Mask,{},275,{},100).IsEmpty(),Valid);
            if(!Valid)continue;
            ++Options;
            TestEqual(TEXT("Three hunts, trades and crafts"),Seq.Steps.Num(),9);
            TSet<uint32> Ingredients;
            for(const auto& Task:Seq.Steps)
            {
                if(Task.Kind==ETask::Collect)TestTrue(TEXT("Rubble source mapped"),CollectionSite(Task.Output)!=nullptr);
                if(Task.Kind==ETask::Exchange)TestTrue(TEXT("Trade correct rubble with Ngationa"),
                    Task.Contact&&Task.Target==24053&&Ingredients.Contains(Task.Source)&&Task.Source+Task.Output==22387);
                Ingredients.Add(Task.Output);
            }
            for(uint32 Prior=0;Prior<32;++Prior)
            {
                if((Prior&Mask)!=Prior||Prior==Mask)continue;
                Palenqual::FStock Stock;
                uint32 Target=Palenqual::Weapon(Base,Prior);
                Stock.Add(Base,Target,71);
                Stock.Add(Base,Seq.FinishedWeapon,72);
                TestEqual(TEXT("Exact partial variant"),Stock.Attached,Prior);
                Stock.Totems=Mask;
                const auto Reason=Palenqual::Plan(Seq,Base,Mask,Stock,1,{},100);
                if(Prior==24&&Mask==28)
                {
                    TestTrue(TEXT("Refuse inconsistent ACE recipe"),!Reason.IsEmpty()&&!Seq.Current());
                    continue;
                }
                if(!TestTrue(*Q.Name,Reason.IsEmpty()&&Seq.WeaponGuid==71))return false;
                ++Resumes;
                TestEqual(TEXT("Only remaining upgrades"),Seq.Steps.Num(),3-FPlatformMath::CountBits(Prior));
                for(const FTask& Task:Seq.Steps)
                {
                    TestTrue(TEXT("Only use a selected totem"),Task.Kind==ETask::Combine&&Task.Target==Target&&Ingredients.Contains(Task.Source));
                    TestTrue(TEXT("Exact ACE recipe"),Recipes.Recipes.ContainsByPredicate([&](const auto& Recipe)
                    {return Recipe.Source==Task.Source&&Recipe.Target==Task.Target&&Recipe.Output==Task.Output&&
                        Recipe.Skill==0&&Recipe.SourceCount==1&&Recipe.TargetCount==1;}));
                    TestEqual(TEXT("Same weapon family"),ComponentName(Task.Output),Q.Name);
                    Target=Task.Output;
                }
                TestEqual(TEXT("Verified final class"),Target,Seq.FinishedWeapon);
            }
        }
    }
    TestEqual(TEXT("All weapon selections"),Options,30);
    TestEqual(TEXT("Safe resume states"),Resumes,207);
    Palenqual::FStock Stock;
    Stock.Add(11238,11238,15);
    TMap<FString,FStamp> Timers;
    Timers.Add(TEXT("hareltahkill1"),{1,-1,95,72000});
    Timers.Add(TEXT("menhirrubbleepickup"),{1,-1,95,72000});
    TestFalse(TEXT("Missing rubble on cooldown"),Palenqual::Plan(Seq,11238,7,Stock,275,Timers,100).IsEmpty());
    Stock.Add(11238,11155,16);
    TestTrue(TEXT("Have rubble, skip level 70 hive and pickup timer"),Palenqual::Plan(Seq,11238,7,Stock,60,Timers,100).IsEmpty());
    Timers.Add(TEXT("ringquest02"),{1,-1,95,72000});
    TestFalse(TEXT("Turn-in timer checked separately"),Palenqual::Plan(Seq,11238,7,Stock,60,Timers,100).IsEmpty());
    Stock.Add(11238,11232,17);
    TestTrue(TEXT("Have totem, skip turn-in timer"),Palenqual::Plan(Seq,11238,7,Stock,60,Timers,100).IsEmpty()&&Seq.Steps.Num()==7);
    Stock.Add(11238,11245,18);
    TestFalse(TEXT("No arbitrary duplicate choice"),Palenqual::Plan(Seq,11238,7,Stock,275,{},100).IsEmpty());
    FRun Run;
    Run.Phase=EPhase::Hunt;
    Run.Index=Catalog().IndexOfByPredicate([](const FQuest& Q){return Q.ProducedItem()==11238;});
    FACEPosition Here;
    Here.CellId=0x20ba0011;Here.Location=FVector(71.8,.06,90);
    TMap<int32,FACEWorldObject> Nearby;
    auto Portal=[&](int32 Id,uint32 Rubble,double X)
    {
        const auto& Site=*CollectionSite(Rubble);
        auto& O=Nearby.FindOrAdd(Id);
        O.Guid=Id;O.ItemType=ACEItemType::Portal;O.Name=Site.Entrance;
        O.WeenieClassId=Site.Portal;O.bHasPosition=true;O.Position=Here;O.Position.Location.X=X;
    };
    Palenqual::Plan(Run.Sequence,11238,7,{},275,{},100);
    Portal(10,11151,73.);
    Run.LocateHive(Here,Nearby,10.);
    TestTrue(TEXT("Do not enter a nearby unselected hive"),Run.Plan.IsEmpty());
    Portal(12,11153,84.);
    Run.Patrolling=true;
    Run.LocateHive(Here,Nearby,11.);
    TestTrue(TEXT("Take the visible selected hive before the first scheduled one"),
        Run.Sequence.Current()&&Run.Sequence.Current()->Output==11153&&Run.PortalWCID==11223&&
        Run.Sequence.HivePortal==12&&!Run.Patrolling&&Run.Travel.Destination==0x028b026c);
    Nearby.Remove(12);
    Run.LocateHive(Here,Nearby,12.);
    TestTrue(TEXT("Do not walk into a despawned hive"),Run.Plan.IsEmpty()&&!Run.Sequence.HivePortal);
    Here.CellId=0x028c0276;
    Run.LocateHive(Here,Nearby,13.);
    TestTrue(TEXT("Resume inside a requested hive"),Run.Sequence.Current()&&Run.Sequence.Current()->Output==11154);
    TestTrue(TEXT("Do not reorder trades and combinations"),Run.Sequence.Steps[3].Source==11155&&
        Run.Sequence.Steps[6].Target==11238);
    const auto& Trade=Palenqual::Boons()[0].Trade;
    FACEAutoQuestState A;
    A.Running=true;A.Run=Run;A.Run.Sequence.Cursor=3;A.Run.Sequence.Pending=13.;A.Run.Speaker=14;
    A.Observe(TEXT("heal the stones in the northwest."),Trade.Name,ACEChatMessageType::Tell,14.);
    TestFalse(TEXT("Wrong ring response ignored"),A.Run.Sequence.Confirmed);
    A.Observe(Trade.Reply,Trade.Name,ACEChatMessageType::Tell,15.);
    TestTrue(TEXT("Selected ring response accepted"),A.Run.Sequence.Confirmed);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestShopExitTest,"ACE.Plugins.AutoQuest.ShopExit",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestShopExitTest::RunTest(const FString&)
{
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read shop terrain"),Dat->LoadDatDirectory(Directory)))return false;
    for(uint32 X=0xbd;X<=0xbf;++X)for(uint32 Y=0x8f;Y<=0x91;++Y)
        if(!TestNotNull(TEXT("Shop area"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))))return false;
    FACEPosition Shop;
    Shop.CellId=0xbe900102;Shop.Location={155.872,83.766,23.206};
    TestTrue(TEXT("Can resume inside the merchant's shop before a footprint is drawn"),
        Dat->IsBuildingInteriorEnvCell(Shop.CellId,100.f));
    TestFalse(TEXT("An outdoor cell in that block is not a shop"),Dat->IsBuildingInteriorEnvCell(0xbe900034,100.f));
    const FVector2D Here=ACEWaypoint::Coordinates(Shop);
    const FVector2D Goal(54.8927675,10.35406625);
    const FVector2D Start(Shop.Location);
    TArray<FVector> Path;
    TestTrue(TEXT("Leave the Trothyr key merchant for a distant dungeon"),
        ACEDungeonPath::Approach(Dat,Shop.CellId,Shop.Location,
            Start+(ACEAutoQuest::WalkPoint(Here,Goal,{})-Here)*240.,{},Path,true,nullptr,
            Start+(Goal-Here)*240.)&&!Path.IsEmpty()&&FVector::Dist2D(Shop.Location,Path.Last())>8.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEQuestArwicTest,"ACE.Plugins.AutoQuest.Arwic",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEQuestArwicTest::RunTest(const FString&)
{
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read Arwic geometry"),Dat->LoadDatDirectory(Directory)))return false;
    Dat->GetOrBuildLandblockMesh(0xc6a90000);
    Dat->GetOrBuildLandblockMesh(0xc6a80000);
    const FVector Start(46.805,4.219,42.006);
    const FVector2D Goal(92.5098,61.0224);
    TArray<FVector> Path;
    if(!TestTrue(TEXT("Reach the translator from the Arwic portal drop"),
        ACEDungeonPath::Approach(Dat,0xc6a90009,Start,Goal,71.281,Path,false,nullptr,Goal,0xc6a9001b,{},true)))return false;
    TestTrue(TEXT("Enter the corner tower through its diagonal opening"),
        Path.ContainsByPredicate([](FVector P){return FVector::Dist(P,FVector(23.,23.,42.084))<1.;}));
    TestTrue(TEXT("Reach the translator's floor, not the courtyard below"),
        !Path.IsEmpty()&&FMath::Abs(Path.Last().Z-71.281)<.5&&FVector2D::Distance(FVector2D(Path.Last()),Goal)<1.);
    ACEDungeonPath::FPortals Avoid;
    Avoid.Obstacles.Add({1,FVector(23,23,42),1.5,3.});
    if(ACEDungeonPath::Approach(Dat,0xc6a90009,Start,Goal,71.281,Path,false,nullptr,Goal,0xc6a9001b,Avoid,true))
    {
        FVector From=Start;
        for(const FVector& P:Path)
        {
            TestFalse(TEXT("A portal in the doorway still blocks the approach"),Avoid.Blocks(From,P));
            From=P;
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEQuestBelligTest,"ACE.Plugins.AutoQuest.BelligBase",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEQuestBelligTest::RunTest(const FString&)
{
    const auto* Site=ACEAutoQuest::CollectionSite(1436);
    if(!TestNotNull(TEXT("Hammer of Lightning source"),Site))return false;
    TestTrue(TEXT("Use the lower entrance from the Facility Hub approach"),
        Site->Portal==373&&Site->EntryCell==0x01d40115&&Site->Arrival.Equals(FVector(40,-30,0),.01));
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read tower geometry"),Dat->LoadDatDirectory(Directory)))return false;
    Dat->GetOrBuildLandblockMesh(0x93950000);
    TArray<FVector> Path;
    for(const auto& Start:{FVector(69.954,98.338,119.745),FVector(66.2731,104.073,113.)})
    {
        float Height=0;
        const auto* Terrain=Dat->FindLandblockMesh(0x93950000);
        if(!Terrain||!FACELandblockMeshBuilder::SampleHeightAc(*Terrain,Start.X,Start.Y,Height))return false;
        TestTrue(TEXT("Walk to the base below the cliff"),ACEDungeonPath::Approach(Dat,0x93950015,
            FVector(Start.X,Start.Y,Height),{82.5,137},106.9,Path));
    }
    TestTrue(TEXT("Climb from Bellig Tower Base to the hammer carrier"),
        ACEDungeonPath::Find(Dat,Site->EntryCell,Site->Arrival,Site->Cell,FVector2D(Site->Point),Path,true)&&
        !Path.IsEmpty()&&FMath::Abs(Path.Last().Z-Site->Point.Z)<1.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEQuestRescueTest,"ACE.Plugins.AutoQuest.PrisonApproach",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEQuestRescueTest::RunTest(const FString&)
{
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read prison terrain"),Dat->LoadDatDirectory(Directory)))return false;
    for(uint32 X=0xda;X<=0xdc;++X)for(uint32 Y=0x73;Y<=0x75;++Y)
        if(!TestNotNull(TEXT("Prison area"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))))return false;
    TestTrue(TEXT("Prison is part of the surface building"),Dat->IsBuildingInteriorEnvCell(0xdb74010a,100.f));
    TArray<FVector> Path;
    const FVector2D To(110.655,41.6003);
    for(const auto Start:{FVector(92.134,90.587,18.006),FVector(97.1879,41.8587,16.0048)})
    {
        const bool Found=ACEDungeonPath::Approach(Dat,Start.Z<17?0xdb740104:0xdb74001c,
            Start,To,12.005,Path,false,nullptr,To,0xdb74010a,{},true);
        TestTrue(TEXT("Descend to talking distance on the outside of the bars"),Found&&!Path.IsEmpty()&&
            FMath::Abs(Path.Last().Z-12.)<.8&&FVector2D::Distance(FVector2D(Path.Last()),To)<2.&&Path.Last().X<=109.1);
    }
    const auto* Site=ACEAutoQuest::CollectionSite(6880);
    if(!TestTrue(TEXT("Guard route includes an outdoor check"),Site&&Site->SpawnNPC==6848&&
        Site->Creature==6882&&Site->Circuit.Num()==1&&Site->Stop(1).Cell==0xdb740023))return false;
    auto From=ACEAutoQuest::FCollectionSite::FStop{0xdb740109,{108.494,41.700,12.006}};
    for(int32 I:{0,1,0})
    {
        const auto Stop=Site->Stop(I);
        const FVector2D Aim(Stop.Point);
        Path.Reset();
        const bool Found=ACEDungeonPath::Approach(Dat,From.Cell,From.Point,Aim,Stop.Point.Z,Path,false,nullptr,Aim,Stop.Cell);
        TestTrue(*FString::Printf(TEXT("Guard check %08x to %08x reaches the correct floor"),From.Cell,Stop.Cell),
            Found&&!Path.IsEmpty()&&FVector::Distance(Path.Last(),Stop.Point)<1.5);
        From=Stop;
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEQuestSpawnTest,"ACE.Plugins.AutoQuest.TriggeredSpawn",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEQuestSpawnTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FACEAutoQuestState State;
    State.Running=true;
    auto& R=State.Run;
    R.Index=Catalog().IndexOfByPredicate([](const auto& Q){return Q.NPC==6848&&Q.Offers.Num()&&Q.Offers[0].WCID==6879;});
    if(!TestTrue(TEXT("Dryreach event data"),R.Index!=INDEX_NONE&&CollectionSite(6880)))return false;
    R.Change(EPhase::Hunt,1.);
    auto& Seq=R.Sequence;
    Seq.Plan(R.Index,0,{},0xdb740109);
    if(!TestTrue(TEXT("Dialogue followed by a key hunt"),Seq.Steps.Num()==2&&Seq.Steps[1].Output==6880))return false;
    auto Speak=[&](double Now)
    {
        R.Speaker=101;Seq.Pending=Now;
        const FString Alert=TEXT("Shhhh!  I think I hear someone coming!");
        State.Observe(Alert,TEXT("Other"),ACEChatMessageType::Tell,Now+1.);
        State.Observe(TEXT("Find my belongings"),TEXT("Dansha-Ki"),ACEChatMessageType::Tell,Now+2.);
        TestFalse(TEXT("Only her alert confirms the trigger"),Seq.Confirmed);
        State.Observe(Alert,TEXT("Dansha-Ki"),ACEChatMessageType::Tell,Now+3.);
        TestTrue(TEXT("Confirmed alert"),Seq.Confirmed);
        Seq.Advance();R.Change(EPhase::Hunt,Now+3.);
        Seq.Destination=*CollectionSite(6880);
    };
    Speak(2.);
    using Action=FRun::ESpawnAction;
    TestTrue(TEXT("Wait starts upstairs"),R.CheckSpawn(45.,false)==Action::Wait);
    TestTrue(TEXT("Defense can delay departure without restarting the search"),R.CheckSpawn(57.,true)==Action::Wait);
    TestTrue(TEXT("Walk outside when empty"),R.CheckSpawn(58.,false)==Action::Move&&R.SpawnStop().Cell==0xdb740023);
    TestTrue(TEXT("Pause to look outside"),R.CheckSpawn(65.,false)==Action::Wait);
    TestTrue(TEXT("Return to the generator"),R.CheckSpawn(78.,false)==Action::Move&&R.SpawnStop().Cell==0xdb740104);
    R.Track(11,Map(0xdb74,106.53,44.50),81.,0xdb740022,16.005);
    TestTrue(TEXT("Use the sighting's actual room and height"),R.SpawnStop().Cell==0xdb740022&&
        R.SpawnStop().Point.Equals(FVector(106.53,44.50,16.005),.001));
    R.Track(0,{},83.);
    TestTrue(TEXT("An active pickup prevents a revisit"),R.CheckSpawn(226.,true)==Action::Wait&&Seq.Cursor==1);
    TestTrue(TEXT("Retry only the triggering conversation"),R.CheckSpawn(228.,false)==Action::Revisit&&
        Seq.Current()&&Seq.Current()->Target==6848&&!Seq.Pending&&!Seq.Confirmed&&!R.Speaker&&!R.Walk&&!R.Patrol);
    Speak(235.);
    R.CheckSpawn(250.,false);
    TestTrue(TEXT("No unbounded NPC retries"),R.CheckSpawn(431.,false)==Action::Expired&&Seq.Cursor==1);
    Seq.RetriedSpawn=false;
    Seq.Steps[0].Kind=ETask::Exchange;
    TestFalse(TEXT("Never replay a hand-in"),Seq.RetrySpawnVisit());
    Seq.Plan(R.Index,0,{{6880,1}},0xdb740109);
    TestTrue(TEXT("An existing key bypasses the hunt"),Seq.Steps.Num()==1&&Seq.Current()->Kind==ETask::Visit);
    Seq.Plan(R.Index,0,{{6879,1}},0xdb740109);
    TestFalse(TEXT("A recovered pack needs no trigger or guard"),!!Seq.Current());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEQuestCastleTest,"ACE.Plugins.AutoQuest.CastleApproach",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEQuestCastleTest::RunTest(const FString&)
{
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read castle terrain"),Dat->LoadDatDirectory(Directory)))return false;
    for(uint32 X=0xde;X<=0xe0;++X)for(uint32 Y=0x5f;Y<=0x62;++Y)
        if(!TestNotNull(TEXT("Castle area"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))))return false;
    TestTrue(TEXT("Castle upper floor is a building"),Dat->IsBuildingInteriorEnvCell(0xdf610120,100.f));
    for(const auto Start:{FVector(92.184,188.997,18.006),FVector(71.183,152.756,16.741)})
    {
        TArray<FVector> Path;
        const FVector2D To(93.6198,192.+18.062);
        const bool Found=ACEDungeonPath::Approach(Dat,Start.X>90?0xdf600020:0xdf600017,
            Start,To,28.5125,Path,false,nullptr,To,0xdf610120);
        TestTrue(TEXT("Join the courtyard to the Baron's upper floor across the landblock seam"),
            Found&&!Path.IsEmpty()&&FMath::Abs(Path.Last().Z-28.5125)<1.5);
        TestTrue(TEXT("Path reaches the stair landing before the target"),
            Path.ContainsByPredicate([](const FVector& P){return P.Z>20.&&P.Z<27.9;}));
    }
    ACEAutoQuest::FRun Run;
    Run.Change(ACEAutoQuest::EPhase::Hunt,1.);
    Run.Track(7,{76.84,-24.275},2.,0xdf610120,28.5125);
    const int32 Revision=Run.Revision;
    Run.Track(7,{76.84,-24.275},3.,0xdf610120,28.5125);
    TestEqual(TEXT("A stationary sighting preserves stair progress"),Run.Revision,Revision);
    Run.Track(7,{76.84,-24.275},4.,0xdf610110,18.);
    TestTrue(TEXT("Replan for a different floor at the same coordinates"),Run.Revision>Revision);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestTrothyrTest,"ACE.Plugins.AutoQuest.Trothyr",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestTrothyrTest::RunTest(const FString&)
{
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read Trothyr terrain"),Dat->LoadDatDirectory(Directory)))return false;
    TArray<FVector> Route;
    TestTrue(TEXT("Recover from the pit to the hammer room"),
        ACEDungeonPath::Find(Dat,0x01fd0100,FVector(65.564,-105.982,-23.994),
            0x01fd0107,FVector2D(61.9445,-109.383),Route,true));
    int32 Count=0;
    for(int32 I=1;I<Route.Num();++I)
    {
        if(FMath::Abs(Route[I].Z+18.)>.1||FMath::Abs(Route[I-1].Z+18.)>.1||
            !ACEDungeonPath::JumpEdge(0x01fd0100,Route[I-1],Route[I]))continue;
        for(double X:{65.,75.})
            TestTrue(TEXT("Keep the jump clear of the wall trim"),
                FMath::PointDistToSegmentSquared(FVector(X,-105,-18),Route[I-1],Route[I])>=16.);
        ++Count;
    }
    TestEqual(TEXT("Cross straight to the opposite ledge"),Count,1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestTimaruTest,"ACE.Plugins.AutoQuest.Timaru",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestTimaruTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FACEPosition Base,Village;
    Base.CellId=0x1db60016;Base.Location=FVector(71.387,134.291,90.010);
    Village.CellId=0x1db60106;Village.Location=FVector(188.83,128.1,120.005);
    int32 Choices=0;
    for(const auto& Q:Catalog())if(Q.Matches(10951))
    {
        ++Choices;
        TestTrue(TEXT("Town Network arrives below the village"),Timaru::NeedsPassage(Q,Base));
        TestFalse(TEXT("Once in Timaru go straight to the recipient"),Timaru::NeedsPassage(Q,Village));
    }
    TestEqual(TEXT("All Hea Totem exchanges need Timaru"),Choices,3);
    FACEPosition Beside=Base;
    Beside.CellId=0x1db6001e;Beside.Location=FVector(75.595,134.562,90.005);
    const double Range=FVector2D::Distance(FVector2D(Beside.Location),FVector2D(76.6208,134.649));
    TestTrue(TEXT("Talk from the edge of the gatekeeper's collision"),WithinTalkRange(Beside,0x1db60020,Range,90.006));
    TestFalse(TEXT("No interaction through a floor"),WithinTalkRange(Beside,0x1db6001e,Range,120.005));
    TestFalse(TEXT("Walk through the door first"),WithinTalkRange(Beside,0x1db60106,Range,90.006));
    TestTrue(TEXT("Use the selected recipient from inside his room"),WithinTalkRange(Village,0x1db60106,1.2,120.005));
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read Timaru"),Dat->LoadDatDirectory(Directory)))return false;
    for(uint32 X=0x1c;X<=0x1f;++X)for(uint32 Y=0xb5;Y<=0xb7;++Y)
        if(!TestNotNull(TEXT("Timaru landblock"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))))return false;
    TArray<FVector> VillagePath;
    const FVector2D Network(181.401,93.5886);
    TestTrue(TEXT("Leave the reward tent for Town Network inside the stockade"),ACEDungeonPath::Approach(Dat,
        Village.CellId,Village.Location,Network,120.198,VillagePath,false,nullptr,Network,0x1db6003c)&&!VillagePath.IsEmpty());
    const auto& Ngationa=Palenqual::Boons()[0].Trade;
    TestTrue(TEXT("Reach Ngationa inside the tent"),ACEDungeonPath::Approach(Dat,Village.CellId,
        Village.Location,FVector2D(Ngationa.Point),Ngationa.Point.Z,VillagePath,false,nullptr,
        FVector2D(Ngationa.Point),Ngationa.Cell)&&!VillagePath.IsEmpty());
    for(FVector At:{Base.Location,FVector(192.+72.987,129.107,90.006)})
    {
        const FVector2D Gate(76.6208,134.649);
        for(int I=0;I<12&&FVector2D::Distance(FVector2D(At),Gate)>2.;++I)
        {
            const bool Far=FVector2D::Distance(FVector2D(At),Gate)>76.;
            const auto Goal=Far?FVector2D(At)+(Gate-FVector2D(At)).GetClampedToMaxSize(72.):Gate;
            TArray<FVector> Points;
            if(!TestTrue(TEXT("Route to Firanauri"),ACEDungeonPath::Approach(Dat,Base.CellId,At,
                Goal,Far?TOptional<double>():TOptional<double>(90.006),Points,Far,nullptr,Gate)&&!Points.IsEmpty()))break;
            At=Points.Last();
        }
        TestTrue(*FString::Printf(TEXT("Reach the keeper from below Timaru, ended at %s"),*At.ToString()),
            FVector2D::Distance(FVector2D(At),Gate)<9.&&FMath::Abs(At.Z-90.)<1.);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestMountainTest,"ACE.Plugins.AutoQuest.MountainCorner",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestMountainTest::RunTest(const FString&)
{
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read plateau terrain"),Dat->LoadDatDirectory(Directory)))return false;
    for(uint32 X=0x18;X<=0x19;++X)for(uint32 Y=0xbb;Y<=0xbc;++Y)
        if(!TestNotNull(TEXT("Marae landblock"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))))return false;
    if(!TestNotNull(TEXT("Tree terrain"),Dat->GetOrBuildLandblockMesh(0x1ab60000)))return false;
    // The 1AB6 tree comes from RegionDesc, not the landblock's object list.
    // Setup 02000246 has an 85 cm trunk scaled to 1.387 by its placement.
    for(FVector2D Goal:{FVector2D(55.5,15.5),FVector2D(65,24)})
    {
        FVector At(48.011,8.283,70.793);
        TArray<FVector> Points;
        if(TestTrue(TEXT("Route around generated flora"),ACEDungeonPath::Approach(
            Dat,0x1ab60011,At,Goal,{},Points,true)&&!Points.IsEmpty()))
        {
            for(const auto& P:Points)
            {
                const FVector Tree(56.206,15.589,0.);
                TestTrue(TEXT("Steer clear of the scaled trunk"),FMath::PointDistToSegmentSquared(Tree,
                    FVector(At.X,At.Y,0.),FVector(P.X,P.Y,0.))>FMath::Square(.85*1.387+.48));
                At=P;
            }
        }
    }
    // Two more live stalls. The player can already be touching both
    // cylinders in 24B9 when the route starts or a leg is retried.
    if(!TestNotNull(TEXT("Scenery cluster"),Dat->GetOrBuildLandblockMesh(0x24b90000))||
       !TestNotNull(TEXT("Adjacent scenery"),Dat->GetOrBuildLandblockMesh(0x23b90000)))return false;
    for(FVector At:{FVector(127.030,34.347,122.006),FVector(122.501,27.405,122.005)})
    {
        TArray<FVector> Points;
        const FVector2D Goal(78,26);
        if(!TestTrue(TEXT("Escape between the two trees"),ACEDungeonPath::Approach(
            Dat,0x24b9002a,At,Goal,{},Points,true)&&!Points.IsEmpty()))continue;
        for(const auto& P:Points)
        {
            for(const auto& Trunk:{FVector(120.975,28.573,1.218*1.182),FVector(122.475,25.695,1.148*1.073)})
            {
                const FVector Base(Trunk.X,Trunk.Y,0.);
                const double Gap=FMath::Min(FVector::Dist2D(Base,At),Trunk.Z+.48);
                TestTrue(TEXT("No shortcut through either tree"),FMath::PointDistToSegmentSquared(
                    Base,FVector(At.X,At.Y,0.),FVector(P.X,P.Y,0.))>=FMath::Square(Gap-.01));
            }
            At=P;
        }
        TestTrue(TEXT("Continue past the cluster"),FVector2D::Distance(FVector2D(At),Goal)<2.);
    }
    // Recorded on Coldeve. North and south walkable faces meet only at
    // (168,168). The intervening triangle at (168.5,167.75) is too steep.
    for(FVector At:{FVector(171.201,188.471,192.030),FVector(168.500,168.011,198.501)})
    {
        const FVector2D Goal(108,84);
        TArray<FVector> Points;
        for(int I=0;I<16&&FVector2D::Distance(FVector2D(At),Goal)>28.;++I)
        {
            const auto Aim=FVector2D(At)+(Goal-FVector2D(At)).GetClampedToMaxSize(72.);
            if(!TestTrue(TEXT("Find a pass on the plateau"),ACEDungeonPath::Approach(
                Dat,0x18bb0040,At,Aim,{},Points,true,nullptr,Goal)&&!Points.IsEmpty()))break;
            for(const auto& P:Points)
            {
                if(At.Y>=168.&&P.Y<168.)
                {
                    const double X=FMath::Lerp(At.X,P.X,(168.-At.Y)/(P.Y-At.Y));
                    TestTrue(TEXT("Avoid the zero-width crossing"),FMath::Abs(X-168.)>1.);
                }
                At=P;
            }
        }
        TestTrue(TEXT("Reach the next search area on foot"),FVector2D::Distance(FVector2D(At),Goal)<=28.);
    }
    return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestPatrolTest,"ACE.Plugins.AutoQuest.OutdoorSearch",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestPatrolTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    // The four Marae Plateau generators can spawn either champion.
    // Check outer and interior cells in each region for both hunts.
    int32 PalenqualChoices=0;
    FRun Ralirea;
    const auto& Quests=Catalog();
    for(int32 Index=0;Index<Quests.Num();++Index)
    {
        const FQuest& Choice=Quests[Index];
        if(Choice.Matches(10951))++PalenqualChoices;
        else if(Choice.Matches(10950))Ralirea.Index=Index;
        else continue;
        const FVector2D Sites[]={{-70.45,48.45},{-73.95,48.65},{-75.15,53.25},{-80.55,48.45},
            {-74.15,42.45},{-77.75,47.55},{-82.75,44.45},{-81.45,42.95},{-75.05,45.55}};
        for(const FVector2D& Site:Sites)
            TestTrue(*(Choice.Name+TEXT(" searches near ")+Site.ToString()),
                Choice.Patrol.ContainsByPredicate([&](const FVector2D& Stop){return FVector2D::Distance(Stop,Site)*240.<=104.;}));
    }
    TestEqual(TEXT("All three Palenqual turn-ins search for Hea Temenua"),PalenqualChoices,3);
    if(!TestTrue(TEXT("Hunting Aun Ralirea exists"),Quests.IsValidIndex(Ralirea.Index)))return false;
    const auto& Circuit=Quests[Ralirea.Index].Patrol;
    Ralirea.Change(EPhase::Hunt,1.);
    Ralirea.EnterPatrol({-75.3,45.1},2.);
    if(!TestTrue(TEXT("Join from the old six-point search area"),Ralirea.Patrolling))return false;
    const int32 Start=Ralirea.Patrol;
    TSet<FVector2D> Visited;
    for(int32 I=0;I<Circuit.Num();++I)
    {
        const FVector2D Point=Circuit[Ralirea.Patrol];
        Visited.Add(Point);
        Ralirea.EnterPatrol(Point,3.+I);
        if(!TestTrue(TEXT("Advance the plateau search"),Ralirea.NextPatrolPoint(false,3.+I)))return false;
    }
    TestEqual(TEXT("Visit distinct search areas before repeating"),Visited.Num(),Circuit.Num());
    TestEqual(TEXT("Resume the circuit at its entry point"),Ralirea.Patrol,Start);
    int32 HuntCount=0,Expanded=0,Stops=0;
    for(int32 I=0;I<Quests.Num();++I)
    {
        const auto& Q=Quests[I];
        if(Q.Targets.IsEmpty())continue;
        ++HuntCount;
        if(!TestTrue(*Q.Name,!Q.Patrol.IsEmpty()))return false;
        if(!Q.AdditionalPatrols.IsEmpty())++Expanded;
        for(int32 Area=0;Area<=Q.AdditionalPatrols.Num();++Area)
        {
            const auto Path=Q.Area(Area);
            Stops+=Path.Num();
            if(!TestTrue(*Q.Name,!Path.IsEmpty()))return false;
        }
    }
    TestEqual(TEXT("Review every catalog hunt"),HuntCount,301);
    TestTrue(TEXT("Distant spawn groups have independent circuits"),Expanded>0);
    AddInfo(FString::Printf(TEXT("Checked %d hunts, %d multi-area, %d search stops"),HuntCount,Expanded,Stops));
    for(uint32 Target:{25957u,9020u,7980u,7979u,9071u,11219u,11221u,11223u,11225u,11227u})
    {
        const auto* Search=ObjectiveSearch(Target);
        TestTrue(*FString::Printf(TEXT("Intermediate search route for %u"),Target),Search&&!Search->Patrol.IsEmpty());
    }
    FRun Multiple;
    Multiple.Index=Quests.IndexOfByPredicate([](const FQuest& Q){return Q.Name==TEXT("Hea Windreave");});
    if(!TestTrue(TEXT("Check the coastal hunt"),Quests.IsValidIndex(Multiple.Index)))return false;
    const auto& Coast=Quests[Multiple.Index];
    if(!TestTrue(TEXT("Hunt includes separated areas"),!Coast.AdditionalPatrols.IsEmpty()))return false;
    Multiple.Change(EPhase::Hunt,1.);
    Multiple.EnterPatrol(Coast.Area(1)[0],2.);
    if(!TestTrue(TEXT("Join at the nearest secondary area"),Multiple.Patrolling&&Multiple.SearchArea==1))return false;
    int32 Total=Coast.Patrol.Num();
    for(const auto& Area:Coast.AdditionalPatrols)Total+=Area.Num();
    TSet<FVector2D> Checked;
    for(int32 I=0;I<Total;++I)
    {
        const auto At=Coast.Area(Multiple.SearchArea)[Multiple.Patrol];
        Multiple.EnterPatrol(At,3.+I);
        if(!TestTrue(TEXT("Never restart an old circuit during travel"),Multiple.Patrolling&&!Checked.Contains(At)))return false;
        Checked.Add(At);
        if(!TestTrue(TEXT("Advance to next outdoor location"),Multiple.NextPatrolPoint(false,4.+I)))return false;
    }
    TestTrue(TEXT("Survey all areas without granting credit"),Checked.Num()==Total&&!Multiple.Kills);
    Multiple.Change(EPhase::Return,Total+5.);
    TestTrue(TEXT("Clear all area history on return"),Multiple.Surveyed.IsEmpty()&&Multiple.SearchArea==0&&!Multiple.Transferring);

    FRun Run;
    Run.Index=Catalog().IndexOfByPredicate([](const FQuest& Q){return Q.Matches(29353);});
    if(!TestTrue(TEXT("Arctic hunt exists"),Catalog().IsValidIndex(Run.Index)))return false;
    const auto& Q=Catalog()[Run.Index];
    const auto Ridge=Map(0x27f4,55.695,152.086);
    const auto Caul=Map(0x0909,37.116,83.788);
    const TArray<FTravel> Shortcuts={
        {ETravel::Direct,49563,43,TEXT("Facility Hub Portal Gem"),Map(0x8a02,58.6391,-89.9231),0x8a020212,0,60.},
        {ETravel::Spell,48,0,TEXT("Primary Portal Recall"),Q.Patrol[0],0,0,10.}
    };
    Run.Change(EPhase::Hunt,10.);
    Run.EnterPatrol(Caul,11.);
    Plan(Caul,Q.Patrol[0],Run,275,Shortcuts);
    TestTrue(TEXT("Travel to the hunting grounds can still use a recall"),!Run.Patrolling&&Run.Travel.Kind==ETravel::Spell);
    Run.EnterPatrol(Ridge,12.);
    TestTrue(TEXT("Enter an active outdoor search at a nearby point"),Run.Patrolling&&
        FVector2D::Distance(Ridge,Q.Patrol[Run.Patrol])*240.<100.);
    auto Path=Plan(Ridge,Q.Patrol[0],Run,275,Shortcuts);
    TestTrue(TEXT("No hub detour even when a recall lands exactly at the next objective"),
        Path.Num()==1&&!Path[0].TravelExit&&Run.Travel.Kind==ETravel::None);
    Run.Plan=Path;Run.Overland=true;
    {
        FRun Trial=Run;
        Trial.Walk=Map(0x1ab6,55.5,15.5);
        auto Move=Point(*Trial.Walk,73.);
        Move->SetStringField(TEXT("action"),TEXT("move"));
        Trial.SearchPosition=Map(0x1ab6,48,8);
        TestFalse(TEXT("Begin a search leg"),Trial.WaypointStalled(Move.Get(),1.));
        TestFalse(TEXT("No timeout during a fight"),Trial.WaypointStalled(nullptr,2.)||Trial.WaypointStalled(Move.Get(),30.));
        for(int I=1;I<=4;++I)
            TestFalse(TEXT("Allow short recoveries"),Trial.WaypointStalled(Move.Get(),30.+I));
        for(int I=0;I<=5;++I)
        {
            Trial.SearchPosition=Map(0x1ab6,54.6,I%2?15.04:15.88);
            TestEqual(TEXT("Actual progress resets the clock, sideways movement does not"),
                Trial.WaypointStalled(Move.Get(),35.+I),I==5);
        }
        ++Trial.Revision;
        TestFalse(TEXT("Do not transfer a stall to the next leg"),Trial.WaypointStalled(Move.Get(),41.));
    }
    const auto IceGoal=Map(0x26f0,72,72);
    auto Ice=[&](double X){return Run.SearchLoop(Map(0x26f0,X,152),IceGoal);};
    TestFalse(TEXT("An initial detour is allowed"),Ice(72)||Ice(46)||Ice(72)||Ice(94));
    TestTrue(TEXT("Repeating the ice traverse without closing on the objective is a loop"),Ice(72));
    const int32 Failed=Run.Patrol;
    TestTrue(TEXT("Recover blocked movement locally"),Run.RecoverBlockedRoute()&&Run.Patrolling&&Run.Patrol!=Failed);
    TestFalse(TEXT("A new search area starts with a fresh progress record"),Ice(72)||Ice(72));
    for(int I=0;I<Q.Patrol.Num();++I)
        if(I!=Failed)TestTrue(TEXT("Choose the closest remaining point"),
            FVector2D::DistSquared(Ridge,Q.Patrol[Run.Patrol])<=FVector2D::DistSquared(Ridge,Q.Patrol[I]));
    TSet<int32> Seen{Failed};
    for(int I=1;I<Q.Patrol.Num();++I)
    {
        const auto At=Q.Patrol[Run.Patrol];
        Seen.Add(Run.Patrol);
        Run.EnterPatrol(At,12.+I);
        if(!TestTrue(TEXT("Arrival advances the search"),Run.NextPatrolPoint(false,12.+I)))return false;
        Path=Plan(At,Q.Patrol[Run.Patrol],Run,275,Shortcuts);
        TestTrue(TEXT("Walk the circuit including wraparound"),Path.Num()==1&&!Path[0].TravelExit&&Run.Patrolling);
    }
    TestTrue(TEXT("Cover each area once per sweep without granting credit"),Seen.Num()==Q.Patrol.Num()&&!Run.Kills);
    for(int I=1;I<Q.Patrol.Num();++I)
        TestTrue(TEXT("A blocked point does not end a sweep"),Run.NextPatrolPoint(true,100.+I));
    TestFalse(TEXT("Stop instead of cycling all blocked points"),Run.NextPatrolPoint(true,200.));
    Run.Change(EPhase::Return,201.);
    TestFalse(TEXT("Turn-in releases the on-foot restriction"),Run.Patrolling);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestOutdoorPortalsTest,"ACE.Plugins.AutoQuest.OutdoorPortals",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestOutdoorPortalsTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    FACEPosition Player;Player.CellId=0x1fb6003c;Player.Location={186,90,25};
    FACEPosition Goal;Goal.CellId=0x20b60004;Goal.Location={12,90,25};
    FOutdoorPortals Portals;
    TMap<int32,FACEWorldObject> World;
    Portals.Refresh(Player,World,nullptr);
    const auto End=Portals.Local(Goal);
    for(const auto Phase:{EPhase::Meet,EPhase::Hunt,EPhase::Return})
    {
        FRun Walk;
        Walk.Phase=Phase;Walk.ApproachPlanned=true;
        Walk.Portals.Refresh(Player,World,nullptr);
        Walk.Walk=Map(0x20b6,12,90);
        Walk.SearchPosition=Map(0x1fb6,186,90);
        Walk.Plan.Add({*Walk.Walk,TEXT("Destination"),TEXT("Walk"),{}});
        if(Phase==EPhase::Hunt)Walk.Plan[0].TravelExit=Map(0x2222,40,90);
        Walk.Gallery.Add({End.X,End.Y,End.Z});
        auto Move=Point(*Walk.Walk,25.);
        Move->SetStringField(TEXT("action"),TEXT("move"));
        bool Blocked=false;
        for(int I=0;I<=10;++I)Blocked|=Walk.WaypointStalled(Move.Get(),1.+I*.25);
        TestTrue(TEXT("Detect a stalled approach without an active patrol"),Blocked);
        const double Now=FPlatformTime::Seconds();
        TestTrue(TEXT("Detour without losing quest stage"),Walk.RetryWalk(Player,Now)&&Walk.Phase==Phase&&
            !Walk.Walk&&Walk.Gallery.IsEmpty()&&!Walk.ApproachPlanned&&Walk.Plan.Num()==1);
        Walk.Portals.Refresh(Player,World,nullptr);
        TestTrue(TEXT("Avoid blocked heading across decisions"),Walk.Portals.Grid.Blocks(Player.Location,End));
        TestFalse(TEXT("Permit backing away"),Walk.Portals.Grid.Blocks(Player.Location,Player.Location-FVector(3,0,0)));
        Walk.Walk=Walk.Plan[0].Coordinates;Walk.Sent=Now;
        TestFalse(TEXT("No rerouting an issued hand-in"),Walk.RetryWalk(Player,Now));
        Walk.Portals.Refresh(Goal,World,nullptr);
        TestTrue(TEXT("Do not reuse stale coordinates after a block change"),Walk.Portals.Grid.Obstacles.IsEmpty());
    }
    {
        FACEPosition Stair;Stair.CellId=0xc1740105;Stair.Location={106.573,129.026,14.657};
        FRun Run;
        Run.Plan.Add({Map(0xc174,90.7,129.),TEXT("Cellar"),TEXT("Portal"),Map(0x13b,60,-80)});
        auto Retry=[&]()
        {
            Run.Walk=Map(0xc174,105.6,129.);Run.ApproachPlanned=true;
            Run.Gallery.Add({Run.Walk->X,Run.Walk->Y,14.});
            return Run.RetryWalk(Stair,100.);
        };
        TestTrue(TEXT("Resample the interior without retiring the portal"),Retry()&&Run.Plan.Num()==1&&Run.Gallery.IsEmpty()&&Run.Avoid.IsEmpty());
        TestTrue(TEXT("Bound retries at one obstruction"),Retry()&&!Retry());
        Stair.Location.X-=6.;
        TestTrue(TEXT("New position recovers independently"),Retry());
        Run.JumpAt=99.;
        TestFalse(TEXT("Do not replan during a jump"),Retry());
    }
    {
        FACEPosition Ramp;Ramp.CellId=0x013b0218;Ramp.Location={30.,-37.785,-27.687};
        FRun Walk;
        Walk.NetworkCell=Ramp.CellId;
        Walk.Gallery.Add({30.,-36.5,-30.});
        Walk.Walk=Map(0x013b,30.,-36.5);
        Walk.SearchPosition=Map(0x013b,30.,-37.785);
        Walk.Plan.Add({*Walk.Walk,TEXT("Lever"),TEXT("Collection"),{}});
        auto Move=Point(*Walk.Walk,-30.);
        Move->SetStringField(TEXT("action"),TEXT("move"));
        bool Stalled=false;
        for(int I=0;I<=10;++I)Stalled|=Walk.WaypointStalled(Move.Get(),1.+I*.25);
        TestTrue(TEXT("Detect a blocked descent inside a dungeon"),Stalled);
        TestTrue(TEXT("Rebuild a dungeon route from the current floor"),Walk.RetryWalk(Ramp,4.)&&
            !Walk.Walk&&Walk.Plan.IsEmpty()&&Walk.Gallery.IsEmpty());
        TestFalse(TEXT("A compressed walking slope stays a walk"),
            ACEDungeonPath::JumpEdge(Ramp.CellId,{30,-40,-27.75},{27,-40,-30}));
        // A short broken stair is still a jump. Retrying on the lip must
        // use the same definition as the planner and the movement action.
        FACEPosition Lip;Lip.CellId=0x644a02c9;Lip.Location={38,-60.5,-15.169};
        FRun Drop;Drop.NetworkCell=Lip.CellId;
        Drop.Gallery={Lip.Location,{39.5,-60.5,-18}};
        Drop.Landing=Drop.Gallery[1];Drop.JumpAt=10.;
        Drop.Plan.Add({Map(0x644a,35.6,-38.76),TEXT("Lever"),TEXT("Collection"),{}});
        TestTrue(TEXT("Replan a short drop caught on the takeoff lip"),
            Drop.RecoverLanding(Lip,12.)&&Drop.Gallery.IsEmpty()&&!Drop.JumpAt);
    }
    TestFalse(TEXT("No obstacle before the portal arrives"),Portals.Grid.Blocks(Player.Location,End));
    {
        FRun Gap;
        Gap.NetworkCell=0x01c601c3;
        Gap.Gallery={{80.,-10.,0.},{87.,-10.,0.}};
        Gap.Landing=Gap.Gallery[1];Gap.JumpAt=10.;
        Gap.Plan.Add({Map(0x01c6,22.,-53.),TEXT("Broken bow"),TEXT("Collection"),{}});
        FACEPosition At;At.CellId=0x01c601cf;At.Location={90.596,-9.668,-6.};
        TestFalse(TEXT("Reject a lower floor under the gap"),Gap.RecoverLanding(At,12.));
        At.Location={83.,-10.,0.};
        TestFalse(TEXT("Never assume a short jump crossed the gap"),Gap.RecoverLanding(At,12.));
        At.Location={90.596,-9.668,.005};
        TestTrue(TEXT("Resample the actual far landing before moving"),Gap.RecoverLanding(At,12.)&&
            Gap.Gallery.IsEmpty()&&Gap.Plan.IsEmpty()&&Gap.RetryPath>12.);
    }
    FACEWorldObject Portal;
    Portal.Guid=221;Portal.WeenieClassId=500;Portal.ItemType=ACEItemType::Portal;
    Portal.bHasPosition=true;Portal.Position=Goal;Portal.Position.Location.X=1;
    Portal.ItemUseable=1;
    World.Add(Portal.Guid,Portal);
    Portals.Refresh(Player,World,nullptr);
    TestTrue(TEXT("Portal in next block stops an already planned segment"),Portals.Grid.Blocks(Player.Location,End));
    TestFalse(TEXT("Different floor"),Portals.Grid.Blocks(Player.Location+FVector(0,0,12),End+FVector(0,0,12)));
    TestFalse(TEXT("Enough room alongside"),Portals.Grid.Blocks(Player.Location+FVector(0,6,0),End+FVector(0,6,0)));
    TestTrue(TEXT("Approaching through the margin"),Portals.Grid.Blocks({191,90,25},End));
    TestFalse(TEXT("Can leave the margin"),Portals.Grid.Blocks({191,90,25},Player.Location));
    TestTrue(TEXT("Entry on a slope"),Portals.Grid.Blocks({186,90,19},{200,90,31}));
    Portals.Grid.Destination=221;
    TestFalse(TEXT("Intentional entry allowed"),Portals.Grid.Blocks(Player.Location,End));
    Portal.Guid=222;Portal.Position.Location.X=7;
    Portal.ItemType=0;Portal.ObjectDescriptionFlags=ACEObjectDescFlag::Portal;
    World.Add(Portal.Guid,Portal);
    Portals.Refresh(Player,World,nullptr);
    TestEqual(TEXT("Permission does not leak to another decision"),Portals.Grid.Destination,0);
    Portals.Grid.Destination=221;
    TestTrue(TEXT("Another instance of the same portal still blocks"),Portals.Grid.Blocks(Player.Location,End));
    TSharedPtr<FJsonObject> Intent=MakeShared<FJsonObject>();
    Intent->SetStringField(TEXT("action"),TEXT("open_corpse"));
    TestTrue(TEXT("No terrain data cannot authorize unsafe pickup"),Portals.Redirect(Player,Goal,nullptr,1.,Intent));
    TestFalse(TEXT("Wait instead of starting an approach"),Intent->HasField(TEXT("action")));
    FRareLoot Rares;
    FACEWorldObject Monster;Monster.Guid=301;Monster.bHasPosition=true;Monster.Position=Goal;
    World.Add(Monster.Guid,Monster);
    for(int32 Mode:{4,2})
    {
        Intent=MakeShared<FJsonObject>();
        Intent->SetStringField(TEXT("action"),TEXT("attack"));
        Intent->SetNumberField(TEXT("mode"),Mode);
        Intent->SetNumberField(TEXT("target"),Monster.Guid);
        Portals.Steer(Player,World,nullptr,2.,0,Rares,Intent);
        TestEqual(TEXT("Only a melee approach risks crossing the portal"),Intent->HasField(TEXT("action")),Mode==4);
    }
    World.Remove(222);Portals.Refresh(Player,World,nullptr);
    Portals.Grid.Destination=221;
    Intent=Point(Map(0x20b6,12,90),25);
    Intent->SetStringField(TEXT("action"),TEXT("move"));
    Intent->SetNumberField(TEXT("target"),Monster.Guid);
    Portals.Steer(Player,World,nullptr,3.,0,Rares,Intent);
    TestFalse(TEXT("Pursuit cannot use a travel exemption"),Intent->HasField(TEXT("action")));
    World[221].ParentGuid=4;
    Portals.Refresh(Player,World,nullptr);
    TestTrue(TEXT("Detached from the world or despawned"),Portals.Grid.Obstacles.IsEmpty());
    World[221].ParentGuid=0;Player.CellId=0x1fb60100;
    Portals.Refresh(Player,World,nullptr);
    TestTrue(TEXT("Dungeon steering left alone"),Portals.Grid.Obstacles.IsEmpty());
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestTravelTest,"ACE.Plugins.AutoQuest.Travel",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestTravelTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    const auto Caul=Map(0x0909,37.116,83.788),Town=Map(7,70,-80),Hub=Map(0x8a02,58.6391,-89.9231);
    const auto Goal=Map(0x27ec,48,140);
    FRun Run;
    const TArray<FTravel> ChoicesHere={
        {ETravel::Summon,43020,42,TEXT("Town Network Portal Gem"),Town,0x70145,42852,102.},
        {ETravel::Direct,49563,43,TEXT("Facility Hub Portal Gem"),Hub,0x8a020212,0,60.},
        {ETravel::Spell,48,0,TEXT("Primary Portal Recall"),Goal,0,0,54.}
    };
    auto Path=Plan(Caul,Goal,Run,275,ChoicesHere);
    TestTrue(TEXT("Direct spell wins"),Path.Num()==2&&Run.Travel.Key==48);
    {
        FACEAutoQuestState Known;
        Known.Server=TEXT("TestShard");
        Known.Player=42;
        const auto Root=FPaths::ProjectSavedDir()/TEXT("Automation")/FGuid::NewGuid().ToString();
        Known.LoadPortalLinks(Root);
        const auto TownRecall=Map(7,60,-70);
        Known.Links.Add(48,TownRecall);
        Known.Links.Add(2645,Goal);
        Known.SavePortalLinks();
        FACEAutoQuestState Login;
        Login.Server=Known.Server;Login.Player=Known.Player;
        Login.LoadPortalLinks(Root);
        TestTrue(TEXT("Town Network tie survives login but the last-used portal does not"),
            Login.Links.Num()==1&&Login.Links.FindRef(48).Equals(TownRecall,1.e-7));
        auto Travel=ChoicesHere;
        Travel[2].Exit=Login.Links.FindRef(48);
        Plan(Caul,Goal,Run,275,Travel);
        TestEqual(TEXT("Recall to Town Network before using an equivalent gem"),Run.Travel.Key,48);
        FRun Dryreach;
        Dryreach.Access.Add(TEXT("fachubdryreachportal_flag"));
        Dryreach.Tried.Add(49563);
        Plan(Map(0xdb77,81.108,105.369),FVector2D(73.711,-8.977),Dryreach,275,Travel);
        TestEqual(TEXT("Return from the Dryreach tower via the remembered primary tie"),Dryreach.Travel.Key,48);
        Dryreach.Tried.Add(48);
        Plan(Map(0xdb77,81.108,105.369),FVector2D(73.711,-8.977),Dryreach,275,Travel);
        TestEqual(TEXT("A failed recall still permits a Town Network gem"),Dryreach.Travel.Key,43020);
        FACEAutoQuestState Other;
        Other.Server=Known.Server;Other.Player=43;
        Other.LoadPortalLinks(Root);
        TestTrue(TEXT("No transfer across characters"),Other.Links.IsEmpty());
        Other={};Other.Server=TEXT("AnotherShard");Other.Player=Known.Player;
        Other.LoadPortalLinks(Root);
        TestTrue(TEXT("No transfer across servers"),Other.Links.IsEmpty());
        Login.ObserveLinkCast(47,1,100.);
        FACEAutoQuestState Retied;
        Retied.Server=Known.Server;Retied.Player=Known.Player;
        Retied.LoadPortalLinks(Root);
        TestTrue(TEXT("A new tie invalidates the old landing"),Retied.Links.IsEmpty());
        IFileManager::Get().Delete(*Known.LinkFile);
        IFileManager::Get().DeleteDirectory(*(Root/TEXT("AutoQuest")));
        IFileManager::Get().DeleteDirectory(*Root);
    }
    Run.Tried.Add(48);
    Path=Plan(Caul,Goal,Run,275,ChoicesHere);
    TestTrue(TEXT("Network gem reaches Silyun"),Path.Num()==3&&Run.Travel.Key==43020&&Path[1].Name==TEXT("Portal to Silyun"));
    Path=Plan(Goal+FVector2D(.03,0),Goal,Run,275,ChoicesHere);
    TestTrue(TEXT("Walk when closer"),Path.Num()==1&&Run.Travel.Kind==ETravel::None);
    const auto Blackmire=Map(0xbb64,76.086,49.2145);
    Plan(Hub,Blackmire,Run,275);
    TestTrue(TEXT("No use of a restricted exit without the flag"),Run.PortalWCID!=42151);
    Run.Access.Add(TEXT("fachubblackmireportal_flag"));
    Plan(Hub,Blackmire,Run,275);
    TestTrue(TEXT("Verified access opens the exit"),Run.PortalWCID==42151&&Run.PortalCell==0x8a020196);
    Plan(Hub,Blackmire,Run,44);
    TestTrue(TEXT("Access cannot bypass level requirements"),Run.PortalWCID!=42151);
    Run.NetworkCell=int32(0x8a020212u);Run.Walk=Map(0x8a02,60,-80);
    FJsonObject Profile;Configure(Catalog()[0],Run,Profile,0,true);
    const auto Row=Profile.GetArrayField(TEXT("route"))[0]->AsObject();
    TestEqual(TEXT("Preserve the hub landblock in Lua"),Row->GetNumberField(TEXT("cell")),double(0x8a020212u));
    TestTrue(TEXT("Facility Hub uses its own local axes"),FMath::IsNearlyEqual(Row->GetNumberField(TEXT("x")),60.)&&
        FMath::IsNearlyEqual(Row->GetNumberField(TEXT("y")),-80.));
    FString Directory=TEXT("C:/Turbine/Asheron's Call");
    FParse::Value(FCommandLine::Get(),TEXT("RetailDatDir="),Directory);
    if(!FPaths::FileExists(Directory/TEXT("client_cell_1.dat")))return true;
    auto* Dat=NewObject<UACEDatSubsystem>(NewObject<UGameInstance>());
    if(!TestTrue(TEXT("Read retail hub geometry"),Dat->LoadDatDirectory(Directory)))return false;
    for(const auto& Q:Catalog())if(Q.ContractId)
    {
        const auto* Info=Dat->GetContractInfo(Q.ContractId);
        if(!TestNotNull(*Q.Name,Info))continue;
        TestTrue(*Q.Name,!Info->Name.IsEmpty()&&Q.DisplayName().StartsWith(Info->Name.TrimStartAndEnd()));
        if(Q.Required&&!Q.Counter.IsEmpty())TestTrue(*Q.Name,Q.Flag.Equals(Info->QuestFlagRepeatTime,ESearchCase::IgnoreCase));
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("AutoQuestAudit")))
    {
        FString Rows;
        for(uint32 Id=1;Id<1024;++Id)
            if(const auto* Info=Dat->GetContractInfo(Id))
                Rows+=FString::Printf(TEXT("%u\t%s\t%s\t%s\t%s\t%08X\t%08X\n"),Id,*Info->Name,*Info->NameNPCStart,
                    *Info->NameNPCEnd,*Info->QuestFlagRepeatTime,Info->CellNPCStart,Info->CellQuestArea);
        TestTrue(TEXT("Save retail contract names"),FFileHelper::SaveStringToFile(Rows,
            *(FPaths::ProjectSavedDir()/TEXT("AutoQuestContracts.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    }
    TArray<FVector> Points;
    for(const FVector From:{FVector(70,-80,.006),FVector(65.22,-84.52,.006)})
    {
        if(!TestTrue(TEXT("Silyun from the gem drop and the blocked corner"),
            ACEDungeonPath::Find(Dat,0x70145,From,0x7012b,{53.6,-160},Points)))continue;
        FVector Prior=From;
        int Crossings=0;
        for(const auto P:Points)
        {
            AddInfo(TEXT("Silyun floor point ")+P.ToString());
            TestTrue(TEXT("Stay above the lower gallery"),FMath::Abs(P.Z)<.05);
            for(double Y:{-85.,-95.})if(Prior.Y>Y&&P.Y<=Y)
            {
                const double X=FMath::Lerp(Prior.X,P.X,(Y-Prior.Y)/(P.Y-Prior.Y));
                TestTrue(TEXT("Centered in the 3.4 metre gallery opening"),FMath::Abs(X-70.)<=.5);
                ++Crossings;
            }
            if(Prior.X>55.&&P.X<=55.)
            {
                const double Y=FMath::Lerp(Prior.Y,P.Y,(55.-Prior.X)/(P.X-Prior.X));
                TestTrue(TEXT("Approach through Silyun alcove door"),FMath::Abs(Y+160.)<=.5);
                ++Crossings;
            }
            Prior=P;
        }
        TestEqual(TEXT("Cross both archways and the alcove threshold"),Crossings,3);
    }
    TestFalse(TEXT("Never connect across landblocks"),ACEDungeonPath::Find(Dat,0x70145,{70,-80,0},0x8a020212,{60,-90},Points));
    TArray<FString> Lines;
    const auto Module=IPluginManager::Get().FindPlugin(TEXT("ACEClient"));
    const FString Root=Module->GetBaseDir()/TEXT("ClientMods/autoquest");
    FFileHelper::LoadFileToStringArray(Lines,*(Root/TEXT("data/portals.txt")));
    int TownCount=0;
    const double Started=FPlatformTime::Seconds();
    for(const auto& Line:Lines)
    {
        TArray<FString> Fields;Line.ParseIntoArray(Fields,TEXT("\t"));
        if(Fields.Num()!=9)continue;
        const uint32 Cell=uint32(FCString::Atoi64(*Fields[8]));
        if((Cell>>16)!=7)continue;
        const FVector2D At((FCString::Atod(*Fields[4])+101.95)*240.,(FCString::Atod(*Fields[5])+101.95)*240.-7*192.);
        if(!TestTrue(*Fields[1],ACEDungeonPath::Find(Dat,0x70145,{70,-80,0},Cell,At,Points)))continue;
        ++TownCount;
        FVector Last(70,-80,0);
        for(const auto& P:Points)
        {
            TestTrue(TEXT("Clear the central fountain"),FMath::PointDistToSegmentSquared(FVector(70,-70,0),Last,P)>4.);
            Last=P;
        }
    }
    TestEqual(TEXT("Town Network portal approaches"),TownCount,47);
    Lines.Reset();
    FFileHelper::LoadFileToStringArray(Lines,*(Root/TEXT("data/travel.txt")));
    int32 Count=0;
    for(const auto& Line:Lines)
    {
        TArray<FString> Fields;Line.ParseIntoArray(Fields,TEXT("\t"));
        if(Fields.Num()!=13||Fields[0]!=TEXT("exit"))continue;
        const uint32 Cell=uint32(FCString::Atoi64(*Fields[6]));
        if((Cell>>16)!=0x8a02)continue;
        const FVector2D At(FCString::Atod(*Fields[7]),FCString::Atod(*Fields[8]));
        FACEDatEnvCell Arrival;
        if(!Dat->LoadEnvCell(0x8a020212,Arrival))return false;
        if(TestTrue(*Fields[2],ACEDungeonPath::Find(Dat,0x8a020212,{58.6391,-89.9231,Arrival.Origin.Z},Cell,At,Points)))++Count;
    }
    TestEqual(TEXT("Facility Hub exits reachable on actual floors"),Count,38);
    FACEDatEnvCell Landing;
    if(!Dat->LoadEnvCell(0x8a020212,Landing))return false;
    int32 Wardens=0,Sites=0;
    {
        uint32 Cell=0x013b0333;
        FVector Here(60,-80,0);
        const int32 Quest=Catalog().IndexOfByPredicate([](auto& Q){return Q.NPC==42130;});
        FSequence Seq;Seq.Plan(Quest,1,{},0x8a020212);
        int Levers=0,Drops=0;
        for(const auto& Step:Seq.Steps)
        {
            const auto* Control=Step.Mechanism;
            if(!Control)continue;
            TArray<FVector> Route;
            if(!TestTrue(Control->Name,ACEDungeonPath::Find(Dat,Cell,Here,Control->Cell,Control->Point,Route,true)&&!Route.IsEmpty()))break;
            for(int J=1;J<Route.Num();++J)if(ACEDungeonPath::JumpEdge(Cell,Route[J-1],Route[J]))++Drops;
            Here=Route.Last();Cell=Control->Cell;
            TestTrue(TEXT("Reach mechanism on its own floor"),FVector::Distance(Here,FVector(Control->Point,Control->Floor))<2.5);
            if(!Control->KeyClass)++Levers;
        }
        TestEqual(TEXT("All Folthid levers"),Levers,3);
        TestTrue(TEXT("Cellar ledges use jump actions"),Drops>=2);
        for(uint32 Id:{5016u,5017u})
        {
            const auto* Site=CollectionSite(Id);
            TArray<FVector> Route;
            TestTrue(TEXT("Final drop after south lever"),ACEDungeonPath::Find(Dat,Cell,Here,Site->Cell,FVector2D(Site->Point),Route,true)&&
                !Route.IsEmpty()&&FVector::Distance(Route.Last(),Site->Point)<2.5);
        }
    }
    for(const auto& Q:Catalog())
    {
        if(Q.HubCell)
        {
            const FVector2D Local=(Q.Meeting-Map(0x8a02,0,0))*240.;
            if(TestTrue(*Q.Name,ACEDungeonPath::Find(Dat,0x8a020212,{58.6391,-89.9231,Landing.Origin.Z},Q.HubCell,Local,Points)))++Wardens;
        }
    }
    TestEqual(TEXT("All Warden approaches"),Wardens,22);
    // Keep the actual DAT paths available for comparison against ACE
    // landblock_instance and door lock tables without using a character.
    const bool AuditPaths=FParse::Param(FCommandLine::Get(),TEXT("AutoQuestAudit"));
    FString Paths;
    auto SavePath=[&](uint32 Block,uint32 From,uint32 To,FVector Start)
    {
        if(!AuditPaths)return;
        auto Record=[&](FVector P)
        {
            Paths+=FString::Printf(TEXT("%u\t%u\t%u\t%.4f\t%.4f\t%.4f\n"),Block,From,To,P.X,P.Y,P.Z);
        };
        Record(Start);
        for(const auto& P:Points)Record(P);
    };
    for(const auto& Site:CollectionSites())
    {
        if(!Site.Portal)continue;
        const auto Label=FString::Printf(TEXT("%s - %u"),Site.Entrance,Site.Item);
        TestTrue(*Label,Site.Contains(Site.EntryCell)&&!Site.Contains(0x8a020212));
        if(TestTrue(*Label,ACEDungeonPath::Find(Dat,Site.EntryCell,Site.Arrival,Site.Cell,FVector2D(Site.Point),Points,true)))
        {
            ++Sites;
            SavePath(Site.EntryCell>>16,0,Site.Item,Site.Arrival);
        }
        if(!Site.Circuit.IsEmpty())for(int32 Leg=0;Leg<=Site.Circuit.Num();++Leg)
        {
            const auto From=Site.Stop(Leg),To=Site.Stop(Leg+1);
            TestTrue(*FString::Printf(TEXT("%s patrol %d"),*Label,Leg),
                ACEDungeonPath::Find(Dat,From.Cell,From.Point,To.Cell,FVector2D(To.Point),Points,true));
        }
    }
    auto Chain=[&](std::initializer_list<uint32> Items)
    {
        const FCollectionSite* Previous=nullptr;
        for(const uint32 Item:Items)
        {
            const auto* Next=CollectionSite(Item);
            if(!TestNotNull(TEXT("Acquisition stage mapped"),Next))return;
            if(Previous&&TestTrue(*FString::Printf(TEXT("Collection route %u to %u"),Previous->Item,Item),
                    ACEDungeonPath::Find(Dat,Previous->Cell,Previous->Point,Next->Cell,FVector2D(Next->Point),Points,true)))
                SavePath(Previous->Cell>>16,Previous->Item,Item,Previous->Point);
            Previous=Next;
        }
    };
    Chain({28120,28103});
    Chain({28121,28122,28102});
    Chain({28123,28124,28125,28126,28100});
    Chain({28127,28128,28129});
    Chain({30496,30497,30498,30494,30495,5186,30493,5190});
    Chain({30488,30489,30487,30486});
    Chain({70025,31368,70026,70027,70028});
    Chain({1265,1267,1266,1268,1264,38046});
    Chain({1267,38047});
    Chain({4793,4797});
    Chain({1532,1538,1537,7886});
    const FGateStep* Shaft=Algo::FindBy(LinkedControls(),1880809583u,&FGateStep::GateId);
    if(TestNotNull(TEXT("Colier mine shaft lever"),Shaft))
    {
        TestEqual(TEXT("Linked lever"),Shaft->SwitchId,1880809578u);
        TestTrue(TEXT("Return from the closed shaft to the switch"),
            ACEDungeonPath::Find(Dat,28181353,{140,-90,0},Shaft->Cell,Shaft->Point,Points));
    }
    const int32 Colier=Catalog().IndexOfByPredicate([](const auto& Entry){return Entry.NPC==42125;});
    if(!TestTrue(TEXT("Colier Warden"),Catalog().IsValidIndex(Colier)))return false;
    FSequence Keys;
    Keys.Plan(Colier,0,{},0x8a020212);
    if(TestEqual(TEXT("Two exterior keys, both Curator drops and the chest key"),Keys.Steps.Num(),5))
    {
        TestEqual(TEXT("Mine door"),Keys.Steps[0].Output,DoorKey(7885));
        TestEqual(TEXT("Cell door"),Keys.Steps[1].Output,DoorKey(1525));
        TestEqual(TEXT("Deep door"),Keys.Steps[2].Output,DoorKey(1526));
    }
    Chain({1248,1249,1250,42121});
    // Resume from a single key, even if the previous ones are gone.
    const int32 Glenden=Catalog().IndexOfByPredicate([](const auto& Quest){return Quest.NPC==42132;});
    if(!TestTrue(TEXT("Glenden Wood Warden"),Catalog().IsValidIndex(Glenden)))return false;
    for(int32 Acquired=0;Acquired<=3;++Acquired)
    {
        TMap<uint32,int32> Held{{1247,1}}; // The ogre's chest key is also called Key.
        if(Acquired)Held.Add(1247+Acquired,1);
        FSequence Resume;
        Resume.Plan(Glenden,0,Held,0x1e3033d);
        TestEqual(TEXT("Hunt only the remaining key holders"),Resume.Steps.Num(),3-Acquired);
        for(int32 K=0;K<Resume.Steps.Num();++K)
            TestEqual(TEXT("Key order"),Resume.Steps[K].Output,uint32(1248+Acquired+K));
        const auto* GlendenSite=CollectionSite(Acquired==3?42121:1248+Acquired);
        if(!TestNotNull(TEXT("Glenden destination"),GlendenSite))return false;
        TestTrue(TEXT("Reach next room directly from entrance"),ACEDungeonPath::Find(Dat,GlendenSite->EntryCell,
            GlendenSite->Arrival,GlendenSite->Cell,FVector2D(GlendenSite->Point),Points,true));
        FVector Last=GlendenSite->Arrival;
        for(const auto& Next:Points)
        {
            TestTrue(TEXT("No master-key shortcut"),FMath::PointDistToSegmentSquared(FVector(134.75,-20,0),Last,Next)>=3.&&
                FMath::PointDistToSegmentSquared(FVector(44.75,-110,-30),Last,Next)>=3.);
            Last=Next;
        }
    }
    Chain({11738,11835,11813});
    Chain({11738,11838,11833});
    Chain({11835,11833});
    Chain({11838,11813});
    if(AuditPaths)TestTrue(TEXT("Export collection paths"),FFileHelper::SaveStringToFile(Paths,
        *(FPaths::ProjectSavedDir()/TEXT("AutoQuestPaths.tsv")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    for(uint32 Block:{0x1f4u,0x112u,0x2a6u,0x2a7u,0x2a8u})for(uint32 Item:{9043u,9044u,9045u})
    {
        const auto& Site=*CollectionSite(Item);
        const uint32 Origin=Block<<16;
        const uint32 Boss=Origin|uint16(Site.Cell);
        const uint32 Exit=Origin|(Item==9044?0x10e:(Item==9045?0x145:0x17b));
        const FVector2D XY=Item==9044?FVector2D(40,-170):(Item==9045?FVector2D(180,-40):FVector2D(320,-170));
        TestTrue(*FString::Printf(TEXT("Trial %x to crystal %u"),Block,Item),
            ACEDungeonPath::Find(Dat,Origin|0x2d2,Site.Arrival,Boss,FVector2D(Site.Point),Points,true));
        TestTrue(*FString::Printf(TEXT("Trial %x from crystal %u"),Block,Item),
            ACEDungeonPath::Find(Dat,Boss,Site.Point,Exit,XY,Points,true));
    }
    Dat->GetOrBuildLandblockMesh(0xbc110000);
    const auto& Slip=*CollectionSite(9063);
    if(TestTrue(TEXT("Lyceum arrival to Slip of Paper"),ACEDungeonPath::Approach(Dat,0xbc110014,
        {49,73,240},FVector2D(Slip.Point),Slip.Point.Z,Points)&&!Points.IsEmpty()))
    {
        const auto Upstairs=Points.Last();
        TestTrue(TEXT("Return downstairs to Eaushi"),ACEDungeonPath::Approach(Dat,Slip.Cell,Upstairs,{68.9851,80.1956},240.,Points));
    }
    Dat->GetOrBuildLandblockMesh(0x177b0000);
    TestTrue(TEXT("Humming Crystal arrival"),ACEDungeonPath::Approach(Dat,0x177b0040,{180,187,560},{180,179.749},560.,Points));
    TestTrue(TEXT("Humming Crystal to Exit Portal"),ACEDungeonPath::Approach(Dat,0x177b0040,{180,182,560},{189.244,170.735},560.,Points));
    auto CheckApproach=[&](uint32 Id,uint32 Cell,FVector Point)
    {
        const auto* Ground=Dat->GetOrBuildLandblockMesh(Cell&0xffff0000);
        bool Found=false;
        for(double Radius:{40.,24.,60.})for(int Side:{1,-1})for(bool East:{true,false})
        {
            const FVector2D From=FVector2D(Point)+(East?FVector2D(Radius*Side,0):FVector2D(0,Radius*Side));
            float Z=0;
            if(!Found&&Ground&&FACELandblockMeshBuilder::SampleHeightAc(*Ground,From.X,From.Y,Z))
                Found=ACEDungeonPath::Approach(Dat,(Cell&0xffff0000)|1,FVector(From,Z),FVector2D(Point),Point.Z,Points,false,nullptr,{},Cell);
        }
        TestTrue(*FString::Printf(TEXT("Building approach %u"),Id),Found);
    };
    CheckApproach(4923,0xe33e0100,{122,64.672,172.805});
    CheckApproach(2066,0xd9540000,{76.9695,118.695,20.005});
    CheckApproach(2068,0xa9b30000,{5.44567,29.4682,94.005});
    CheckApproach(28096,0xb9610000,{48.5137,22.3314,5.905});
    CheckApproach(28073,0xb95f000a,{35.9705,38.66,7.32125});
    CheckApproach(31365,0x88bf0036,{160.286,131.702,90.005});
    for(const uint32 Id:{1439u,1531u,1533u,22134u,22135u,22136u,6879u,6880u,2193u})
    {
        const auto& Object=*CollectionSite(Id);
        CheckApproach(Id,Object.Cell,Object.Point);
    }
    CheckApproach(3926,0x11340000,{66.2035,80.434,42.005});
    CheckApproach(8403,0x8588010f,{39.194,139.596,85.205});
    CheckApproach(28094,0xb470014f,{124.32,90.0065,42.005});
    CheckApproach(28265,0xba610100,{75.8117,131.897,-.44});
    CheckApproach(33985,0x12450100,{92.8098,173.87,-5.263});
    CheckApproach(3918,0x90580120,{111.103,139.002,5.205});
    CheckApproach(3924,0xda3b010f,{104.606,88.639,6.805});
    CheckApproach(5127,0xe23b0100,{155.956,139.378,76.805});
    CheckApproach(5195,0xda550177,{134.126,111.581,20.005});
    CheckApproach(5693,0xba9f0104,{42.4784,180.007,56.005});
    CheckApproach(5695,0x7f900112,{100.788,153.96,147.205});
    CheckApproach(6409,0xdd340100,{153.964,102.008,134.879});
    CheckApproach(6415,0xba600100,{130.736,175.073,-0.266});
    CheckApproach(6770,0xad7d011e,{34.0856,89.6832,55.205});
    CheckApproach(7240,0xbc9f011c,{150.264,14.286,35.005});
    CheckApproach(8403,0x8588010f,{39.194,139.596,85.205});
    CheckApproach(8654,0xbdd2010d,{156.552,69.0686,186.005});
    CheckApproach(9226,0x856e010f,{159.03,153.85,9.705});
    CheckApproach(9227,0x856e010f,{158.985,157.607,9.705});
    CheckApproach(12127,0xc07f0102,{31.1085,150.694,47.205});
    CheckApproach(12204,0x8588010f,{39.8493,136.848,85.205});
    CheckApproach(15774,0xdc3a0100,{83.4148,187.428,6.805});
    CheckApproach(15776,0x69d50101,{180.212,188.688,197.205});
    CheckApproach(23336,0xaab50100,{2.4279,33.2866,29.4978});
    CheckApproach(29229,0x132c0102,{39.6756,160.974,9.205});
    CheckApproach(30479,0xa9b40169,{108.557,45.203,94.005});
    CheckApproach(31374,0x89bd0100,{15.5763,116.117,118.737});
    CheckApproach(32714,0x4198011d,{152.124,81.9055,140.07});
    CheckApproach(32842,0x25810149,{163.924,68.9318,220.005});
    CheckApproach(33966,0x64d50107,{84.8583,111.03,78.005});
    CheckApproach(33968,0xda3b0116,{110.636,77.923,6.805});
    CheckApproach(4794,0xc8880102,{41.499,180.1,34.005});
    CheckApproach(4795,0xc88c014a,{16.6925,147.142,22.005});
    CheckApproach(4796,0xcc8c010a,{40.6375,36.9174,29.005});
    CheckApproach(5120,0xe542010d,{106.551,18.515,56.805});
    CheckApproach(5121,0xe53e0103,{83.112,5.9495,120.005});
    CheckApproach(5152,0x90580130,{54.5396,54.4963,0.005});
    CheckApproach(5154,0x905c0100,{84.8786,61.4641,27.705});
    CheckApproach(5177,0x80640100,{152.281,158.103,27.705});
    CheckApproach(5179,0x7d64013e,{85.6987,66.45,12.005});
    CheckApproach(5180,0x7d680103,{130.769,33.2556,9.705});
    CheckApproach(22818,0xa9ac0105,{37.0194,14.6406,78.005});
    CheckApproach(38045,0xda550192,{81.415,63.2578,20.045});
    CheckApproach(16892,0x7f90011e,{106.917,163.318,147.205});
    CheckApproach(19354,0x934b0102,{35.0927,84.9939,16.005});
    CheckApproach(19715,0x11340149,{103.085,86.0657,36.805});
    CheckApproach(19716,0x49b6012c,{40.6881,143.202,234.805});
    CheckApproach(19717,0x7d640150,{59.9385,97.8042,6.805});
    CheckApproach(19718,0x80900138,{28.4348,127.176,118.805});
    CheckApproach(5197,0xd8530100,{79.454,186.352,36.41});
    CheckApproach(5366,0x7d64013e,{89.9014,62.067,12.005});
    CheckApproach(33935,0xb0ab010c,{112.602,80.3107,61.005});
    CheckApproach(33936,0xb0ab010c,{108.022,86.3692,61.005});
    CheckApproach(33937,0xb0ab0104,{118.563,84.5189,58.005});
    CheckApproach(33938,0xb0ab0108,{116.858,76.3493,54.955});
    CheckApproach(33939,0xb0ab0100,{108.646,87.2406,58.005});
    {
        const auto* Ground=Dat->GetOrBuildLandblockMesh(0x482f0000);
        float Height=0;
        if(!Ground||!FACELandblockMeshBuilder::SampleHeightAc(*Ground,60,70,Height))return false;
        const FVector CryptStart(60,70,Height);
        const FVector Rat(43.6656,69.3605,-20.788);
        const FVector Chest(36,70,-10.4);
        TestTrue(TEXT("Walk to the crypt from Kousu Temo"),ACEDungeonPath::Approach(Dat,0x482f001a,
            {94.1891,26.8929,4.005},FVector2D(Chest),Chest.Z,Points,false,nullptr,{},0x482f0111)&&!Points.IsEmpty());
        TestTrue(TEXT("Reach chest landing from surface"),ACEDungeonPath::Approach(Dat,0x482f0013,CryptStart,
            FVector2D(Chest),Chest.Z,Points,false,nullptr,{},0x482f0111)&&!Points.IsEmpty());
        const auto CryptLanding=Points.IsEmpty()?Chest:Points.Last();
        TestTrue(TEXT("Downstairs to the key carrier"),ACEDungeonPath::Approach(Dat,0x482f0111,CryptLanding,
            FVector2D(Rat),Rat.Z,Points,false,nullptr,{},0x482f011f));
        TestTrue(TEXT("Blight Rat to chest"),ACEDungeonPath::Approach(Dat,0x482f011f,Rat,
            FVector2D(Chest),Chest.Z,Points,false,nullptr,{},0x482f0111)&&!Points.IsEmpty());
        const auto Departure=Points.IsEmpty()?Chest:Points.Last();
        TestTrue(TEXT("Exit crypt and reach Kousu Temo"),ACEDungeonPath::Approach(Dat,0x482f0111,Departure,
            {94.1891,26.8929},4.005,Points,false,nullptr,{},0x482f001a)&&!Points.IsEmpty());
    }
    CheckApproach(37605,0x482f0111,{36,70,-10.4});
    CheckApproach(37600,0x11340111,{137.373,82.534,42.005});
    TestEqual(TEXT("Dungeon collections"),Sites,157);
    for(const auto& B:Palenqual::Boons())
    {
        const auto* Site=CollectionSite(B.Trade.Input);
        if(!TestNotNull(B.Name,Site))return false;
        TestTrue(*FString::Printf(TEXT("%s surface portal from Noble"),B.Name),
            Palenqual::Hive(Site->EntryCell)==&B&&ACEDungeonPath::Find(Dat,Site->Cell,Site->Point,
                B.Surface.Cell,FVector2D(B.Surface.Point),Points,true));
    }
    AddInfo(FString::Printf(TEXT("%d dungeon path searches in %.1f ms"),TownCount+Count+Wardens+Sites,(FPlatformTime::Seconds()-Started)*1000.));
    const auto* Tower=Catalog().FindByPredicate([](const FQuest& Q){return !Q.Gates.IsEmpty();});
    if(!TestNotNull(TEXT("Decrepit Tower puzzle"),Tower))return false;
    FVector Location(140,-50,.006);
    uint32 CellId=0x644a03ab;
    const uint32 ExpectedGates[]={0x66,0x116,0x61,0x69,0x5a,0x5e,0x6c,0x56,0x1a,0x1e,0xf,0x11,0xb,0xa,0,0x33,0x40,0x41};
    TestEqual(TEXT("All four puzzle areas"),Tower->Gates.Num(),18);
    int Gate=0;
    for(const auto& Step:Tower->Gates)
    {
        if(Gate>=18)break;
        TestEqual(Step.Name,Step.GateId,0x7644a000u+ExpectedGates[Gate++]);
        TMap<int32,FACEWorldObject> World;
        auto& Door=World.Add(Step.GateId);
        Door.WeenieClassId=Step.GateClass;
        Door.Position.CellId=Step.Cell;
        Door.ObjectDescriptionFlags=ACEObjectDescFlag::Door;
        TestTrue(TEXT("Receipt alone never advances a lever"),GateState(Step,World)==EGateState::Closed);
        Door.PhysicsState=ACEPhysicsState::Ethereal;
        TestTrue(TEXT("Await the linked opening"),GateState(Step,World)==EGateState::Open);
        ++Door.WeenieClassId;
        TestTrue(TEXT("Refuse a different instance type"),GateState(Step,World)==EGateState::Mismatch);
    }
    const int32 TowerIndex=int32(Tower-Catalog().GetData());
    FACEAutoQuestState Puzzle;
    Puzzle.Running=true;Puzzle.Run.Index=TowerIndex;Puzzle.Run.Phase=EPhase::Hunt;
    auto& Steps=Puzzle.Run.Sequence;
    Steps.Plan(TowerIndex,0,{},0);
    int32 Contacts=0,Switches=0,Collected=0,Jumps=0;
    TestNotNull(TEXT("Tower terrain"),Dat->GetOrBuildLandblockMesh(0x709d0000));
    TestTrue(TEXT("Approach the hollow tower from the stairs"),
        ACEDungeonPath::Approach(Dat,0x709d000c,{36,85,228},{38.5,36},253.2,Points,false,nullptr,{},0x709d000a));
    for(int32 I=1;I<Points.Num();++I)if(ACEDungeonPath::JumpEdge(0x709d000c,Points[I-1],Points[I]))++Jumps;
    TestTrue(TEXT("Roof requires a surveyed jump"),Jumps>0);
    Jumps=0;
    while(const auto* Step=Steps.Current())
    {
        const auto Site=ACEAutoQuest::Tower::Site(*Tower,*Step);
        if(Step->Kind==ETask::Gate)TestEqual(TEXT("Mechanism order"),int32(Step->Target),Switches++);
        if(Step->Kind==ETask::Collect)++Collected;
        if(Step->Contact)
        {
            TestTrue(TEXT("Dialogue order"),Step->Contact==&Tower->Contacts[Contacts++]);
            Steps.Pending=1;Puzzle.Run.Speaker=10;
            Puzzle.Observe(Step->Contact->Reply,TEXT("Other"),ACEChatMessageType::Tell,2);
            TestFalse(TEXT("Ignore unrelated speakers"),Steps.Confirmed);
            Puzzle.Observe(Step->Contact->Reply,Step->Contact->Name,ACEChatMessageType::Tell,3);
            TestTrue(TEXT("Wait for the actual NPC reply"),Steps.Confirmed&&!Puzzle.Run.Reward);
        }
        if(Site.Portal&&Step->Kind!=ETask::Approach)
        {
            const FString Leg=FString::Printf(TEXT("Tower step %d to %08X"),Steps.Cursor,Site.Cell);
            if(!TestTrue(*Leg,ACEDungeonPath::Find(Dat,CellId,Location,Site.Cell,FVector2D(Site.Point),Points,true)))return false;
            for(int32 I=1;I<Points.Num();++I)if(ACEDungeonPath::JumpEdge(CellId,Points[I-1],Points[I]))++Jumps;
            if(!Points.IsEmpty())Location=Points.Last();
            CellId=Site.Cell;
            TestTrue(*Leg,FVector2D::Distance(FVector2D(Location),FVector2D(Site.Point))<2.5&&FMath::Abs(Location.Z-Site.Point.Z)<1.5);
        }
        Steps.Advance();
    }
    TestEqual(TEXT("Doors and plate"),Switches,18);
    TestEqual(TEXT("Crest, journals and tassels"),Collected,6);
    TestEqual(TEXT("Introduction, key and four preliminary rewards"),Contacts,6);
    TestTrue(TEXT("Tower broken stair crossings"),Jumps>=4);
    Steps.Plan(TowerIndex,0,{{25972,1}},0x644a03ab);
    TestTrue(TEXT("Start with a key"),Steps.Current()&&Steps.Current()->Kind==ETask::Gate);
    Steps.Plan(TowerIndex,0,{{25980,1},{25979,1},{25960,1},{25958,1},{25959,1}},0);
    TestEqual(TEXT("No second trip with complete inventory"),Steps.Steps.Num(),4);
    if(!TestTrue(TEXT("Returns to Ufet"),Steps.Current()&&Steps.Current()->Target==11810))return false;
    Puzzle.Run.Phase=EPhase::Return;Puzzle.Run.Speaker=10;
    Puzzle.Observe(Tower->Reward,Tower->Contact,ACEChatMessageType::Tell,4);
    TestFalse(TEXT("No credit before hand-in"),Puzzle.Run.Reward);
    Puzzle.Run.Phase=EPhase::Confirm;Puzzle.Run.Sent=4;
    Puzzle.Observe(Tower->Reward,Tower->Contact,ACEChatMessageType::Tell,5);
    TestTrue(TEXT("Final journal response"),Puzzle.Run.Reward);
    if(!TestTrue(TEXT("Cliff terrain loaded"),Dat->GetOrBuildLandblockMesh(0x28ef0000)!=nullptr))return false;
    const FVector Corner(71.263,71.678,31.463);
    for(const auto Destination:{FVector2D(108,60),FVector2D(18,52)})
    {
        if(!TestTrue(TEXT("Escape the live mountain corner"),ACEDungeonPath::Approach(Dat,0x28ef0013,Corner,Destination,{},Points,true)&&!Points.IsEmpty()))continue;
        for(const auto& P:Points)AddInfo(TEXT("Mountain detour ")+P.ToString());
        TestTrue(TEXT("Route makes progress beyond the lip"),FVector2D::Distance(FVector2D(Points.Last()),Destination)<10.);
    }
    // Both endpoints of the live 26F0 oscillation must converge on the
    // same search area across multiple local path requests.
    for(uint32 X=0x25;X<=0x27;++X)for(uint32 Y=0xef;Y<=0xf1;++Y)
        if(!TestTrue(TEXT("Ice terrain loaded"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))!=nullptr))return false;
    for(FVector At:{FVector(93.702,152.022,21.544),FVector(45.830,151.998,4.374)})
    {
        const FVector2D IceGoal(72,72);
        for(int I=0;I<5&&FVector2D::Distance(FVector2D(At),IceGoal)>28.;++I)
        {
            const auto Aim=FVector2D(At)+(IceGoal-FVector2D(At)).GetClampedToMaxSize(72.);
            if(!TestTrue(TEXT("Walk the 26F0 ice pass"),ACEDungeonPath::Approach(Dat,0x26f0001f,At,Aim,{},Points,true,nullptr,IceGoal)&&!Points.IsEmpty()))break;
            At=Points.Last();
            AddInfo(TEXT("Ice traverse ")+At.ToString());
        }
        TestTrue(TEXT("Reach the search radius instead of reversing across the ice"),FVector2D::Distance(FVector2D(At),IceGoal)<=28.);
    }
    // Stave of Palenqual, south from 44.1N 76.7W. Introduce a contact
    // portal after the first route has been computed on the retail terrain.
    const auto* Field=Dat->GetOrBuildLandblockMesh(0x1fb60000);
    if(!TestNotNull(TEXT("Hea Temenua search terrain"),Field))return false;
    {
        auto OnField=[&](int32 Cell,float Y)
        {
            float Z=0;
            TestTrue(TEXT("Sample search elevation"),FACELandblockMeshBuilder::SampleHeightAc(*Field,108,Y,Z));
            FACEPosition At;At.CellId=Cell;At.Location={108,Y,Z};return At;
        };
        const auto Player=OnField(0x1fb60025,108),Target=OnField(0x1fb60023,68);
        FACEWorldObject Portal;Portal.Guid=1234;Portal.bHasPosition=true;Portal.ItemType=ACEItemType::Portal;
        Portal.Position=OnField(0x1fb60024,88);
        FOutdoorPortals Portals;
        const FVector2D To(Target.Location);
        TestTrue(TEXT("Original field route"),ACEDungeonPath::Approach(Dat,Player.CellId,Player.Location,To,{},Points,true));
        FACEWorldObject Corpse;Corpse.Guid=5678;Corpse.bHasPosition=true;Corpse.Position=Target;
        Corpse.ObjectDescriptionFlags=ACEObjectDescFlag::Corpse;
        TMap<int32,FACEWorldObject> World={{Portal.Guid,Portal},{Corpse.Guid,Corpse}};
        Portals.Refresh(Player,World,Dat);
        auto Clear=[&]()
        {
            FVector Last=Player.Location;
            for(const auto& P:Points)
            {
                if(Portals.Grid.Blocks(Last,P))return false;
                Last=P;
            }
            return true;
        };
        TestFalse(TEXT("New portal cuts the original path"),Clear());
        TestTrue(TEXT("Route still reaches the far side without crossing the portal"),
            ACEDungeonPath::Approach(Dat,Player.CellId,Player.Location,To,{},Points,true,nullptr,{},0,Portals.Grid)&&
            !Points.IsEmpty()&&FVector::Dist2D(Points.Last(),Target.Location)<2.&&Clear());
        TSharedPtr<FJsonObject> Intent=MakeShared<FJsonObject>();
        Intent->SetStringField(TEXT("action"),TEXT("open_corpse"));
        Intent->SetNumberField(TEXT("item"),Corpse.Guid);
        FRareLoot Rares;
        FACEPosition Walking=Player;
        for(int32 I=0;I<20;++I)
        {
            Portals.Refresh(Walking,World,Dat);
            Portals.Steer(Walking,World,Dat,1.+I*.25,0,Rares,Intent);
            if(!Portals.PendingCorpse)break;
            if(!TestTrue(TEXT("Direct corpse approach uses a safe bend"),
                Portals.Detour&&!Portals.Grid.Blocks(Walking.Location,*Portals.Detour)&&
                Intent->GetStringField(TEXT("action"))==TEXT("move")))break;
            Walking.Location=*Portals.Detour;
            Intent=MakeShared<FJsonObject>();
            Intent->SetBoolField(TEXT("continue_work"),true);
        }
        TestTrue(TEXT("Finish the deferred pickup once the way is clear"),
            !Portals.PendingCorpse&&Walking.Location!=Player.Location&&!Portals.Grid.Blocks(Walking.Location,Target.Location)&&
            Intent->GetStringField(TEXT("action"))==TEXT("open_corpse")&&Intent->GetNumberField(TEXT("item"))==Corpse.Guid);
        Portals.Grid.Destination=Portal.Guid;
        TestFalse(TEXT("Travel can walk into the selected portal"),Portals.Redirect(Player,Portal.Position,Dat,2.,Intent));
    }
    // Recorded stationary samples on opposite sides of the northern ridge.
    for(uint32 X=0x26;X<=0x28;++X)for(uint32 Y=0xf3;Y<=0xf6;++Y)
        if(!TestTrue(TEXT("Ridge terrain loaded"),Dat->GetOrBuildLandblockMesh((X<<24)|(Y<<16))!=nullptr))return false;
    // Live 27F4 lake crossing. An unwaded sample used to reject every goal.
    for(double Z:{.007,-.9,4.})
    {
        const bool Walk=ACEDungeonPath::Approach(Dat,0x27f40032,FVector(159.921,47.063,Z),
            FVector2D(96,47),{},Points,true)&&!Points.IsEmpty();
        TestEqual(TEXT("Accept surface and wading heights only"),Walk,Z<1.);
    }
    for(bool Upper:{true,false})
    {
        const uint32 Start=Upper?0x27f50031:0x27f40017;
        const FVector From=Upper?FVector(152.763,2.158,54.329):FVector(55.695,152.086,20.890);
        const FVector2D RidgeGoal=Upper?FVector2D(84,-84):FVector2D(84,108);
        const FVector2D Aim=FVector2D(From)+(RidgeGoal-FVector2D(From)).GetClampedToMaxSize(72.);
        bool Loading=false;
        TestTrue(Upper?TEXT("Leave the upper ridge via a reachable pass"):TEXT("Leave the lower slope without a retry"),
            ACEDungeonPath::Approach(Dat,Start,From,Aim,{},Points,true,&Loading)&&!Loading&&
            !Points.IsEmpty()&&FVector::Distance(Points.Last(),From)>4.);
    }
    if(!TestTrue(TEXT("Silyun terrain loaded"),Dat->GetOrBuildLandblockMesh(0x27ec0000)!=nullptr))return false;
    const FVector Stuck(36.82,135.68,80.005);
    for(bool Inside:{false,true})
    {
        const FVector2D Target=Inside?FVector2D(41.03,138.76):FVector2D(48.34,139.6);
        if(!TestTrue(Inside?TEXT("Reach chef through doorway"):TEXT("Reach Enzo around the house"),
            ACEDungeonPath::Approach(Dat,0x27ec000e,Stuck,Target,80.,Points)))continue;
        FVector Last=Stuck;
        bool Entered=false;
        for(const auto P:Points)
        {
            AddInfo(TEXT("Silyun approach ")+P.ToString());
            if(Last.Y<134.8&&P.Y>=134.8)
            {
                const double X=FMath::Lerp(Last.X,P.X,(134.8-Last.Y)/(P.Y-Last.Y));
                if(FMath::Abs(X-40.4)<.5)Entered=true;
            }
            TestTrue(TEXT("Never walk through the west wall"),FMath::PointDistToSegmentSquared(FVector(37.6,136,80),Last,P)>.1);
            Last=P;
        }
        TestEqual(TEXT("Enter only for an indoor target"),Entered,Inside);
        TestTrue(TEXT("Reach the NPC"),FVector2D::Distance(Target,FVector2D(Last))<1.6);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestRouteTest,"ACE.Plugins.AutoQuest.PortalRoutes",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestRouteTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    const FVector2D Yaraq(-2.2,-21.1);
    FRun Run;
    for(const auto& Q:Catalog())
    {
        if(!Q.Gates.IsEmpty())continue;
        auto Here=Q.StartArea.IsEmpty()?Yaraq:Q.Meeting;
        TArray<FVector2D> Stops;
        if(!Q.Patrol.IsEmpty())
        {
            if(!Q.TrophyHunt())Stops.Add(Q.Meeting);
            Stops.Add(Q.Patrol[0]);
        }
        Stops.Add(Q.Meeting);
        for(const auto& Target:Stops)
        {
            auto Route=Plan(Here,Target,Run,275);
            if(!TestTrue(*FString::Printf(TEXT("Route for %s to %s"),*Q.Name,*Target.ToString()),!Route.IsEmpty()))continue;
            TestTrue(TEXT("Final step must be a walking arrival"),Route.Last().Coordinates==Target&&!Route.Last().TravelExit);
            if(Route.Num()>1)TestTrue(TEXT("Portal has known class and exit"),Run.PortalWCID!=0&&Route[0].TravelExit.IsSet());
            const auto Row=Point(Target,45.);
            const uint32 Cell=uint32(Row->GetNumberField(TEXT("cell")));
            TestTrue(TEXT("World, map and UCM agree"),Map(Cell>>16,Row->GetNumberField(TEXT("x")),Row->GetNumberField(TEXT("y"))).Equals(Target,1.e-6));
            Here=Target;
        }
    }
    const FVector2D Aun(-75.30,45.10);
    const auto Initial=Plan(Yaraq,Aun,Run,275);
    if(TestTrue(TEXT("Town Network connects Yaraq and the Aun hunt"),Initial.Num()>=3))
    {
        TestEqual(TEXT("Nearest entrance"),Initial[0].Name,FString(TEXT("Portal to Town Network")));
        auto Inside=Plan(Initial[0].TravelExit.GetValue(),Aun,Run,275);
        TestEqual(TEXT("Closer Facility Hub route for high-level hunters"),Run.PortalWCID,42851u);
        if(TestTrue(TEXT("Route includes two galleries"),Inside.Num()==3))
            TestEqual(TEXT("Exit near the hunt"),Inside[1].Name,FString(TEXT("An Olthoi Soldier Nest")));
        Inside=Plan(Initial[0].TravelExit.GetValue(),Aun,Run,34);
        TestTrue(TEXT("Below level 35 take the direct Timaru exit"),Inside.Num()>1&&Run.PortalWCID==43000);
        Run.Avoid.Add(Initial[0].Coordinates.ToString());
        auto Fallback=Plan(Yaraq,Aun,Run,275);
        TestTrue(TEXT("A denied entrance is not retried"),Fallback.IsEmpty()||Fallback[0].Coordinates!=Initial[0].Coordinates);
    }
    const FVector2D Straight=WalkPoint(Yaraq,Yaraq+FVector2D(1,0),{});
    TestTrue(TEXT("Bounded leg"),Straight.Equals(Yaraq+FVector2D(.3,0),1.e-6));
    const FVector2D Detour=WalkPoint(Yaraq,Yaraq+FVector2D(1,0),{Yaraq+FVector2D(.12,0)});
    TestTrue(TEXT("Avoid a hostile in the lane"),FMath::Abs(Detour.Y-Yaraq.Y)>.05&&Detour.X>Yaraq.X);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestCorpseDefenseTest,"ACE.Plugins.AutoQuest.CorpseDefense",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestCorpseDefenseTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    auto Read=[](const FString& Json)
    {
        TSharedPtr<FJsonObject> Obj;
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Obj);
        return Obj;
    };
    FRun Run;
    Run.Index=Catalog().IndexOfByPredicate([](const auto& Q){return Q.NPC==6848&&Q.Offers.Num()&&Q.Offers[0].WCID==6879;});
    if(!TestTrue(TEXT("Dryreach Rescue"),Run.Index!=INDEX_NONE))return false;
    const auto& Quest=Catalog()[Run.Index];
    Run.Change(EPhase::Hunt,100.);
    auto& Seq=Run.Sequence;
    Seq.Plan(Run.Index,0,{},0xdb740022);
    if(!TestTrue(TEXT("Visit Dansha-Ki first"),Seq.Current()&&Seq.Current()->Kind==ETask::Visit))return false;
    Seq.Advance();
    if(!TestTrue(TEXT("The next step needs the guard's key"),Seq.Current()&&Seq.Current()->Output==6880&&CollectionSite(6880)))return false;
    Seq.Destination=*CollectionSite(6880);
    Seq.Objective.Item=ComponentName(6880);
    FString Source,Error;
    FACEPluginVM VM;
    FFileHelper::LoadFileToString(Source,*(IPluginManager::Get().FindPlugin(TEXT("ACEClient"))->GetBaseDir()/TEXT("ClientMods/ucm/main.lua")));
    if(!TestTrue(TEXT("UCM loaded"),VM.Load(Source,Error)))return false;
    auto World=Read(TEXT(R"({"health":100,"max_health":100,"stamina":100,"max_stamina":100,"mana":100,"max_mana":100,"player":1,
        "position":{"cell":3681812514,"x":106.528243,"y":44.501554,"z":16.005},
        "inventory":[{"id":50,"wcid":50,"name":"Sword","type":1,"identified":true,"can_wield":true,"equipped":true,"damage":30,"damage_type":1}],
        "targets":[],"spells":[],"enchantments":[],"corpses":[
        {"id":700,"cell":3681812740,"name":"Corpse of Tumerok Guard","identified":true,"distance":5,"x":102,"y":43,"z":17.2},
        {"id":701,"name":"Corpse of Tumerok","identified":true,"distance":1}]})"));
    auto Creature=[&](const TCHAR* Json){return MakeShared<FJsonValueObject>(Read(Json));};
    auto Seen=MakeShared<FJsonObject>(*World);
    const auto FirstCorpse=Run.FocusSpawnLoot(*Seen);
    TestTrue(TEXT("Guard dead before first sighting is still recognized"),FirstCorpse&&FirstCorpse->GetNumberField(TEXT("id"))==700.);
    TestEqual(TEXT("Leave ordinary Tumerok corpses alone"),Seen->GetArrayField(TEXT("corpses")).Num(),1);
    Seen->SetArrayField(TEXT("corpses"),{
        Creature(TEXT(R"({"id":704,"name":"Corpse of Tumerok Guard","own_kill":false})")),
        Creature(TEXT(R"({"id":703,"name":"Corpse of Tumerok Scout","rare":true})"))});
    TestFalse(TEXT("Do not navigate to another player's kill"),Run.FocusSpawnLoot(*Seen).IsValid());
    TestEqual(TEXT("Preserve rare and normal ownership checks"),Seen->GetArrayField(TEXT("corpses")).Num(),2);
    auto Guard=Creature(TEXT(R"({"id":51,"name":"Tumerok","distance":3,"identified":true,"line_of_sight":true,"cell":3681812514,"x":103.8,"y":43.6,"z":16.65})"));
    auto Side=Creature(TEXT(R"({"id":52,"name":"Tumerok","distance":3,"identified":true,"cell":3681812514,"x":106.5,"y":47.5,"z":16})"));
    auto Below=Creature(TEXT(R"({"id":53,"name":"Tumerok","distance":5,"cell":3681812514,"x":103.8,"y":43.6,"z":12})"));
    TSharedPtr<FJsonObject> Intent;
    {
        FACEPluginVM Combat;
        if(!Combat.Load(Source,Error))return false;
        auto Fight=MakeShared<FJsonObject>(*World);
        Fight->SetNumberField(TEXT("time"),100.);
        Fight->SetBoolField(TEXT("ready"),true);
        Fight->SetArrayField(TEXT("targets"),{
            Creature(TEXT(R"({"id":21,"name":"Tumerok Scout","distance":1,"identified":true})")),
            Creature(TEXT(R"({"id":22,"name":"Tumerok Guard","distance":1.5,"identified":true})"))});
        Fight->SetArrayField(TEXT("corpses"),{Creature(TEXT(R"({"id":23,"name":"Corpse of Tumerok Fighter","distance":1,"identified":true})"))});
        Run.FocusSpawnLoot(*Fight);
        auto P=Read(TEXT(R"({"buffing":false,"manual_combat":true,"combat":"melee"})"));
        Configure(Quest,Run,*P,16.,true);
        if(!Combat.Step(Fight,P,Intent,Error,true)||!Intent){AddError(Error);return false;}
        TestEqual(TEXT("Attack before looting an unrelated kill"),Intent->GetStringField(TEXT("action")),FString(TEXT("attack")));
        TestEqual(TEXT("Prefer the key carrier to a closer scout"),Intent->GetNumberField(TEXT("target")),22.);
    }
    auto Step=[&](double Time,bool Walking,const TCHAR* Expected)
    {
        auto S=MakeShared<FJsonObject>(*World);
        S->SetNumberField(TEXT("time"),Time);
        S->SetBoolField(TEXT("busy"),Walking);S->SetBoolField(TEXT("ready"),!Walking);
        S->SetBoolField(TEXT("loot_approaching"),Walking);
        auto P=Read(TEXT(R"({"buffing":false,"manual_combat":true,"combat":"melee","corpse_attempts":1})"));
        if(!Run.DefendLoot(Quest,*S,*P,0,0.,Time))
        {
            Run.FocusSpawnLoot(*S);
            Configure(Quest,Run,*P,16.,true);
        }
        Intent.Reset();
        if(!VM.Step(S,P,Intent,Error,true)||!Intent){AddError(TEXT("UCM decision failed ")+Error);return false;}
        FString Action,Status;
        Intent->TryGetStringField(TEXT("action"),Action);Intent->TryGetStringField(TEXT("status"),Status);
        return TestEqual(*FString::Printf(TEXT("At %.1f (%s)"),Time,*Status),Action,FString(Expected));
    };
    if(!Step(101.,false,TEXT("open_corpse")))return false;
    TestEqual(TEXT("Guard before unrelated nearer kill"),Intent->GetNumberField(TEXT("item")),700.);
    Run.LootCorpse=700;Run.LootUntil=121.;
    World->SetArrayField(TEXT("targets"),{Below,Side,Guard});
    Step(101.25,true,TEXT("pause_loot_approach"));
    if(!Step(101.5,false,TEXT("move")))return false;
    TestEqual(TEXT("Close to the stair blocker"),Intent->GetNumberField(TEXT("target")),51.);
    Guard->AsObject()->SetNumberField(TEXT("distance"),1.5);
    if(!Step(102.,false,TEXT("attack")))return false;
    TestEqual(TEXT("Fight the blocker"),Intent->GetNumberField(TEXT("target")),51.);
    Guard->AsObject()->SetNumberField(TEXT("health_fraction"),0.);
    if(!Step(103.,false,TEXT("open_corpse")))return false;
    TestEqual(TEXT("Resume the key corpse without blacklisting it"),Intent->GetNumberField(TEXT("item")),700.);
    Guard->AsObject()->SetNumberField(TEXT("health_fraction"),1.);
    World->SetNumberField(TEXT("container"),700);World->SetBoolField(TEXT("container_is_corpse"),true);
    World->SetBoolField(TEXT("contents_ready"),true);
    World->SetArrayField(TEXT("contents"),{Creature(TEXT(R"({"id":91,"name":"Bone Engraved Key","wcid":6880,"type":8,"identified":true,"count":1})"))});
    if(!Step(104.,false,TEXT("loot")))return false;
    TestEqual(TEXT("Open corpse transfers the key before further combat"),Intent->GetNumberField(TEXT("item")),91.);
    TestTrue(TEXT("Only a real receipt advances the quest"),!Run.LootCorpse&&Seq.Current()&&Seq.Current()->Output==6880);

    // An owned rare uses the same defense without losing its separate
    // confirmation state. Never pursue through closed doors or down a storey.
    World->SetNumberField(TEXT("container"),0);
    World->SetArrayField(TEXT("contents"),{});
    Guard->AsObject()->SetBoolField(TEXT("line_of_sight"),false);
    Run.Rares.Corpse=700;Run.Rares.Deadline=150.;
    FJsonObject P;
    auto Threat=[&](double Age)
    {
        FJsonObject S=*World;
        return Run.DefendLoot(Quest,S,P,52,Age,105.);
    };
    TestFalse(TEXT("Occluded blocker, lower floor and stale attacker are ignored"),Threat(4.));
    TestTrue(TEXT("A fresh hit from the side can interrupt the rare approach"),Threat(.1));
    TestTrue(TEXT("Rare is still owed"),Run.Rares.Corpse==700&&Run.Rares.Deadline==150.);
    Run.Rares.Item=91;
    TestFalse(TEXT("Never interrupt the transfer receipt"),Threat(.1));
    Run.Rares={};

    // Local cancellation out of range does not produce a server UseDone.
    // With no blocker in sight, bound the wait and let another corpse proceed.
    FACEPluginVM Retry;
    if(!Retry.Load(Source,Error))return false;
    World->SetArrayField(TEXT("targets"),{});
    auto Profile=Read(TEXT(R"({"buffing":false})"));
    Configure(Quest,Run,*Profile,16.,true);
    Profile->SetNumberField(TEXT("corpse_attempts"),1);
    Profile->SetNumberField(TEXT("corpse_blacklist_seconds"),20);
    auto RetryStep=[&](double At)
    {
        World->SetNumberField(TEXT("time"),At);
        if(!Retry.Step(World,Profile,Intent,Error,true)||!Intent){AddError(Error);return 0;}
        int32 Body=0;
        Intent->TryGetNumberField(TEXT("item"),Body);
        return Body;
    };
    TestEqual(TEXT("Attempt the guard again"),RetryStep(110.),700);
    World->SetNumberField(TEXT("quest_loot_resume"),700);
    World->SetBoolField(TEXT("loot_approaching"),false);
    TestEqual(TEXT("Allow late container response"),RetryStep(111.),0);
    TestEqual(TEXT("No twenty second wait for a cancelled walk"),RetryStep(113.),701);
    Run.LootCorpse=701;Run.LootUntil=133.;
    auto Remaining=World->GetArrayField(TEXT("corpses"));
    Remaining.SetNum(1);
    World->SetArrayField(TEXT("corpses"),Remaining);
    TestFalse(TEXT("Do not pursue a despawned corpse"),Run.DefendLoot(Quest,*World,*Profile,52,.1,117.));
    TestEqual(TEXT("A physical failure respects the configured retry limit"),RetryStep(117.),0);
    TestEqual(TEXT("Retry after the cooldown"),RetryStep(134.),700);
    Run.Change(EPhase::Return,135.);
    TestTrue(TEXT("No stale corpse preference on return"),Run.LootCreatureName.IsEmpty()&&!Run.LootCorpse);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEAutoQuestPolicyTest,"ACE.Plugins.AutoQuest.UCMPolicy",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FACEAutoQuestPolicyTest::RunTest(const FString&)
{
    using namespace ACEAutoQuest;
    auto Read=[](const FString& Json)
    {
        TSharedPtr<FJsonObject> Result;
        FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Result);
        return Result;
    };
    auto Saved=Read(TEXT(R"({"buffing":false,"auto_buffs":false,"combat":"off","navigation":false,"looting":false,"follow_name":"Leader","route":[],"vt_meta":[{"name":"Default"}],"states":[],"initial_state":"Missing","minimum_range":10,"ignore_monsters":["Aun Ralirea"]})"));
    auto Profile=MakeShared<FJsonObject>(*Saved);
    auto World=Read(TEXT(R"({"time":100,"health":100,"max_health":100,"stamina":100,"max_stamina":100,"mana":100,"max_mana":100,"busy":false,"ready":true,"nearest":0,"position":{"cell":2103705613,"x":25,"y":97,"z":12},"targets":[],"inventory":[],"enchantments":[],"spells":[]})"));
    FString Source,Error;
    FFileHelper::LoadFileToString(Source,*(IPluginManager::Get().FindPlugin(TEXT("ACEClient"))->GetBaseDir()/TEXT("ClientMods/ucm/main.lua")));
    FACEPluginVM VM;
    if(!TestTrue(TEXT("Actual UCM loaded"),VM.Load(Source,Error)))return false;
    FRun Run;Run.Revision=1;Run.Walk=Map(2103705613u>>16,39,97);
    const auto& Q=*Catalog().FindByPredicate([](const FQuest& Entry){return Entry.NeedsFigurine();});
    Configure(Q,Run,*Profile,12.,true);
    TestFalse(TEXT("Existing follow and meta suppressed"),Profile->HasField(TEXT("follow_name"))||Profile->HasField(TEXT("vt_meta")));
    TestTrue(TEXT("Saved profile left intact"),Saved->HasField(TEXT("vt_meta"))&&Saved->GetArrayField(TEXT("route")).IsEmpty()&&!Saved->GetBoolField(TEXT("navigation")));
    TSharedPtr<FJsonObject> Intent;
    if(!VM.Step(World,Profile,Intent,Error,true)||!Intent){AddError(TEXT("No UCM decision ")+Error);return false;}
    FString Action,Status;Intent->TryGetStringField(TEXT("action"),Action);Intent->TryGetStringField(TEXT("status"),Status);
    TestEqual(*FString::Printf(TEXT("UCM moves to quest waypoint (%s)"),*Status),Action,FString(TEXT("move")));
    Run.Change(EPhase::Hunt,102.);
    Configure(Q,Run,*Profile,12.,true);
    TestTrue(TEXT("Hunt only keeps exact figurine"),Profile->GetBoolField(TEXT("looting"))&&Profile->GetArrayField(TEXT("loot_rules")).Num()==1&&
        Profile->GetArrayField(TEXT("loot_rules"))[0]->AsObject()->GetStringField(TEXT("name"))==TEXT("Clay Figurine"));
    World->SetNumberField(TEXT("time"),103.);
    World->SetArrayField(TEXT("corpses"),{MakeShared<FJsonValueObject>(Read(TEXT(R"({"id":123,"name":"Corpse of Aun Ralirea","distance":2,"line_of_sight":true,"cell":2103705613,"x":27,"y":97,"z":12})")))});
    if(!VM.Step(World,Profile,Intent,Error,true)||!Intent){AddError(TEXT("No loot decision ")+Error);return false;}
    Action.Empty();Intent->TryGetStringField(TEXT("action"),Action);Intent->TryGetStringField(TEXT("status"),Status);
    TestEqual(*FString::Printf(TEXT("UCM opens corpse (%s)"),*Status),Action,FString(TEXT("open_corpse")));
    World->SetNumberField(TEXT("time"),104.);
    World->SetNumberField(TEXT("container"),123);
    World->SetBoolField(TEXT("container_is_corpse"),true);World->SetBoolField(TEXT("contents_ready"),true);
    World->SetArrayField(TEXT("contents"),{
        MakeShared<FJsonValueObject>(Read(TEXT(R"({"id":124,"name":"Clay Figurine Replica","type":8,"identified":true,"count":1})"))),
        MakeShared<FJsonValueObject>(Read(TEXT(R"({"id":125,"name":"Clay Figurine","type":8,"identified":true,"count":1,"wcid":10960})")))});
    if(!VM.Step(World,Profile,Intent,Error,true)||!Intent){AddError(TEXT("No item decision ")+Error);return false;}
    Action.Empty();Intent->TryGetStringField(TEXT("action"),Action);Intent->TryGetStringField(TEXT("status"),Status);
    TestEqual(*FString::Printf(TEXT("UCM takes the figurine (%s)"),*Status),Action,FString(TEXT("loot")));
    TestEqual(TEXT("Exact item only"),Intent->GetNumberField(TEXT("item")),125.);
    auto Fight=Read(TEXT(R"({"time":100,"health":100,"max_health":100,"stamina":100,"max_stamina":100,"mana":100,"max_mana":100,"player":1,"ready":true,"busy":false,"position":{"cell":2103705613,"x":25,"y":97,"z":12},"spells":[],"enchantments":[],"targets":[{"id":55,"name":"Rat","distance":1,"identified":true},{"id":56,"name":"Aun Ralirea","distance":1.5,"identified":true}],"inventory":[{"id":50,"wcid":50,"name":"Sword","type":1,"identified":true,"can_wield":true,"equipped":true,"damage":30,"damage_type":1}]})"));
    FACEPluginVM Combat;
    if(!Combat.Load(Source,Error)||!Combat.Step(Fight,Profile,Intent,Error,true)||!Intent){AddError(TEXT("No attack decision ")+Error);return false;}
    Action.Empty();Intent->TryGetStringField(TEXT("action"),Action);Intent->TryGetStringField(TEXT("status"),Status);
    TestEqual(*FString::Printf(TEXT("UCM initiates combat (%s)"),*Status),Action,FString(TEXT("attack")));
    TestEqual(TEXT("Quest monster outranks closer rat"),Intent->GetNumberField(TEXT("target")),56.);
    auto Mage=Read(TEXT(R"({"34":{"training":3,"current":521},"44":{"training":1,"current":101}})"));
    auto Fighter=Read(TEXT(R"({"34":{"training":2,"current":200},"44":{"training":3,"current":450}})"));
    auto Hammer=Read(TEXT(R"({"id":50,"wcid":2018,"name":"Trothyr's War Hammer","type":1,"identified":true,"can_wield":true,"equipped":true,"damage":30,"damage_type":4,"weapon_skill":44,"slayer":22})"));
    auto Wand=Read(TEXT(R"({"id":51,"type":32768,"name":"Fire wand","damage_type":16,"identified":true,"can_wield":true,"equipped":false})"));
    Fight->SetArrayField(TEXT("inventory"),{MakeShared<FJsonValueObject>(Hammer),MakeShared<FJsonValueObject>(Wand)});
    Fight->SetArrayField(TEXT("spells"),{MakeShared<FJsonValueObject>(Read(TEXT(R"({"id":10,"name":"Fire Bolt","school":1,"category":121,"power":300,"skill":600})")))});
    Fight->GetArrayField(TEXT("targets"))[1]->AsObject()->SetNumberField(TEXT("creature_type"),22.);
    auto Decide=[&](const TSharedPtr<FJsonObject>& Skills)
    {
        Fight->SetObjectField(TEXT("skills"),Skills);
        FACEPluginVM Policy;
        Intent.Reset();
        if(!Policy.Load(Source,Error)||!Policy.Step(Fight,Profile,Intent,Error,true)||!Intent)
        {AddError(TEXT("No quest loadout decision ")+Error);return FString();}
        return Intent->GetStringField(TEXT("action"));
    };
    TestEqual(TEXT("Mage replaces the worn quest hammer despite its slayer bonus"),Decide(Mage),FString(TEXT("equip")));
    if(Intent)TestEqual(TEXT("Mage equips the casting device"),Intent->GetNumberField(TEXT("item")),51.);
    Hammer->SetBoolField(TEXT("equipped"),false);
    Wand->SetBoolField(TEXT("equipped"),true);
    TestEqual(TEXT("Mage casts with quest hammer in inventory"),Decide(Mage),FString(TEXT("cast")));
    TestEqual(TEXT("A trained fighter can still choose the hammer"),Decide(Fighter),FString(TEXT("equip")));
    if(Intent)TestEqual(TEXT("Fighter chooses the melee weapon"),Intent->GetNumberField(TEXT("item")),50.);
    Profile->SetBoolField(TEXT("manual_combat"),true);
    Profile->SetStringField(TEXT("combat"),TEXT("magic"));
    Configure(Q,Run,*Profile,12.,true);
    TestEqual(TEXT("Manual combat choice overrides automatic skills during quests"),Decide(Fighter),FString(TEXT("cast")));
    Configure(Q,Run,*Profile,12.,false);
    TestEqual(TEXT("A noncombat leg still disables combat"),Profile->GetStringField(TEXT("combat")),FString(TEXT("off")));
    Run.Change(EPhase::Return,104.);
    Configure(Q,Run,*Profile,12.,true);
    TestFalse(TEXT("No looting during turn-in"),Profile->GetBoolField(TEXT("looting")));
    return true;
}
#endif

#include "Mods/ACEAutoQuest.h"

namespace ACEAutoQuest
{
FString ComponentName(uint32 Id)
{
    // Use the same exact names for crafting, loot and final exchanges.
    if(Id>=11151&&Id<=11155)return TEXT("Rubble");
    if(Id>=11232&&Id<=11236)return FString(Palenqual::Boons()[Id-11232].Name)+TEXT(" Totem");
    if(Id>=11238&&Id<=11315)return Palenqual::WeaponName(Id);
    if(Id>=11737&&Id<=11790)
    {
        static const FQuest* Recruiter=Catalog().FindByPredicate([](const FQuest& Q)
            {return Q.NPC==11809&&Q.Name.StartsWith(TEXT("Tumerok Banner"));});
        if(Recruiter)for(const auto& Offer:Recruiter->Offers)if(Offer.WCID==Id)return Offer.Item;
    }
    switch(Id)
    {
        case 25977:return TEXT("Crest of the Shagar Zharala");
        case 25972:return TEXT("Skeleton Key");
        case 25979:return TEXT("Zharalim Foreman's Journal");
        case 25980:return TEXT("Zharalim Master's Journal");
        case 25958:return TEXT("Woven Tassel of Sound Mind");
        case 25959:return TEXT("Woven Tassel of Discord");
        case 25960:return TEXT("Woven Tassel of Far Sight");
        case 25971:return TEXT("Periapt of Endless Sight");
        case 25973:return TEXT("Shagraka");
        case 25953:return TEXT("Cowl of the Sand");
        case 20630:return TEXT("Trade Note (250,000)");
        case 28073:return TEXT("Blueprints for a Burun Fortress");
        case 28120:case 28121:case 28122:case 28123:case 28124:
        case 28125:case 28126:case 28127:case 28128:case 28129:return TEXT("Report to Niarltah");
        case 28068:return TEXT("Guardian's Uniform");
        case 28069:return TEXT("Aphus Sun Guard");
        case 28070:return TEXT("Silken Wrap");
        case 28071:return TEXT("Aphus Wading Pants");
        case 28072:return TEXT("Aphus Lounging Shirt");
        case 28074:return TEXT("Clasp of the Heart");
        case 28075:return TEXT("Clasp of the Arm");
        case 28076:return TEXT("Mages Loop");
        case 28077:return TEXT("Ring of Enhancement");
        case 28078:return TEXT("Ring of Enchantment");
        case 30493:return TEXT("Bai Den's Ring");
        case 30494:return TEXT("Bai Den's Bracelet");
        case 30495:return TEXT("Bai Den's Necklace");
        case 30496:return TEXT("Lou Ka's Trident");
        case 30497:return TEXT("Lou Ka's Katar");
        case 30498:return TEXT("Lou Ka's Shouken");
        case 5190:return TEXT("Lou Ka's Yaoji");
        case 5186:return TEXT("Bai Den's Gem");
        case 26483:return TEXT("Directions to Nen Ai's House");
        case 30486:return TEXT("Robber Baron Head");
        case 30487:return TEXT("Bag of Corn Seed");
        case 30488:return TEXT("Bag of Rye Seed");
        case 30489:return TEXT("Bag of Wheat Seed");
        case 70025:return TEXT("Farmer Kao's Feed Bag");
        case 31368:return TEXT("Farmer Kao's Shovel");
        case 70026:return TEXT("Farmer Kao's Water Bucket");
        case 70027:return TEXT("Farmer Kao's Gardening Gloves");
        case 70028:return TEXT("Head of Fazenda Terror");
        case 33926:return TEXT("Letter to Renald the Eldest, from Larinne Kerendova");
        case 33927:return TEXT("Letter to Turien Di Furza, from Larinne Kerendova");
        case 33928:return TEXT("Letter to Nen Ai, from Larinne Kerendova");
        case 33929:return TEXT("Letter to May'ad ibn Ibsar, from Larinne Kerendova");
        case 33930:return TEXT("Baby Pet Token");
        case 33931:return TEXT("May'ad ibn Ibsar's Reply");
        case 33932:return TEXT("Nen Ai's Reply");
        case 33933:return TEXT("Renald the Eldest's Reply");
        case 33934:return TEXT("Turien Di Furza's Reply");
        case 37613:return TEXT("Blight Rat Key");
        case 37614:return TEXT("Principles of the Celestial Hand");
        case 37615:return TEXT("Canon of the Eldrytch Web");
        case 37616:return TEXT("Tenets of the Radiant Blood");
        case 37618:return TEXT("Celestial Hand Letter of Introduction");
        case 37619:return TEXT("Eldrytch Web Letter of Introduction");
        case 80300:return TEXT("Blight Lictor's Head");
        case 80301:return TEXT("Scepter of Menilesh");
        case 80302:return TEXT("Radiant Blood Letter of Introduction");
        case 5125:return TEXT("Letter to Shin Ro");
        case 5757:return TEXT("Key");
        case 5126:return TEXT("Bottle of Water");
        case 5168:case 5169:case 5170:case 5171:return TEXT("Congratulations");
        case 5172:case 5173:return TEXT("Thank You Note");
        case 1248:case 1249:case 1250:return TEXT("Key");
        case 1264:return TEXT("Key");
        case 1265:return TEXT("Key");
        case 1266:return TEXT("Key");
        case 5021:return TEXT("Key");
        case 1532:return TEXT("The Baron's Key");
        case 1267:return TEXT("Key");
        case 1268:return TEXT("Key");
        case 1436:return TEXT("Hammer of Lightning");
        case 1439:return TEXT("Acid Axe");
        case 1517:return TEXT("Fiery Shield");
        case 1518:return TEXT("Superior Helmet");
        case 1533:return TEXT("Small Rusted Key");
        case 1537:return TEXT("Treasure Chest Key");
        case 1538:return TEXT("Scratched Key");
        case 2018:return TEXT("Trothyr's War Hammer");
        case 2019:return TEXT("Trothyr's Shield");
        case 2193:return TEXT("Trothyr's Rest Key");
        case 4793:return TEXT("Brentsella's Key");
        case 4798:case 4797:return TEXT("Letter to Celcynd");
        case 5016:return TEXT("Dull Dagger");
        case 5017:return TEXT("Dagger of Tikola");
        case 6879:return TEXT("Dansha-Ki's Belongings");
        case 6880:return TEXT("Bone Engraved Key");
        case 7886:return TEXT("Baron's Amulet of Life Giving");
        case 8364:return TEXT("Banderling Mace Head");
        case 8365:return TEXT("Banderling Mace Shaft");
        case 8366:return TEXT("Banderling Ceremonial Weapon");
        case 9026:return TEXT("Peculiar Old Dagger");
        case 9042:return TEXT("Lyceum Recall Gem");
        case 9043:return TEXT("Large Pale Crystal");
        case 9044:return TEXT("Small Pale Crystal");
        case 9045:return TEXT("Pale Crystal");
        case 9046:return TEXT("Sunstone Geode");
        case 9059:return TEXT("Glittering Crystalline Key");
        case 9063:return TEXT("Slip of Paper");
        case 9065:return TEXT("Blue Orb");
        case 9076:return TEXT("Sea Blue Kindling Stone");
        case 9077:return TEXT("Sea Grey Kindling Stone");
        case 9078:return TEXT("Silver Kindling Stone");
        case 9094:return TEXT("Unkindled Thaumaturgic Plate Coat");
        case 9095:return TEXT("Unkindled Thaumaturgic Plate Girth");
        case 9096:return TEXT("Unkindled Thaumaturgic Plate Leggings");
        case 9098:return TEXT("Vial of Organic Acid");
        case 11812:return TEXT("Falcon Crest");
        case 11813:return TEXT("Gromnie Crest");
        case 11814:return TEXT("Mask Crest");
        case 11815:return TEXT("Reedshark Crest");
        case 11816:return TEXT("Serpent Crest");
        case 11817:return TEXT("Shreth Crest");
        case 11821:return TEXT("Falcon Spear-Head");
        case 11822:return TEXT("Falcon Symbol");
        case 11832:return TEXT("Gromnie Spear-Head");
        case 11833:return TEXT("Gromnie Symbol");
        case 11834:return TEXT("Sturdy Banner Haft");
        case 11835:return TEXT("Durable Banner Haft");
        case 11836:return TEXT("Banner Haft");
        case 11837:return TEXT("Plated Banner Haft");
        case 11838:return TEXT("Perfect Banner Haft");
        case 11839:return TEXT("Reinforced Banner Haft");
        case 11841:return TEXT("Mask Spear-Head");
        case 11842:return TEXT("Mask Symbol");
        case 11861:return TEXT("Reedshark Spear-Head");
        case 11862:return TEXT("Reedshark Symbol");
        case 11863:return TEXT("Serpent Spear-Head");
        case 11864:return TEXT("Serpent Symbol");
        case 11865:return TEXT("Shreth Spear-Head");
        case 11866:return TEXT("Shreth Symbol");
        case 22134:return TEXT("Antique Platter");
        case 22135:return TEXT("Frest Greelving's Emerald");
        case 22136:return TEXT("Frest Greelving's Puffy Shirt");
        case 38046:return TEXT("Green Mire Yoroi Cuirass");
        case 38047:return TEXT("Green Mire Yari");
        case 38049:return TEXT("Lilitha's Broken Bow");
        case 42121:return TEXT("Platemail Hauberk of the Ogre");
        case 42210:return TEXT("Ancient Arbalest");
        case 9032:case 9033:case 9034:return TEXT("Exarch Plate Coat");
        case 9082:case 9083:case 9084:return TEXT("Thaumaturgic Plate Coat");
        case 9035:case 9036:case 9037:return TEXT("Exarch Plate Girth");
        case 9085:case 9086:case 9087:return TEXT("Thaumaturgic Plate Girth");
        case 9038:case 9039:case 9040:return TEXT("Exarch Plate Leggings");
        case 9088:case 9089:case 9090:return TEXT("Thaumaturgic Plate Leggings");
        default:return {};
    }
}

FString ComponentFlag(uint32 Id)
{
    if(Id>=11151&&Id<=11155)return FString::Printf(TEXT("menhirrubble%cpickup"),'a'+int32(Id-11151));
    switch(Id)
    {
        case 25977:return TEXT("pickedupzharalimemblem");
        case 25979:return TEXT("pickedupzharalimforemanjournal");
        case 25980:return TEXT("pickedupzharalimmasterjournal");
        case 25958:return TEXT("pickeduptasselmagic");
        case 25959:return TEXT("pickeduptasselmelee");
        case 25960:return TEXT("pickeduptasselmissile");
        case 19209:return TEXT("coilbanderling");
        case 19210:return TEXT("coilbenten");
        case 19211:return TEXT("coilsclavus");
        case 19212:return TEXT("coilskeleton");
        case 19213:return TEXT("coilthorsten");
        case 19214:return TEXT("coilzharalim");
        case 19215:return TEXT("geardrudge");
        case 19216:return TEXT("geargromnie");
        case 19217:return TEXT("gearmosswart");
        case 19218:return TEXT("gearreedshark");
        case 19249:return TEXT("nutboltgrievver");
        case 19250:return TEXT("nutboltshadow");
        case 19251:return TEXT("nutboltvirindi");
        case 19252:return TEXT("springgolem");
        case 19253:return TEXT("springsclavus");
        case 19254:return TEXT("springskeleton");
        case 19255:return TEXT("springtumerok");
        case 33930:return TEXT("petshopquestcompleted");
        case 5186:return TEXT("gembaidenquest");
        case 5190:return TEXT("yaojiloukaquest");
        case 6125:return TEXT("sparkingstonemajor");
        case 6126:return TEXT("stingingstonemajor");
        case 24252:return TEXT("pickedupolthoiscoutnote1");
        case 29233:return TEXT("ishaqslostkeypickedupkey1204");
        case 30486:return TEXT("holtburgafrindrudge1204");
        case 70028:return TEXT("headfazendaterror");
        case 30487:return TEXT("holtburgafrincorn1204");
        case 30488:return TEXT("holtburgafrinrye1204");
        case 30489:return TEXT("holtburgafrinwheat1204");
        case 30493:return TEXT("shoushibraidring1204");
        case 30494:return TEXT("shoushibraidbracelet1204");
        case 30495:return TEXT("shoushibraidnecklace1204");
        case 30496:return TEXT("shoushibraidtrident1204");
        case 30497:return TEXT("shoushibraidkatar1204");
        case 30498:return TEXT("shoushibraidshuriken1204");
        case 31368:return TEXT("kaosshovel");
        case 32713:return TEXT("pickuptumerokrecordbook");
        case 32714:return TEXT("pickupcastlepietruslogbook");
        case 32847:return TEXT("lordmarsanslogbookpickup");
        case 70025:return TEXT("kaosfeedbag");
        case 70026:return TEXT("kaoswaterbucket");
        case 70027:return TEXT("kaosgardengloves");
        case 7770:return TEXT("jittekraulilesser");
        case 26004:return TEXT("pickedupcrownbaronnuvillus");
        case 31362:return TEXT("jacobsaxepickup");
        case 29054:return TEXT("fledgemastertusk");
        case 26660:return TEXT("journalibrexipickedup");
        case 26664:return TEXT("journaljexkipickedup");
        case 26666:return TEXT("journalkixktipickedup");
        case 27118:return TEXT("ordersmorgluukpickedup");
        case 27121:return TEXT("orderstorgluukpickedup");
        case 1537:return TEXT("colierminetreasurekey");
        case 5126:return TEXT("nantowaterbottlequest");
        case 28073:return TEXT("blueprintsburunfort");
        case 28120:return TEXT("noteburunhistory1");
        case 28121:return TEXT("noteburunhistory2");
        case 28122:return TEXT("noteburunhistory3");
        case 28123:return TEXT("noteburunhistory4");
        case 28124:return TEXT("noteburunhistory5");
        case 28125:return TEXT("noteburunhistory6");
        case 28126:return TEXT("noteburunhistory7");
        case 28127:return TEXT("noteburunhistory8");
        case 28128:return TEXT("noteburunhistory9");
        case 28129:return TEXT("noteburunhistory10");
        case 25691:return TEXT("deepplaces1");
        case 25693:return TEXT("deepplaces2");
        case 25695:return TEXT("deepplaces3");
        case 25697:return TEXT("deepplaces4");
        case 25699:return TEXT("deepplaces5");
        case 32848:return TEXT("darkspiralbookpickup");
        case 27905:return TEXT("mosswartexoduswarpaint");
        case 33987:return TEXT("ancientbone_pickup");
        case 33989:return TEXT("hardenedbone_pickup");
        case 33988:return TEXT("fossilizedbone_pickup");
        case 4797:return TEXT("lettertocelcyndquest");
        case 6879:return TEXT("pickedupdanshakibelongings");
        case 8364:return TEXT("banderlingmacehead");
        case 8365:return TEXT("banderlingmaceshaft");
        case 9046:return TEXT("feb01clquest4");
        case 9098:return TEXT("feb01clquest5");
        case 38046:return TEXT("greenmirecuirassquest");
        case 38047:return TEXT("greenmireyariquest");
        case 26662:return TEXT("journalixirpickedup");
        default:return {};
    }
}

// Defaults from ACE quest.min_Delta_Time, used only until the shard
// supplies a timer for this character.
int64 PickupDelay(uint32 Id)
{
    switch(Id)
    {
        case 6125:case 6126:return 3600;
        case 32713:case 32714:return 1123200;
        case 5126:case 4797:return 518400;
        default:return 72000;
    }
}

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
    Destination={};Objective={};Gate=0;UsedGate=0;Lever=nullptr;
    HivePortal=0;
}

// Compile the remaining work from the selected reward and available pack
// contents. The runner checks each actual result before advancing. A missing
// crystal later in the run must not silently change the selected reward.
void FSequence::Plan(int32 Index,int32 Offer,const TMap<uint32,int32>& Owned,uint32 Cell,int32 Submitted)
{
    *this={};Selection=Index;Choice=Offer;
    const auto& Q=Catalog()[Index];
    if(!Q.Contacts.IsEmpty())
    {
        auto AddContact=[&](const FContactStep& Visit)
        {
            FTask Task{Visit.Input?ETask::Exchange:ETask::Visit,Visit.Output,1,Visit.Input,Visit.NPC};
            Task.Contact=&Visit;
            Steps.Add(Task);
        };
        if(!Q.Gates.IsEmpty())
        {
            Tower::Plan(Q,Steps,Owned,Cell);
            return;
        }
        if(Q.GatherAll)
        {
            // The trophy is the last hand-in. Holding it never skips other
            // supplies. A pickup timer alone proves no delivery to the NPC.
            const auto Trophy=Q.Offers[0].WCID;
            const auto* Dungeon=CollectionSite(Trophy);
            const bool Started=Owned.FindRef(Trophy)>0||Q.Contacts.ContainsByPredicate(
                [&](const FContactStep& Step){return Step.Input&&Owned.FindRef(Step.Input)>0;});
            const bool Inside=(Dungeon&&Dungeon->Contains(Cell))||Q.Contacts.ContainsByPredicate([&](const auto& Step)
            {
                const auto* Site=Step.Input?CollectionSite(Step.Input):nullptr;
                return Site&&Site->Contains(Cell);
            });
            if(!Started&&!Inside&&!Q.Contacts[0].Input)AddContact(Q.Contacts[0]);
            if(Q.NPC==28094&&!Inside&&!Owned.FindRef(28073)&&(!Owned.FindRef(Trophy)||
                Q.Contacts.ContainsByPredicate([&](const auto& Step){return Step.Input&&!Owned.FindRef(Step.Input); })))
                Steps.Add({ETask::Collect,28073});
            for(const auto& Step:Q.Contacts)
                if(Step.Input&&!Owned.FindRef(Step.Input))Steps.Add({ETask::Collect,Step.Input});
            if(!Owned.FindRef(Trophy))Steps.Add({ETask::Collect,Trophy});
            for(const auto& Step:Q.Contacts)if(Step.Input)AddContact(Step);
            return;
        }
        auto CollectScepter=[&]()
        {
            if(Owned.FindRef(80301)>0)return;
            if(!Owned.FindRef(37613))
            {
                Steps.Add({ETask::Approach,80301}); // Chest landing, above the rat.
                Steps.Add({ETask::Collect,37613});
            }
            Steps.Add({ETask::Collect,80301});
        };
        if(Q.Research())
        {
            // ACE records three different bits in JondorTurnIn. A copied
            // manifesto stays in the player's pack, so ownership alone is
            // never evidence of credit.
            auto Have=[&](uint32 Id){return Owned.FindRef(Id)>0;};
            const auto& Stops=Q.Contacts;
            const bool Celestial=!(Submitted&1)&&!Have(37614);
            const bool Eldrytch=!(Submitted&2)&&!Have(37615);
            const bool Radiant=!(Submitted&4)&&!Have(37616);
            NeedsSpirits=Celestial&&!Have(37618);
            if((Eldrytch&&!Have(37619))||(Radiant&&!Have(80302)))AddContact(Stops[0]);
            if(Eldrytch&&!Have(37619))
            {
                if(!Have(80301))
                {
                    AddContact(Stops[1]);
                    CollectScepter();
                }
                AddContact(Stops[2]);
            }
            if(Radiant&&!Have(80302))
            {
                if(!Have(80300))
                {
                    AddContact(Stops[3]);
                    Steps.Add({ETask::Collect,80300});
                }
                AddContact(Stops[4]);
            }
            if(Celestial)AddContact(Stops[5]);
            if(Eldrytch)AddContact(Stops[6]);
            if(Radiant)AddContact(Stops[7]);
            for(int32 Bit=0;Bit<3;++Bit)
                if(!(Submitted&(1<<Bit)))AddContact(Stops[8+Bit]);
            return;
        }
        if(Q.PetShop())
        {
            if(Owned.FindRef(33930)>0)return;
            const auto& Visits=Q.Contacts;
            const int32 Count=(Visits.Num()-1)/2;
            bool Started=false;
            for(int32 I=1;I<=Count;++I)
                Started|=Owned.FindRef(Visits[I].Input)>0||Owned.FindRef(Visits[I].Output)>0;
            if(!Started)AddContact(Visits[0]);
            for(int32 I=1;I<=Count;++I)
                if(!Started||(Owned.FindRef(Visits[I].Input)>0&&!Owned.FindRef(Visits[I].Output)))
                    AddContact(Visits[I]);
            for(int32 I=1;I<=Count;++I)
                if(!Started||Owned.FindRef(Visits[I].Input)>0||Owned.FindRef(Visits[I].Output)>0)
                {
                    AddContact(Visits[I+Count]);
                    ++RepliesDue;
                }
            // The last outstanding reply earns the token, in any order.
            if(RepliesDue)Steps.Last().Output=33930;
            return;
        }
        if(Q.Offers.Num()==1&&Q.Offers[0].WCID==5126&&Owned.FindRef(5126)>0)return;
        // Identically named letters may belong to opposite errands. Resume
        // at the furthest *class* in this chain that is eligible for hand-in.
        int32 First=0;
        for(int32 I=0;I<Q.Contacts.Num();++I)
            if(Q.Contacts[I].Output&&Owned.FindRef(Q.Contacts[I].Output)>0)First=I+1;
        for(int32 I=First;I<Q.Contacts.Num();++I)
            AddContact(Q.Contacts[I]);
        if(Q.Offers.Num()==1&&Q.Offers[0].WCID==80301)CollectScepter();
        if(Q.Offers.Num()==1&&Q.Offers[0].WCID==5126)Steps.Add({ETask::Collect,5126});
        return;
    }
    if(!Q.Offers.IsValidIndex(Offer))return;
    const uint32 Goal=Q.Offers[Offer].WCID;
    auto Have=[&](uint32 Item){return Owned.FindRef(Item)>0;};
    auto Collect=[&](uint32 Item,int32 Count=1)
    {
        if(Owned.FindRef(Item)<Count)Steps.Add({ETask::Collect,Item,Count});
    };
    auto Combine=[&](uint32 Source,uint32 Target,uint32 Result)
    {
        Steps.Add({ETask::Combine,Result,1,Source,Target});
    };
    if(Q.NPC==9056)
    {
        const bool Upgrade=Q.FullSet&&Goal<9082;
        const uint32 Color=Q.FullSet?(Goal-(Upgrade?9032:9082)):0;
        const uint32 Stone=9076+Color;
        TArray<FTask> Trades,First,Second;
        TArray<uint32> Trials;
        // West, north, east. Each wing drops to its own surface exit.
        for(uint32 Piece:{1u,2u,0u})
        {
            const uint32 Raw=9094+Piece,Crystal=9043+Piece;
            const uint32 Initial=9082+3*Piece+Color;
            if(Q.FullSet)
            {
                if(Have(Goal+3*Piece))continue;
                if(Upgrade)Second.Add({ETask::Combine,Goal+3*Piece,1,Stone,Initial});
                if(Have(Initial))continue;
                First.Add({ETask::Combine,Initial,1,Stone,Raw});
                if(Have(Raw))continue;
                const int32 Exchange=Catalog().IndexOfByPredicate([&](const FQuest& Entry){
                    return Entry.NPC==9056&&Entry.Offers.Num()==1&&Entry.Offers[0].WCID==Crystal;});
                Trades.Add({ETask::Exchange,Raw,1,Crystal,9056,Exchange});
            }
            else if(Goal!=Crystal)continue;
            if(!Have(Crystal))Trials.Add(Crystal);
        }
        if(Goal==9046&&!Have(Goal))Trials.Add(Goal);
        const int32 Stones=First.Num()+Second.Num();
        const bool Halls=Owned.FindRef(Stone)<Stones||(Goal==9065&&!Have(Goal));
        const bool Lyceum=!Q.FullSet||!Trades.IsEmpty();
        const bool AtSchool=(Cell>>16)==0xbc11||IsTrial(Cell);
        // Reserve recall until the Halls are finished. The Humming Crystal
        // and the Halls are separate destinations with separate portals.
        if((Halls||(Lyceum&&!AtSchool))&&!Have(9042))
        {
            if(!Have(9059))
            {
                if(!Have(9026))Steps.Add({ETask::Purchase,9026,1,0,9020});
                Collect(9098);
                Combine(9098,9026,9059);
            }
            Steps.Add({ETask::Attune,9042,1,9059,9075});
        }
        if(Halls)
        {
            Collect(Stone,Stones);
            if(Goal==9065)Collect(Goal);
        }
        bool Inside=IsTrial(Cell),Slip=Have(9063);
        for(uint32 Crystal:Trials)
        {
            if(!Inside)
            {
                if(!Slip)Steps.Add({ETask::Collect,9063});
                Steps.Add({ETask::EnterTrial,0,1,9063,9056});
                Slip=false;
            }
            Collect(Crystal);
            Steps.Add({ETask::ExitTrial,0,1,Crystal,9073});
            Inside=false;
        }
        if(Inside)Steps.Add({ETask::ExitTrial,0,1,9044,9073});
        Steps.Append(Trades);Steps.Append(First);Steps.Append(Second);
        return;
    }
    if(Have(Goal))return;
    if(Goal==8366)
    {
        Collect(8364);Collect(8365);Combine(8364,8365,8366);
    }
    if(Goal==4797)Collect(4793);
    // ACE cook_book orders both tiers by clan, with four groups of six
    // results per tier (crest, undecorated, spear, symbol).
    if((Goal>=11739&&Goal<=11762)||(Goal>=11765&&Goal<=11788))
    {
        struct FClan {uint32 Banner,Haft,ReinforcedHaft,Crest,SpearHead,Symbol;};
        static constexpr FClan Clans[]={
            {11737,11836,11839,11812,11821,11822},
            {11738,11835,11838,11813,11832,11833},
            {11763,11835,11838,11814,11841,11842},
            {11764,11834,11837,11815,11861,11862},
            {11789,11836,11839,11816,11863,11864},
            {11790,11834,11837,11817,11865,11866}
        };
        const bool Reinforced=Goal>=11765;
        const uint32 Recipe=Goal-(Reinforced?11765:11739);
        const uint32 ClanIndex=Recipe%UE_ARRAY_COUNT(Clans);
        const auto& Clan=Clans[ClanIndex];
        const uint32 Base=(Reinforced?11771:11745)+ClanIndex;
        const uint32 Haft=Reinforced?Clan.ReinforcedHaft:Clan.Haft;
        const uint32 Parts[]={Clan.Crest,0,Clan.SpearHead,Clan.Symbol};
        const uint32 Part=Parts[Recipe/UE_ARRAY_COUNT(Clans)];
        if(!Have(Base))
        {
            Collect(Clan.Banner);
            if(!Have(Haft))
            {
                FTask Gather{ETask::Collect,Haft};
                Gather.Camp=CollectionSite(Clan.Banner)->Portal;
                Steps.Add(Gather);
            }
        }
        if(Part)Collect(Part);
        if(!Have(Base))Combine(Haft,Clan.Banner,Base);
        if(Part)Combine(Part,Base,Goal);
        return;
    }
    if(Goal==7886)
    {
        if((Cell>>16)!=0x1ae)Collect(1533);
        Collect(1532);
        if(!Have(1537)){Collect(1538);Collect(1537);}
    }
    if((Goal==5016||Goal==5017)&&!Have(Goal))
    {
        // landblock_instance_link 7642-45. The wall switch INSIDE the
        // middle room opens the entrance from the wrong side for this run.
        static const FGateStep Controls[]={
            {TEXT("Unlock the cellar"),0x013b0331,{60,-64.75},0x7013b052,5018,0x7013b052,5018,5021,0,false,-3.},
            // The path to the west lever already visits the -18 m floor.
            {TEXT("West lever"),0x013b0286,{33.9798,-80.0793},0x7013b034,2609,0x7013b028,2180,0,-12,false,-19.},
            {TEXT("East lever"),0x013b0173,{80.2854,-19.9364},0x7013b013,2609,0x7013b00f,2179,0,-60,false,-63.},
            {TEXT("South room lever"),0x013b0142,{30.1213,-49.2566},0x7013b00d,2609,0x7013b007,2179,0,-60,false,-63.}
        };
        if((Cell>>16)==0x8a02)
        {
            static const FContactStep Briefing{42130,TEXT("Warden"),0x8a0201dd,{81.6112,-73.6649,.005},0,0,
                TEXT("Return to me with the Dull Dagger or the Dagger of Tikola")};
            FTask Speak{ETask::Visit,0,1,0,42130};
            Speak.Contact=&Briefing;Steps.Add(Speak);
        }
        if(!Have(5021)&&(Cell>>16)!=0x13b)
            Steps.Add({ETask::Visit,5021,1,0,5024});
        for(const auto& Control:Controls)
        {
            FTask Open{ETask::Gate,0};
            Open.Mechanism=&Control;
            Steps.Add(Open);
        }
    }
    // Each successive prisoner carries the key for the next wing.
    // The ogre's fourth key (1247) is for the optional treasure chest.
    if(Goal==42121&&!Have(Goal)&&!Have(1250))
    {
        if(!Have(1249))Collect(1248);
        Collect(1249);
        Collect(1250);
    }
    if(Goal==2018||Goal==2019)
        if(!Have(2193))Steps.Add({ETask::Purchase,2193,1,0,2047});
    if(Goal==38047){Collect(1265);Collect(1267);}
    if(Goal==38046&&!Have(1264))
    {
        if(!Have(1268))
        {
            Collect(1265);
            if(!Have(1266)){Collect(1267);Collect(1266);}
            Collect(1268);
        }
        Collect(1264);
    }
    if(Goal==6879)
    {
        Steps.Add({ETask::Visit,0,1,0,6848});
        Collect(6880);
    }
}
}

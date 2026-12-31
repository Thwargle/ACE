#include "Mods/ACEAutoQuest.h"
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

// ACE.Common StringExtensions.Pluralize, including the "us" exception.
FString FTarget::Plural() const
{
    if(Name.EndsWith(TEXT("th")))return Name;
    if(!Name.EndsWith(TEXT("us"))&&(Name.EndsWith(TEXT("ch"))||Name.EndsWith(TEXT("s"))||
        Name.EndsWith(TEXT("sh"))||Name.EndsWith(TEXT("x"))||Name.EndsWith(TEXT("z"))))return Name+TEXT("es");
    return Name+TEXT("s");
}

#include "ACEAutoQuestTrophies.inl"
#include "ACEAutoQuestCatalog.inl"
#include "ACEAutoQuestExchanges.inl"
#include "ACEAutoQuestChains.inl"
#include "ACEAutoQuestGuides.inl"

// ACE world quest flags, emote conditions, landblock instances and outdoor
// encounter areas. Patrol points are search locations, never proof of a kill.
const TArray<FQuest>& Catalog()
{
    // ACE landblock_instance_link in 644A stores the door as parent and
    // the switch as child. The other levers in each room reopen its own gate.
    static const FGateStep Tower[]={
        {TEXT("Button near Yalik"),0x644a0390,{118.9,-45.6},0x7644a057,8419,0x7644a066,2179},
        {TEXT("Sturdy Door"),0x644a03c3,{160,-45.9},0x7644a116,25970,0x7644a116,25970,25972},
        {TEXT("Northeast lever"),0x644a03b0,{154.4,3},0x7644a064,286,0x7644a061,2179},
        {TEXT("Southwest button"),0x644a0399,{133.9,-15.6},0x7644a05f,8419,0x7644a069,2179},
        {TEXT("East button"),0x644a03b3,{153.6,-14.4},0x7644a067,8419,0x7644a05a,2179},
        {TEXT("Northwest button"),0x644a0393,{125.6,1.1},0x7644a058,8420,0x7644a05e,2179},
        {TEXT("West lever"),0x644a0396,{127.1,-5.6},0x7644a05b,286,0x7644a06c,2179},
        {TEXT("Southeast lever"),0x644a03b6,{154,-20},0x7644a06a,2609,0x7644a056,2180},
        {TEXT("South gallery lever"),0x644a0201,{139.98,-81.56},0x7644a01b,286,0x7644a01a,2180,0,-24},
        {TEXT("West gallery lever"),0x644a01e2,{113.47,-40.05},0x7644a018,2609,0x7644a01e,2179,0,-24},
        {TEXT("North stone head lever"),0x644a01cf,{140,-20},0x7644a014,2609,0x7644a00f,2179,0,-30},
        {TEXT("South stone head lever"),0x644a01d8,{140,-80},0x7644a016,2609,0x7644a011,2179,0,-30},
        {TEXT("North passage lever"),0x644a0197,{140,-30},0x7644a00e,2609,0x7644a00b,2180,0,-36},
        {TEXT("South passage lever"),0x644a019c,{140,-70},0x7644a010,2609,0x7644a00a,2180,0,-36},
        {TEXT("Flame room pressure plate"),0x644a010b,{46,-56.01},0x7644a003,298,0x7644a000,2180,0,-48,true},
        {TEXT("West wall lever"),0x644a0226,{35.6,-38.76},0x7644a024,286,0x7644a033,2180,0,-18},
        {TEXT("Inner chamber lever"),0x644a0229,{37.35,-50},0x7644a032,2609,0x7644a040,2180,0,-18},
        {TEXT("North wall lever"),0x644a0226,{43.26,-35.61},0x7644a01f,286,0x7644a041,2180,0,-18}
    };
    static const TArray<FQuest> Quests=[]{
    TArray<FQuest> All={
        {TEXT("Arctic Mattekar"),TEXT("arcticmattekarkilltask"),TEXT("arcticmattekarkillcount"),40,
         31651,TEXT("Enzo Ilario"),Map(0x27ec,48,140),{{29353,TEXT("Arctic Mattekar")}},25,
         // Halaetan mid-ice encounter areas (generator 30422). Keep the
         // eastern sweep and approach the northern coast below the ridge.
         {Map(0x28ef,108,60),Map(0x29ef,84,96),Map(0x2aef,84,96),
          Map(0x2bef,84,108),Map(0x2cee,96,144),Map(0x2dee,132,84),
          Map(0x2def,108,48),Map(0x2df0,72,120),Map(0x2cf0,72,120),
          Map(0x2bf1,84,60),Map(0x2af1,60,84),Map(0x29f0,108,100),
          Map(0x28f0,108,120),Map(0x28f1,60,36),Map(0x29f1,108,108),
          Map(0x29f2,84,108),Map(0x2af2,72,96),Map(0x2af3,72,84),
          Map(0x2bf4,108,60),Map(0x2af4,108,48),Map(0x2af5,96,72),
          Map(0x29f5,96,72),Map(0x29f4,96,108),Map(0x29f3,84,108),
          Map(0x28f4,84,48),Map(0x27f4,60,96),Map(0x27f3,96,84),
          Map(0x28f3,96,96),Map(0x28f2,108,84),Map(0x27f2,96,48),
          Map(0x26f1,120,48),Map(0x26f0,120,144),Map(0x26f0,72,72),
          Map(0x27f0,60,96),Map(0x27ef,96,120),Map(0x27ef,168,108)},
         {TEXT("Track down and slay 25 of the terrible Arctic Mattekars"),TEXT("I see that the hunt is progressing")},
         TEXT("truly an Arctic Mattekar Annihilator"),TEXT("But we must take care")},
        {TEXT("Aun Ralirea"),TEXT("arantahkill1"),TEXT(""),1,
         10978,TEXT("Hea Arantah"),Map(0x0eba,105.169,67.7502),{{10950,TEXT("Aun Ralirea")}},1,
         {{-75.3,45.1},{-75.7,45.0},{-75.1,44.7},{-75.6,44.7},{-75.5,45.6},{-74.8,44.9}},
         {},TEXT("I warned them not to send their hunters"),TEXT("rewarded you for Ralirea"),{},
         {{10960,TEXT("Clay Figurine"),0,TEXT("Skill point")}},0,TEXT("championkillquest1")},
        {TEXT("Desert Cactus"),TEXT("desertcactuskilltask"),TEXT("desertcactuskillcount"),180,
         52289,TEXT("Sir Unell bin Rakke"),Map(0x8763,20.2878,137.837),{{52290,TEXT("Desert Cactus")}},6,
         {Map(0x8764,41,69),Map(0x8764,68,114),Map(0x8764,75,40),Map(0x8764,120,104),Map(0x8764,172,86),Map(0x8765,60,52)},
         {TEXT("Destroy 6 of the Desert Cactus"),TEXT("Return to me after you have killed"),TEXT("out of 6 cacti")},
         TEXT("The less insects around here"),TEXT("Thank you again for your assistance. Return later")},
        {TEXT("Hea Windreave"),TEXT("heawindreavekilltask"),TEXT("heawindreavekillcount"),1,
         32109,TEXT("Susana du Loc"),Map(0x17b2,80,69),{{11524,TEXT("Hea Windreave")}},25,
         {{-81.4,40},{-81.5,39.7},{-81.2,39.8},{-81.3,42},{-80.9,41}},
         {TEXT("I wonder if you have come across the strange creatures they call Tumeroks"),TEXT("I see you haven't completed your task")},
         TEXT("You do my heart much good"),TEXT("To see the blood of the Tumeroks mingle")},
        {TEXT("Littoral Siraluun"),TEXT("littoralsiraluunkilltask"),TEXT("littoralsiraluunkillcount"),1,
         32108,TEXT("Rico Cellini"),Map(0x2bb5,105,80),{{11487,TEXT("Littoral Siraluun")}},25,
         {{-67.8,42.0},{-68.2,41.9},{-68.5,42.1},{-68.6,42.2}},
         {TEXT("I have taken to hunting the Littoral Siraluun"),TEXT("I see you haven't completed your task")},
         TEXT("truly a Siraluun Slasher"),TEXT("You slew a great many of the feathered beasts")},
        {TEXT("Plate Armoredillo"),TEXT("platearmoredillokilltask"),TEXT("platearmoredillokillcount"),1,
         31643,TEXT("Saqr"),Map(0x2581,129,71),{{7081,TEXT("Plate Armoredillo")}},25,
         {{-71.7,1.1},{-71.9,1.1},{-72.1,1.2},{-71.3,1.4},{-71.3,1.8},{-71.5,2.0},{-72.4,1.5}},
         {TEXT("Track down and slay 25 of the terrible Plate Armoredillos"),TEXT("I see you haven't completed your task")},
         TEXT("truly a Plate Armoredillo Punisher"),TEXT("But we must take care")},
        {TEXT("Decrepit Tower - Six doors"),TEXT("decrepittowercomplete_0511"),{},40,11810,
         TEXT("Ufet, Prophet of Blades"),Map(0x8090,60.705,145.487),{},0,{},{},
         TEXT("We were right to suspect the Order of the Raven Hand"),{},MakeArrayView(Tower),
         {{25979,TEXT("Zharalim Foreman's Journal"),0,TEXT("Both journals and all three tassel rewards")}}}
    };
    // The Foreman's Journal stamps DecrepitTowerComplete_0511. Deliver it
    // last, after the three fixed rewards and the Master's random reward.
    auto& Decrepit=All.Last();
    Decrepit.GatherAll=true;
    Decrepit.Contacts={
        {11810,TEXT("Ufet, Prophet of Blades"),0x80900000,{60.705,145.487,124.005},0,0,TEXT("Any information you find will put my mind at ease")},
        {25974,TEXT("Yalik Ibn Ujsef"),0x644a0390,{117.039,-52.0268,.005},25977,25972,TEXT("As I promised, here is the key")},
        {11810,TEXT("Ufet, Prophet of Blades"),0x80900000,{60.705,145.487,124.005},25960,25971,TEXT("Take this periapt")},
        {11810,TEXT("Ufet, Prophet of Blades"),0x80900000,{60.705,145.487,124.005},25958,25973,TEXT("the focus reserved for his use")},
        {11810,TEXT("Ufet, Prophet of Blades"),0x80900000,{60.705,145.487,124.005},25959,25953,TEXT("Tiyol left this Cowl")},
        {11810,TEXT("Ufet, Prophet of Blades"),0x80900000,{60.705,145.487,124.005},25980,20630,TEXT("Here is something for your efforts")}
    };
    AppendTrophies(All);
    AppendCatalog(All);
    All.Add(FQuest{TEXT("Celcynd's Ring - Brentsella's Letter"),{},{},40,4795,TEXT("Celcynd the Dour"),
        Map(0xc88c,16.6925,147.142),{},0,{},{},TEXT("Brentsella!"),{},{},
        {{4797,TEXT("Letter to Celcynd"),4792,TEXT("Celcynd's Ring")}}});
    // The two damaged pieces have the same display names as the repairs.
    // ACE exchanges by class and gives the repaired item without a Tell.
    for(uint32 Id:{38046u,38047u})
    {
        const uint32 Result=Id==38046?38044:38048;
        const FString Piece=ComponentName(Id);
        All.Add(FQuest{TEXT("Green Mire - Repair ")+Piece,{},{},1,38045,TEXT("Hiro Ishigame"),Map(0xda55,81.415,63.2578),
            {},0,{},{},{},{},{},{{Id,Piece,Result,TEXT("Repaired ")+Piece}}});
    }
    FQuest Armor{TEXT("Hieromancer's Armor - Full Set"),{},{},1,9056,TEXT("Eaushi the Trainer"),{48.737,-88.016},
        {},0,{},{},TEXT("Exceptional, young master!"),{}};
    Armor.FullSet=true;
    for(uint32 Base:{9082u,9032u})for(uint32 Color=0;Color<3;++Color)
    {
        const TCHAR* Tint[]={TEXT("Sea Blue"),TEXT("Sea Grey"),TEXT("Silver")};
        Armor.Offers.Add({Base+Color,Tint[Color],0,Base==9082?TEXT("Thaumaturgic (trained)"):TEXT("Exarch (specialized)")});
    }
    All.Add(MoveTemp(Armor));
    // Aun Laokhe checks level at the actual hand-in. The lower tier
    // looks identical but gives the preceding class, even for the Band.
    const int32 OriginalCount=All.Num();
    for(int32 Index=0;Index<OriginalCount;++Index)
    {
        if(All[Index].NPC!=27117||All[Index].MinLevel!=36||All[Index].Offers.Num()!=1)continue;
        FQuest Lower=All[Index];
        Lower.Name+=TEXT(" (levels 1-35)");
        Lower.MinLevel=1;
        Lower.MaxLevel=35;
        --Lower.Offers[0].Result;
        All.Add(MoveTemp(Lower));
    }
    All.Add(FQuest{TEXT("Small Fledgling Mukkir - Small Mukkir Squasher"),TEXT("killtasksmallfledglingmukkircompleted0806"),
        TEXT("killtasksmallfledglingmukkir0806"),1,33805,TEXT("Royal Guard"),Map(0x7e65,73.7071,45.403),
        {{33804,TEXT("Small Fledgling Mukkir")}},15,{{-.226,-20.335},{-.156,-20.261}},
        {TEXT("I have been sent by Queen Elysa to seek the aid"),TEXT("Small Mukkir Fledglings and I will reward")},
        TEXT("Excellent! The Queen will be most pleased."),TEXT("You have killed enough Small Mukkir Fledglings")});
    All.Add(FQuest{TEXT("Tusker Guards - Tusker Blight"),TEXT("tuskerg"),TEXT("tuskergkillcount"),
        1,33968,TEXT("Shoichi"),Map(0xda3b,110.636,77.923),{{1629,TEXT("Tusker Guard")}},500,
        {{-64.1,-47.1},{-64.1,-47.4},{-63.8,-48.0},{-63.5,-47.8},{-63.4,-47.5},{-63.6,-47.3},
         {-63.6,-46.9},{-63.8,-46.6},{-63.9,-46.3},{-64.3,-46.6},{-64.1,-46.8},{-63.8,-47.1}},
        {TEXT("If you wish to do the same you must first go"),TEXT("Tusker Guards and I will reward you")},
        TEXT("Excellent, now go contemplate what you have learned"),TEXT("You have killed many Tusker Guards")});
    AppendExchanges(All);
    AppendChains(All);
    ApplyQuestGuides(All);
    return All;
    }();
    return Quests;
}

TConstArrayView<FCollectionSite> CollectionSites()
{
    // ACE landblock_instance, portal destinations and source creatures.
    // Only add sites with a traversable route in the client cell DAT.
    static const FCollectionSite Sites[]={
        // Menhir rubble. Outside is a search area only. Resolve a live
        // entrance by class before routing to any of the wandering portals.
        {11151,11219,TEXT("Tiny Hive Portal"),Map(0x24bd,120.711,155.017),0x028902a5,{110,-20,-30},0x02890108,{80,-100,-78},11037},
        {11152,11221,TEXT("Small Hive Portal"),{-77.6,48.8},0x028a023f,{110,-20,-30},0x028a0103,{111.459,-44.8755,-59.995},11038},
        {11153,11223,TEXT("Simple Hive Portal"),{-77.6,48.8},0x028b026c,{60,-60,-6},0x028b01b0,{87.5122,-138.686,-42},11039},
        // The portal drops into 028c0276 (open air). The first walkable
        // sample under that position is twelve metres below in 028c024a.
        {11154,11225,TEXT("Shallow Hive Portal"),{-77.6,48.8},0x028c024a,{90,-70,-6},0x028c0104,{30,-100,-48},11040},
        {11155,11227,TEXT("New Hive Portal"),{-77.6,48.8},0x028d02e4,{40.4,-40.2,0},0x028d013d,{79.9927,-30,-95.9878},11041},
        {30486,2068,TEXT("Drudge Hideout"),Map(0xa9b3,5.44567,29.4682),0x019e0114,{10,-40,0},0x019e013b,{17.1094,-27.1671,6.005},30490},
        {70028,31374,TEXT("The Fazenda Caves"),Map(0x89bd,15.5763,116.117),0x003402a2,{120,-240,.005},0x00340115,{55.0641,-66.6237,-47.995},70040},
        {11738,23893,TEXT("Gromnie Clan Training Camp"),Map(0xd66b,184.83,82.0361),0x56430381,{30.2209,-71.2641,6.005},0x5643035d,{19.9643,-62.8848,-5.994},11876,{{0x5643034f,{7.9273,-49.5309,-5.994}},{0x56430358,{22.8868,-40.1284,-5.994}},{0x5643027e,{79.1377,-89.3106,-11.994}},{0x56430387,{67.7851,-30.063,-5.994}}}},
        {11835,23893,TEXT("Gromnie Clan Training Camp"),Map(0xd66b,184.83,82.0361),0x56430381,{30.2209,-71.2641,6.005},0x56430281,{89.3326,-77.5651,-11.994},11896,{{0x564302a9,{120.0,-70.0,-11.994}},{0x564302ad,{120.0,-90.0,-11.994}},{0x564302a1,{113.949,-110.386,-11.994}},{0x564302d3,{140.0,-90.0,-11.994}}}},
        {11838,23893,TEXT("Gromnie Clan Training Camp"),Map(0xd66b,184.83,82.0361),0x56430381,{30.2209,-71.2641,6.005},0x56430100,{119.715,-99.4553,-29.994},11899,{{0x5643016d,{138.821,-70.2646,-23.994}},{0x56430124,{140.054,-107.835,-29.994}},{0x56430119,{132.263,-130.726,-29.994}},{0x564301aa,{159.946,-123.921,-23.994}}}},
        {11813,23893,TEXT("Gromnie Clan Training Camp"),Map(0xd66b,184.83,82.0361),0x56430381,{30.2209,-71.2641,6.005},0x56430225,{170.0,-60.0,-17.9935},11886,{{0x56430237,{178.847,-48.3641,-17.9935}},{0x5643023e,{180.729,-69.9067,-17.9935}},{0x5643025a,{185.888,-121.78,-16.8264}},{0x5643025f,{200.076,-66.5099,-17.9935}}}},
        {11833,23893,TEXT("Gromnie Clan Training Camp"),Map(0xd66b,184.83,82.0361),0x56430381,{30.2209,-71.2641,6.005},0x56430100,{121.97,-97.8488,-29.9935},11870,{{0x5643016d,{140.0,-70.0,-23.9935}},{0x5643016f,{138.674,-89.8229,-23.9935}},{0x56430119,{128.491,-128.811,-29.9935}},{0x564301f4,{141.401,-30.4016,-17.9935}}}},
        {5017,5606,TEXT("Folthid Cellar Portal"),Map(0xc174,90.703,129.0),0x13b0333,{60.0,-80.0,0.0},0x13b010e,{126.701,-19.553,-78.0},5025},
        {42121,1307,TEXT("Glenden Wood Dungeon"),Map(0xa0a4,75.6,166.0),0x1e3033d,{161.0,-150.0,0.0},0x1e30349,{20.0,-110.0,6.0077},1240},
        {1436,375,TEXT("Bellig Tower"),Map(0x9395,102.368,65.4781),0x1d401b1,{61.8,-22.45,30.0},0x1d401fa,{57.4031,-30.4081,78.0075},1463},
        {38049,2082,TEXT("Hunter's Leap"),Map(0xa8ac,36.0269,16.3946),0x1c60181,{18.566,0.78,0.0},0x1c60111,{21.9895,-53.2311,-5.9},0},
        {42210,3634,TEXT("Mountain Sewer Portal"),Map(0xe533,179.181,68.6663),0x1910213,{99.986,-198.994,0.0},0x1910151,{116.548,-6.533,-59.995},0},
        {1517,1512,TEXT("Halls of the Helm"),Map(0x8196,74.573,158.331),0x1cc01e5,{70.5,-71.0,12.0},0x1cc0105,{60.7836,-27.4546,-30.0},1465},
        {1518,1512,TEXT("Halls of the Helm"),Map(0x8196,74.573,158.331),0x1cc01e5,{70.5,-71.0,12.0},0x1cc0105,{60.7836,-27.4546,-30.0},1465},
        {2018,1122,TEXT("Trothyr's Rest"),Map(0xc48c,10.2642,72.9759),0x1fd02b5,{88.76,-59.916,12.0},0x1fd0107,{61.9445,-109.383,-18.0},0},
        {2019,1122,TEXT("Trothyr's Rest"),Map(0xc48c,10.2642,72.9759),0x1fd02b5,{88.76,-59.916,12.0},0x1fd0107,{60.0,-110.0,-17.9825},0},
        {8364,8367,TEXT("Mosswart Maze Portal"),Map(0x975f,127.542,171.646),0x2ca0247,{130.0,-220.0,0.0},0x2ca0102,{239.717,-1.593,-5.995},0},
        {8365,8379,TEXT("Banderling Conquest Dungeon"),Map(0xbe5b,99.8725,28.6991),0x2c80258,{330.0,-10.0,0.0},0x2c80118,{21.976,-222.624,-5.9125},0},
        {7886,1547,TEXT("Colier Mine"),Map(0xafc6,102.548,63.3117),0x1ae032c,{76.59,-97.36,0.0},0x1ae0233,{143.515,3.3053,-12.0},0,{},1540,1537},
        {5016,5606,TEXT("Folthid Cellar Portal"),Map(0xc174,90.703,129.0),0x13b0333,{60.0,-80.0,0.0},0x13b010c,{127.215,-12.9852,-78.0},0,{},5015,0},
        {9044,9110,TEXT("Portal to Trial 1"),Map(0xbc11,49,73),0x1f402d2,{170.0,-180.0,0.0},0x1f40101,{3.0901,-169.97,-17.99},9052},
        {9045,9110,TEXT("Portal to Trial 1"),Map(0xbc11,49,73),0x1f402d2,{170.0,-180.0,0.0},0x1f40142,{179.961,-3.4447,-17.99},9054},
        {9043,9110,TEXT("Portal to Trial 1"),Map(0xbc11,49,73),0x1f402d2,{170.0,-180.0,0.0},0x1f40188,{356.176,-169.703,-17.99},9050},
        {9046,9110,TEXT("Portal to Trial 1"),Map(0xbc11,49,73),0x1f402d2,{170.0,-180.0,0.0},0x1f40101,{3.0901,-169.97,-17.99},9052},
        {9076,9106,TEXT("Hieromancers' Halls Portal"),Map(0x1779,180.0,177.849),0x2a90148,{80.0,-240.0,-42.0},0x2a902b1,{78.1066,-130.687,2.332},0},
        {9077,9106,TEXT("Hieromancers' Halls Portal"),Map(0x1779,180.0,177.849),0x2a90148,{80.0,-240.0,-42.0},0x2a902b1,{81.8391,-130.681,2.332},0},
        {9078,9106,TEXT("Hieromancers' Halls Portal"),Map(0x1779,180.0,177.849),0x2a90148,{80.0,-240.0,-42.0},0x2a902b1,{80.029,-127.44,2.332},0},
        {1537,1547,TEXT("Colier Mine"),Map(0xafc6,102.548,63.3117),0x1ae032c,{76.59,-97.36,0.0},0x1ae0273,{183.879,-30.1163,-12.0},0,{},1539,1538},
        {1532,1547,TEXT("Colier Mine"),Map(0xafc6,102.548,63.3117),0x1ae032c,{76.59,-97.36,0.0},0x1ae038f,{47.7745,-90.2968,6.0075},1523},
        {1538,1547,TEXT("Colier Mine"),Map(0xafc6,102.548,63.3117),0x1ae032c,{76.59,-97.36,0.0},0x1ae038f,{47.7745,-90.2968,6.0075},1523},
        {1248,1307,TEXT("Glenden Wood Dungeon"),Map(0xa0a4,75.6,166.0),0x1e3033d,{161.0,-150.0,0.0},0x1e301fc,{11.6683,-30.9658,0.0042},1242},
        {1249,1307,TEXT("Glenden Wood Dungeon"),Map(0xa0a4,75.6,166.0),0x1e3033d,{161.0,-150.0,0.0},0x1e30225,{39.9072,-18.9006,0.0077},1241},
        {1250,1307,TEXT("Glenden Wood Dungeon"),Map(0xa0a4,75.6,166.0),0x1e3033d,{161.0,-150.0,0.0},0x1e30283,{90.296,-59.2987,0.012},1243},
        {38046,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e50105,{79.878,-49.0451,-30.0},0,{},1252,1264},
        {38047,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e50368,{102.496,-72.2049,30.0},0,{},1251,1265},
        {1264,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e50106,{79.7506,-63.7556,-29.9934},1257},
        {1265,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e5023d,{120.0,-90.0,0.0042},1255},
        {1267,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e501e0,{50.0,0.0,0.0055},1256},
        {1266,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e50360,{79.8074,-88.4768,30.0055},1258},
        {1268,1309,TEXT("Green Mire Grave"),Map(0xd85c,176.2,125.0),0x1e5020e,{80.915,-69.263,0.0},0x1e50186,{20.2238,-102.18,-6.0},0,{},1254,1265},
        {22134,0,TEXT("Frest Greelving's Chest"),Map(0xb687,81.988,139.269),0,{},0xb687010c,{81.988,139.269,100.405},0,{},22085},
        {22135,0,TEXT("Frest Greelving's Chest"),Map(0xb687,52.5394,102.069),0,{},0xb6870175,{52.5394,102.069,80.005},0,{},22083},
        {22136,0,TEXT("Frest Greelving's Chest"),Map(0xb687,56.2522,139.068),0,{},0xb687013e,{56.2522,139.068,95.205},0,{},22084},
        // ACE creates the paper with gravity in the hollow roof (015e,
        // Z 259.348). Aim for the table below. The settled cell can change.
        {9063,0,TEXT("Slip of Paper"),Map(0xbc11,77.1274,91.6981),0,{},0xbc110000,{77.1274,91.6981,250.9},0,{},0},
        {6879,0,TEXT("Event - Dryreach Prisoner Belongings"),Map(0xdb77,81.1429,105.185),0,{},0xdb770000,{81.1429,105.185,47.205},0,{},0},
        {1533,0,TEXT("Banderling Raider Guardian"),Map(0xafc6,135.497,59.2485),0,{},0xafc60108,{135.497,59.2485,120.008},1520,{},0},
        {6880,0,TEXT("Tumerok Guard"),Map(0xdb74,97.1879,41.8587),0,{},0xdb740104,{97.1879,41.8587,16.0048},6882,{},0},
        {2193,0,TEXT("Ringoshu the Apple Seller"),Map(0xbe90,157.069,85.0043),0,{},0xbe900102,{157.069,85.0043,23.205},0,{},0},
        {1439,0,TEXT("Suntik"),Map(0x8493,156.642,137.126),0,{},0x84930113,{156.642,137.126,223.205},0},
        {11737,23891,TEXT("Falcon Clan Training Camp"),Map(0xdd81,29.7348,181.432),0x5777040d,{241.9,0.190061,0.005},0x57770410,{237.453,-29.4259,0.005},11875,
            {{0x577703e9,{220.0,-30.0,0.005}},
             {0x57770418,{250.0,-50.0,0.005}},
             {0x57770408,{232.234,-52.4945,0.005}},
             {0x577703df,{210.0,-47.6483,0.005}}}},
        {11763,23895,TEXT("Mask Clan Training Camp"),Map(0xdd6b,34.3643,84.036),0x56440103,{1.14627,-69.928,-41.995},0x56440112,{39.3623,-49.4027,-41.994},11877,
            {{0x5644011f,{59.6843,-77.7158,-35.994}},
             {0x56440123,{60.9288,-99.6574,-35.994}},
             {0x5644012d,{70.7461,-113.013,-35.994}},
             {0x56440130,{83.2519,-60.5029,-35.994}}}},
        {11764,23897,TEXT("Reedshark Clan Training Camp"),Map(0xd46f,77.4747,29.0322),0x577a036c,{140.0,-200.0,0.005},0x577a0352,{133.001,-159.99,-1.10958},11878,
            {{0x577a02cd,{109.897,-161.96,-5.9945}},
             {0x577a0211,{88.6928,-140.06,-17.9945}},
             {0x577a025d,{160.179,-120.236,-20.9945}},
             {0x577a0225,{109.162,-107.721,-17.9945}}}},
        {11789,23899,TEXT("Serpent Clan Training Camp"),Map(0xd67e,182.896,30.2505),0x5778030a,{11.1162,-80.074,6.005},0x5778029a,{4.53543,-50.3837,-5.995},11879,
            {{0x577802bc,{37.8702,-29.595,-5.995}},
             {0x577801fc,{82.5157,-98.7616,-11.995}},
             {0x577802a7,{31.0623,-6.7073,-5.995}},
             {0x577802d9,{67.7261,-28.6583,-5.995}}}},
        {11790,23901,TEXT("Shreth Clan Training Camp"),Map(0xd479,77.4747,29.0322),0x577902e3,{70.0,-90.0,-5.995},0x577902f3,{102.039,-69.1875,-5.9945},11880,
            {{0x57790303,{113.269,-99.6737,-5.9945}},
             {0x57790310,{120.0,-70.0,-5.9945}},
             {0x577902fb,{109.549,-48.3774,-5.9945}},
             {0x57790326,{130.0,-50.0,-5.9945}}}},
        {11836,23891,TEXT("Falcon Clan Training Camp"),Map(0xdd81,29.7348,181.432),0x5777040d,{241.9,0.1901,0.005},0x5777012e,{124.474,-60.1613,-23.995},11897,
            {{0x57770132,{116.635,-100.868,-23.995}},
             {0x577701fe,{78.7801,-37.7748,-17.995}},
             {0x577701f6,{69.9669,-68.8182,-17.995}}}},
        {11839,23891,TEXT("Falcon Clan Training Camp"),Map(0xdd81,29.7348,181.432),0x5777040d,{241.9,0.1901,0.005},0x5777024b,{153.39,-62.9677,-17.995},11900,
            {{0x5777025b,{159.867,-90.0031,-17.995}},
             {0x57770141,{136.83,-67.302,-23.995}},
             {0x5777011e,{109.506,-37.9879,-23.995}}}},
        {11812,23891,TEXT("Falcon Clan Training Camp"),Map(0xdd81,29.7348,181.432),0x5777040d,{241.9,0.1901,0.005},0x57770228,{111.741,-101.133,-17.9945},11885,
            {{0x57770134,{123.838,-117.284,-23.9945}},
             {0x57770397,{139.526,-163.866,0.0055}},
             {0x57770306,{120.059,-150.01,-5.9945}}}},
        {11821,23891,TEXT("Falcon Clan Training Camp"),Map(0xdd81,29.7348,181.432),0x5777040d,{241.9,0.1901,0.005},0x5777024b,{153.1,-56.9249,-17.9945},11869,
            {{0x57770258,{160.186,-81.0356,-17.9945}},
             {0x57770141,{141.399,-67.5714,-23.9945}},
             {0x57770232,{116.472,-80.3287,-17.9945}}}},
        {11822,23891,TEXT("Falcon Clan Training Camp"),Map(0xdd81,29.7348,181.432),0x5777040d,{241.9,0.1901,0.005},0x5777024b,{153.1,-56.9249,-17.9945},11869,
            {{0x57770258,{160.186,-81.0356,-17.9945}},
             {0x57770141,{141.399,-67.5714,-23.9945}},
             {0x57770232,{116.472,-80.3287,-17.9945}}}},
        {11832,23893,TEXT("Gromnie Clan Training Camp"),Map(0xd66b,184.83,82.0361),0x56430381,{30.2209,-71.2641,6.005},0x56430100,{121.97,-97.8488,-29.9935},11870,
            {{0x5643016d,{140.0,-70.0,-23.9935}},
             {0x5643016f,{138.674,-89.8229,-23.9935}},
             {0x56430119,{128.491,-128.811,-29.9935}}}},
        {11835,23895,TEXT("Mask Clan Training Camp"),Map(0xdd6b,34.3643,84.036),0x56440103,{1.1463,-69.928,-41.995},0x564401ec,{132.448,-92.4478,-23.994},11896,
            {{0x56440207,{139.892,-122.568,-23.994}},
             {0x564401fa,{133.272,-153.349,-23.994}},
             {0x5644014f,{157.589,-107.521,-29.994}}}},
        {11838,23895,TEXT("Mask Clan Training Camp"),Map(0xdd6b,34.3643,84.036),0x56440103,{1.1463,-69.928,-41.995},0x5644030c,{109.162,-1.2376,-5.994},11899,
            {{0x5644035e,{147.089,-20.5457,-5.945}},
             {0x56440220,{180.046,-96.9536,-23.994}},
             {0x5644016c,{198.316,-121.997,-29.994}}}},
        {11814,23895,TEXT("Mask Clan Training Camp"),Map(0xdd6b,34.3643,84.036),0x56440103,{1.1463,-69.928,-41.995},0x564402ff,{66.9315,-63.0785,-5.9935},11887,
            {{0x564402fd,{72.9175,-40.4856,-5.9935}},
             {0x5644030a,{86.9994,-46.5685,-5.9935}},
             {0x564402fa,{67.6546,-8.8691,-5.9935}}}},
        {11841,23895,TEXT("Mask Clan Training Camp"),Map(0xdd6b,34.3643,84.036),0x56440103,{1.1463,-69.928,-41.995},0x564402fa,{69.4476,-8.3941,-5.9935},11871,
            {{0x5644031d,{120.0,-100.0,-5.9935}},
             {0x5644030c,{109.295,0.2102,-5.9935}},
             {0x56440335,{131.789,-38.1934,-5.9935}}}},
        {11842,23895,TEXT("Mask Clan Training Camp"),Map(0xdd6b,34.3643,84.036),0x56440103,{1.1463,-69.928,-41.995},0x564402fa,{69.4476,-8.3941,-5.9935},11871,
            {{0x5644031d,{120.0,-100.0,-5.9935}},
             {0x5644030c,{109.295,0.2102,-5.9935}},
             {0x56440335,{131.789,-38.1934,-5.9935}}}},
        {11834,23897,TEXT("Reedshark Clan Training Camp"),Map(0xd46f,77.4747,29.0322),0x577a036c,{140.0,-200.0,0.005},0x577a012a,{110.524,-140.575,-23.9945},11895,
            {{0x577a013e,{129.395,-123.869,-23.9945}},
             {0x577a0147,{151.262,-120.074,-23.9945}},
             {0x577a013d,{126.528,-100.083,-23.9945}}}},
        {11837,23897,TEXT("Reedshark Clan Training Camp"),Map(0xd46f,77.4747,29.0322),0x577a036c,{140.0,-200.0,0.005},0x577a02ea,{119.565,-193.856,-5.995},11898,
            {{0x577a02ee,{120.0,-210.0,-5.995}},
             {0x577a02e6,{124.556,-180.227,-5.995}},
             {0x577a02d4,{105.372,-190.607,-5.995}}}},
        {11815,23897,TEXT("Reedshark Clan Training Camp"),Map(0xd46f,77.4747,29.0322),0x577a036c,{140.0,-200.0,0.005},0x577a031d,{168.592,-121.673,-5.9945},11888,
            {{0x577a0315,{160.0,-110.0,-5.9945}},
             {0x577a032b,{200.111,-110.395,-5.9945}},
             {0x577a031a,{166.216,-92.3585,-5.9945}}}},
        {11861,23897,TEXT("Reedshark Clan Training Camp"),Map(0xd46f,77.4747,29.0322),0x577a036c,{140.0,-200.0,0.005},0x577a030a,{140.216,-192.415,-5.9945},11872,
            {{0x577a02ea,{120.501,-192.313,-5.9945}},
             {0x577a02d1,{110.0,-180.0,-5.9945}},
             {0x577a0310,{150.0,-160.0,-5.9945}}}},
        {11862,23897,TEXT("Reedshark Clan Training Camp"),Map(0xd46f,77.4747,29.0322),0x577a036c,{140.0,-200.0,0.005},0x577a030a,{140.216,-192.415,-5.9945},11872,
            {{0x577a02ea,{120.501,-192.313,-5.9945}},
             {0x577a02d1,{110.0,-180.0,-5.9945}},
             {0x577a0310,{150.0,-160.0,-5.9945}}}},
        {11836,23899,TEXT("Serpent Clan Training Camp"),Map(0xd67e,182.896,30.2505),0x5778030a,{11.1162,-80.074,6.005},0x577801e7,{50.8196,-90.2105,-11.995},11897,
            {{0x57780208,{90.0,-90.0,-11.995}},
             {0x57780206,{90.326,-68.9591,-11.995}},
             {0x5778021e,{99.6451,-114.13,-11.995}}}},
        {11839,23899,TEXT("Serpent Clan Training Camp"),Map(0xd67e,182.896,30.2505),0x5778030a,{11.1162,-80.074,6.005},0x577801e7,{50.0221,-87.0668,-11.995},11900,
            {{0x577801eb,{70.0,-80.0,-11.995}},
             {0x577801f3,{70.0,-100.0,-11.995}},
             {0x5778014a,{100.0,-100.0,-23.995}}}},
        {11816,23899,TEXT("Serpent Clan Training Camp"),Map(0xd67e,182.896,30.2505),0x5778030a,{11.1162,-80.074,6.005},0x57780117,{110.213,-111.947,-29.9945},11889,
            {{0x57780120,{117.987,-138.033,-29.9945}},
             {0x5778011d,{109.997,-157.337,-29.9945}},
             {0x57780131,{137.445,-127.289,-29.9945}}}},
        {11863,23899,TEXT("Serpent Clan Training Camp"),Map(0xd67e,182.896,30.2505),0x5778030a,{11.1162,-80.074,6.005},0x57780103,{101.187,-83.3029,-29.9945},11873,
            {{0x57780117,{108.536,-107.417,-29.9945}},
             {0x577801b7,{140.31,-77.776,-17.945}},
             {0x577801c5,{151.869,-106.582,-15.8598}}}},
        {11864,23899,TEXT("Serpent Clan Training Camp"),Map(0xd67e,182.896,30.2505),0x5778030a,{11.1162,-80.074,6.005},0x57780103,{101.187,-83.3029,-29.9945},11873,
            {{0x57780117,{108.536,-107.417,-29.9945}},
             {0x577801b7,{140.31,-77.776,-17.945}},
             {0x577801c5,{151.869,-106.582,-15.8598}}}},
        {11834,23901,TEXT("Shreth Clan Training Camp"),Map(0xd479,77.4747,29.0322),0x577902e3,{70.0,-90.0,-5.995},0x5779036e,{159.825,-112.746,-5.9945},11895,
            {{0x5779023b,{168.991,-119.665,-23.9945}},
             {0x57790375,{158.386,-147.597,-5.9945}},
             {0x5779038e,{170.0,-137.726,-5.9945}}}},
        {11837,23901,TEXT("Shreth Clan Training Camp"),Map(0xd479,77.4747,29.0322),0x577902e3,{70.0,-90.0,-5.995},0x5779013e,{71.3874,-97.959,-35.9945},11898,
            {{0x57790210,{119.368,-71.0225,-23.9945}},
             {0x57790228,{137.502,-57.6452,-23.9945}},
             {0x57790233,{145.535,-99.1026,-23.9945}}}},
        {11817,23901,TEXT("Shreth Clan Training Camp"),Map(0xd479,77.4747,29.0322),0x577902e3,{70.0,-90.0,-5.995},0x57790141,{81.471,-58.2396,-35.9945},11890,
            {{0x5779010f,{22.1508,-91.553,-41.9945}},
             {0x5779010e,{20.9552,-76.8829,-41.9945}},
             {0x57790161,{110.0,-40.0,-35.9945}}}},
        {11865,23901,TEXT("Shreth Clan Training Camp"),Map(0xd479,77.4747,29.0322),0x577902e3,{70.0,-90.0,-5.995},0x5779013b,{73.1549,-90.1872,-35.9945},11874,
            {{0x577901e3,{89.6331,-73.5756,-23.9945}},
             {0x577901f4,{100.0,-90.0,-23.9945}},
             {0x577901e0,{90.4362,-54.3721,-23.9945}}}},
        {11866,23901,TEXT("Shreth Clan Training Camp"),Map(0xd479,77.4747,29.0322),0x577902e3,{70.0,-90.0,-5.995},0x5779013b,{73.1549,-90.1872,-35.9945},11874,
            {{0x577901e3,{89.6331,-73.5756,-23.9945}},
             {0x577901f4,{100.0,-90.0,-23.9945}},
             {0x577901e0,{90.4362,-54.3721,-23.9945}}}},
        {4793,4933,TEXT("Old Warehouse"),Map(0xc88a,12.0,43.5),0x165015b,{40.0,-20.0,0.0},0x165011f,{21.3888,-68.2701,-12.0},0,{},4790,0},
        {4797,4933,TEXT("Old Warehouse"),Map(0xc88a,12.0,43.5),0x165015b,{40.0,-20.0,0.0},0x1650144,{19.8987,-36.2534,0.0},0,{},4791,4793},
        {5126,4923,TEXT("Water Temple Portal"),Map(0xe33e,122,64.672),0x0168012a,{40,-20,0},0x0168011d,{68.0337,-123.834,-6},0,{},5756,5757},
        {28073,0,TEXT("Burun Fortress"),Map(0xb95f,35.9705,38.66),0,{},0xb95f000a,{35.9705,38.66,7.32125},0},
        // A portal WCID as the objective links a deeper chamber to its approach.
        {28103,28096,TEXT("Hidden Entrance"),Map(0xb961,48.5137,22.3314),0x17d016d,{50.0,-210.0,0.005},0x17d0100,{29.9093,-3.5772,-35.995},0},
        {28102,28103,TEXT("Underway"),Map(0x17d,29.9093,-3.57717),0x17e019e,{40.0,-260.0,0.005},0x17e0123,{40.0535,3.6307,-11.995},0},
        {28100,28102,TEXT("Tunnels"),Map(0x17e,40.0535,3.63072),0x180019e,{40.0,-260.0,0.005},0x1800123,{40.0535,3.6307,-11.995},0},
        {25685,25684,TEXT("Olthoi Chasm"),Map(0xb780,63.2432,59.1481),0x5d4a0342,{70.0,-18.4296,0.005},0x5d4a010b,{65.8904,-20.0602,-65.995},0},
        {25686,25685,TEXT("Shallow Olthoi Chasm"),Map(0x5d4a,65.8904,-20.0602),0x5d4b0146,{84.1436,-0.1,0.005},0x5d4b032f,{259.993,-656.347,48.005},0},
        {25687,25686,TEXT("Deep Olthoi Chasm"),Map(0x5d4b,259.993,-656.347),0x5d4c0251,{-0.07,-74.2,0.005},0x5d4c0108,{210.0,-4.2147,-29.995},0},
        {25688,25687,TEXT("Cavernous Olthoi Chasm"),Map(0x5d4c,210.0,-4.21471),0x5d4d0360,{40.0,-106.0,-12.0},0x5d4d013b,{120.089,-495.744,-47.995},0},
        {28120,28096,TEXT("Hidden Entrance"),Map(0xb961,48.5137,22.3314),0x17d016d,{50.0,-210.0,0.005},0x17d0101,{28.6309,-9.2107,-35.9366},0},
        {28121,28103,TEXT("Underway"),Map(0x17d,29.9093,-3.57717),0x17e019e,{40.0,-260.0,0.005},0x17e0140,{70.0,-80.0,-11.9366},0},
        {28122,28103,TEXT("Underway"),Map(0x17d,29.9093,-3.57717),0x17e019e,{40.0,-260.0,0.005},0x17e0123,{40.0,-3.2928,-11.9366},0},
        {28123,28102,TEXT("Tunnels"),Map(0x17e,40.0535,3.63072),0x180019e,{40.0,-260.0,0.005},0x18001a8,{53.594,-249.853,0.0634},0},
        {28124,28102,TEXT("Tunnels"),Map(0x17e,40.0535,3.63072),0x180019e,{40.0,-260.0,0.005},0x18001bc,{72.7024,-152.342,0.0634},0},
        {28125,28102,TEXT("Tunnels"),Map(0x17e,40.0535,3.63072),0x180019e,{40.0,-260.0,0.005},0x1800111,{10.0,-80.0,-11.9366},0},
        {28126,28102,TEXT("Tunnels"),Map(0x17e,40.0535,3.63072),0x180019e,{40.0,-260.0,0.005},0x1800123,{39.6516,-0.4768,-11.9366},0},
        {28127,28100,TEXT("Halls"),Map(0x180,40.0535,3.63072),0x17f010f,{10.0,-300.0,0.005},0x17f0141,{122.004,-251.873,0.0634},0},
        {28128,28100,TEXT("Halls"),Map(0x180,40.0535,3.63072),0x17f010f,{10.0,-300.0,0.005},0x17f0167,{217.173,-208.486,0.0634},0},
        {28129,28100,TEXT("Halls"),Map(0x180,40.0535,3.63072),0x17f010f,{10.0,-300.0,0.005},0x17f02a8,{65.7297,-217.425,12.0634},0},
        {25691,25684,TEXT("Olthoi Chasm"),Map(0xb780,63.2432,59.1481),0x5d4a0342,{70.0,-18.4296,0.005},0x5d4a0105,{59.6393,-20.6127,-65.921},0},
        {25693,25685,TEXT("Shallow Olthoi Chasm"),Map(0x5d4a,65.8904,-20.0602),0x5d4b0146,{84.1436,-0.1,0.005},0x5d4b032e,{260.87,-649.73,48.079},0},
        {25695,25686,TEXT("Deep Olthoi Chasm"),Map(0x5d4b,259.993,-656.347),0x5d4c0251,{-0.07,-74.2,0.005},0x5d4c0109,{210.81,-9.2612,-29.921},0},
        {25697,25687,TEXT("Cavernous Olthoi Chasm"),Map(0x5d4c,210.0,-4.21471),0x5d4d0360,{40.0,-106.0,-12.0},0x5d4d013a,{120.192,-491.471,-47.921},0},
        {25699,25688,TEXT("Abyssal Olthoi Chasm"),Map(0x5d4d,120.089,-495.744),0x5d4e02ef,{70.0,-18.4296,0.005},0x5d4e0101,{57.52,-69.6381,-59.921},0},
        {32848,32844,TEXT("The Dark Spiral"),Map(0x2993,105.987,53.9843),0xcf055f,{68.4116,-97.5995,0.005},0xcf0101,{147.179,-26.1525,-71.9305},0},
        {27905,28265,TEXT("Watery Grotto"),Map(0xba61,75.8117,131.897),0x17b0154,{70.0,-80.0,0.005},0x17b01db,{53.9324,-169.033,25.2488},0},
        {33987,33985,TEXT("Ancient Caves"),Map(0x1245,92.8098,173.87),0xd10e92,{160.0,-150.0,-2.9108},0xd10f6b,{203.674,-79.9689,-6.0},0},
        {34019,33985,TEXT("Ancient Caves"),Map(0x1245,92.8098,173.87),0xd10e92,{160,-150,-2.91085},0xd110b8,{292.891,-36.917,-6.063},0},
        {34020,34019,TEXT("Deeper Caves"),Map(0xd1,292.891,-36.917),0xd109c7,{160,-150,-14.982},0xd10b34,{232.592,-237.403,-18.063},0},
        {33989,34019,TEXT("Deeper Caves"),Map(0xd1,292.891,-36.917),0xd109c7,{160,-150,-14.982},0xd10937,{136.52,-63.4305,-18.0},0},
        {33988,34020,TEXT("Deepest Caves"),Map(0xd1,232.592,-237.403),0xd102b7,{160,-150,-26.982},0xd1045b,{206.401,-230.48,-30.0},0},
        {37613,0,TEXT("Blight Rat crypt"),Map(0x482f,43.6656,69.3605),0,{},0x482f011f,{43.6656,69.3605,-20.788},37606},
        {80301,0,TEXT("Blight Rat Chest"),Map(0x482f,36,70),0,{},0x482f0111,{36,70,-10.4},0,{},37605,37613},
        {80300,0,TEXT("Blight Lictor"),Map(0x4a2d,147.424,89.2548),0,{},0x4a2d0034,{147.424,89.2548,.0097},37609},
#include "ACEAutoQuestFoundries.inl"
#include "ACEAutoQuestPickups.inl"
        {2031,1121,TEXT("Mite Maze Portal"),Map(0xc6b2,190.3,156.3),0x01f801d4,{6.1,-101.6,0},0x01f801ba,{231.274,-120.043,-5.969},0},
        {2032,1121,TEXT("Mite Maze Portal"),Map(0xc6b2,190.3,156.3),0x01f801d4,{6.1,-101.6,0},0x01f8039a,{96.7816,-123.55,6},0},
        {24033,1121,TEXT("Mite Maze Portal"),Map(0xc6b2,190.3,156.3),0x01f801d4,{6.1,-101.6,0},0x01f801ba,{230.04,-117.459,-5.99},24029},
        {7770,7614,TEXT("Catacombs of the Forgotten Portal"),Map(0xa895,84.1355,15.1586),0x02e602af,{70,-110,0},0x02e601e6,{79.8746,-408.532,-11.974},0},
        {3645,3636,TEXT("A Cave"),Map(0xb59d,68.072,132.13),0x018b0191,{50,-10,0},0x018b0109,{67.6217,-109.169,-17.8339},0},
        {9065,9106,TEXT("Hieromancers' Halls Portal"),Map(0x1779,180,177.849),0x02a90148,{80,-240,-42},0x02a901a2,{103.022,-198.5,-22.1762},0}
    };
    return Sites;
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
    uint32 Input=0;
    if(Q.NPC==42126)
    {
        // The Warden inspects both tiers of four items. ACE accepts the
        // low Band but not 27112, so use the explicitly advertised Bangle.
        switch(Selected.WCID)
        {
            case 27107:case 27109:case 27113:case 27115:Input=Selected.WCID+1;break;
            case 27111:Input=27106;break;
        }
    }
    else if(Q.NPC==11809||Q.NPC==11810||Q.NPC==11811)
    {
        // Reinforced crests earn the identical Assault weapon at the same
        // recruiter. Only original tokens also yield a Special Token.
        switch(Selected.WCID)
        {
            case 11942:Input=11766;break;
            case 11944:Input=11767;break;
            case 11945:Input=11768;break;
            case 11946:Input=11770;break;
        }
    }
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
        Defense={};Patrolling=false;Searched.Reset();BlockedPoints=0;
        SightId=0;DeferredSightings.Reset();
    }
    Phase=Next;WaitingAtSpawn=0;Sent=0;Attempts=0;WaitingForPortal=false;Speaker=0;PortalWCID=0;
    Portals.Detour.Reset();Portals.RetryAt=0;Portals.PendingCorpse=0;Portals.Grid.Destination=0;
    ClosestDistance=MAX_dbl;WalkedSinceProgress=0;
    Walk.Reset();Plan.Reset();Best=MAX_dbl;LastProgress=Now;++Revision;
    Travel={};PortalCell=0;Gallery.Reset();ApproachPlanned=false;Overland=false;RetryPath=0;ExistingGateways.Reset();
    WaitingForGateway=false;TravelStarted=0;Recovering=false;
}

void FRun::EnterPatrol(FVector2D Here,double Now)
{
    SearchPosition=Here;
    if(Patrolling||Phase!=EPhase::Hunt||!Catalog().IsValidIndex(Index))return;
    // A search is a circuit, not a series of independent cross-world trips.
    // Join it within one outdoor landblock of any authored search point.
    const auto& Points=Catalog()[Index].Patrol;
    int32 NearestIndex=INDEX_NONE;
    double Distance=192.;
    for(int I=0;I<Points.Num();++I)
        if(const double D=FVector2D::Distance(Here,Points[I])*240.;D<=Distance){Distance=D;NearestIndex=I;}
    if(NearestIndex==INDEX_NONE)return;
    Patrolling=true;Patrol=NearestIndex;
    Change(Phase,Now);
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
    if(NetworkCell||!Walk||!Intent||Plan.IsEmpty()||Sent||JumpAt||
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
    return StalledSeconds>=(ApproachPlanned?2.5:5.);
}

bool FRun::RetryWalk(const FACEPosition& Player,double Now)
{
    if(!Walk||NetworkCell||Plan.IsEmpty()||WaitingForPortal||WaitingForGateway||
       Sent||JumpAt||uint16(Player.CellId)<1||uint16(Player.CellId)>64||
       (uint32(Player.CellId)>>16)!=Portals.Block)return false;
    const auto Delta=(*Walk-Map(Portals.Block,Player.Location.X,Player.Location.Y))*240.;
    if(Delta.Size()<.45||!Portals.NoteContact(Player.Location+FVector(Delta.GetSafeNormal()*1.25,0),Now))return false;
    // Retain the current leg, exact target, and any pending quest state.
    // Recompute only the way around this contact before trying a fallback.
    Gallery.Reset();Walk.Reset();ApproachPlanned=false;RetryPath=0;
    LastWalkAttempt=StalledSeconds=0;Best=MAX_dbl;++Revision;
    return true;
}

void FRun::Track(uint32 Id,FVector2D At,double Now)
{
    if(SightId==Id&&(!Id||FVector2D::Distance(At,SightPoint)*240.<6.))return;
    SightId=Id;SightPoint=At;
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
    const auto& Points=Catalog()[Index].Patrol;
    if(Points.IsEmpty())return false;
    if(Blocked)
    {
        if(++BlockedPoints>=Points.Num())return false;
    }
    else BlockedPoints=0;
    Searched.Add(Patrol);
    if(Searched.Num()==Points.Num())Searched.Reset();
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
        if(!Run.Gallery.IsEmpty())Profile.SetNumberField(TEXT("waypoint_radius"),.45);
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
    if(Hunt&&!Active)for(const auto& Target:Quest.Targets)
    {
        if(Names.Contains(Target.Name))continue;
        Names.Add(Target.Name);
        auto Primary=MakeShared<FJsonObject>();
        Primary->SetStringField(TEXT("name"),Target.Name);Primary->SetBoolField(TEXT("exact"),true);
        Primary->SetNumberField(TEXT("priority"),99);
        Monsters.Add(MakeShared<FJsonValueObject>(Primary));
    }
    auto Defense=MakeShared<FJsonObject>();
    Defense->SetBoolField(TEXT("default"),true);Defense->SetNumberField(TEXT("priority"),1);
    Monsters.Add(MakeShared<FJsonValueObject>(Defense));
    Profile.SetArrayField(TEXT("monsters"),Monsters);
    Profile.SetStringField(TEXT("combat"),Engage?TEXT("auto"):TEXT("off"));
    Profile.SetBoolField(TEXT("approach"),true);
    Profile.SetNumberField(TEXT("radius"),Hunt?30:6);
    Profile.SetNumberField(TEXT("approach_range"),Hunt?45:6);
}
}

bool FACEAutoQuestState::Checking(double Now) const
{
    // ACE sends individual /myquests rows with no end-of-list marker.
    return Requested>0&&!Unsupported&&Now-Requested<8.&&(Received<Requested||Now-Received<1.);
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
        PendingLink=0;PendingExit.Reset();return;
    }
    if(Broadcast&&Requested>0&&Now-Requested<30.)
    {
        if(Text.Contains(TEXT("\"myquests\" is not currently enabled"))){Unsupported=true;return;}
        if(Text==TEXT("Quest list is empty.")){Stamps.Reset();Received=Now;return;}
        if(Text.Contains(TEXT(" solves ("))&&Text.Len()<4096)
        {
            static const FRegexPattern Row(TEXT("^([^ ]+) - ([0-9]+) solves \\(([0-9]+)\\)\".*\" (-?[0-9]+) ([0-9]+)$"));
            FRegexMatcher Match(Row,Text);
            if(Match.FindNext())
            {
                Received=Now;
                const FString Flag=Match.GetCaptureGroup(1).ToLower();
                static const TSet<FString> Relevant=[]{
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
                    return Keys;
                }();
                if(Flag.StartsWith(TEXT("fachub"))||Relevant.Contains(Flag))
                    Stamps.Add(Flag,FStamp{FCString::Atoi(*Match.GetCaptureGroup(2)),FCString::Atoi(*Match.GetCaptureGroup(4)),
                        FCString::Atoi64(*Match.GetCaptureGroup(3)),FCString::Atoi64(*Match.GetCaptureGroup(5))});
                return;
            }
        }
    }
    if(!Running||Run.Failed||Run.Reward)return;
    const auto& Q=Catalog()[Run.Index];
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

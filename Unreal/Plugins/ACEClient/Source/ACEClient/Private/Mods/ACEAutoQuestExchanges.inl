// ACE world emote awards. The input and output classes identify the
// exchange. Only accept the expected reply from the chosen NPC.
struct FExchangeList
{
    TArray<FQuest>& All;
    uint32 NPC;
    const TCHAR* Contact;
    FVector2D Meeting;

    void Add(const TCHAR* Title,int32 Level,uint32 Item,const TCHAR* Input,uint32 Result,
        const TCHAR* Label,const TCHAR* Reply,TArray<FTarget> Targets={},TArray<FVector2D> Route={},
        const TCHAR* Flag=TEXT("")) const
    {
        const int32 Count=Targets.IsEmpty()?0:1;
        All.Add(FQuest{Title,Flag,{},Level,NPC,Contact,Meeting,
            MoveTemp(Targets),Count,MoveTemp(Route),{},Reply,{},{},{{Item,Input,Result,Label}}});
    }
};

static void AppendExchanges(TArray<FQuest>& All)
{
    const FExchangeList NPC3918{All,3918,TEXT("Collector"),Map(0x9058,111.103,139.002)};
    NPC3918.Add(TEXT("Collector - Drudge Charm for 200 x Pyreal"),1,3669,TEXT("Drudge Charm"),273,TEXT("200 x Pyreal"),TEXT("I really love these trinkets. I wonder what meaning"),
        {{7,TEXT("Drudge Skulker")},{192,TEXT("Drudge Prowler")},{193,TEXT("Drudge Slinker")},{940,TEXT("Drudge Sneaker")},{1464,TEXT("Drudge Robber")},{1631,TEXT("Drudge Servant")},{1632,TEXT("Drudge Slave")},{11989,TEXT("Drudge Vagabond")}},
        {{5.5,-21.1},{5.5,-20.7},{4.0,-20.5},{3.7,-20.5},{3.5,-20.7},{3.7,-20.9},{4.1,-20.8},{4.2,-21.1},{4.6,-21.1},{4.5,-21.5},{4.9,-21.5},{5.1,-21.3}});
    NPC3918.Add(TEXT("Collector - Black Rat Tail for 10 x Stamina Elixir"),1,3681,TEXT("Black Rat Tail"),2470,TEXT("10 x Stamina Elixir"),TEXT("Oooo, this deserves more than a coin reward!"),
        {{218,TEXT("Black Rat")}},
        {{14.4,-29.0},{14.4,-28.7},{14.3,-27.3},{14.5,-26.8},{14.4,-26.5},{14.2,-26.3},{14.8,-26.5},{14.8,-27.1},{14.6,-27.5},{14.8,-27.9},{14.9,-28.2},{14.7,-28.6}});
    NPC3918.Add(TEXT("Collector - Grey Rat Tail for 200 x Pyreal"),1,3683,TEXT("Grey Rat Tail"),273,TEXT("200 x Pyreal"),TEXT("They say grey rat tails are good for the spleen."),
        {{219,TEXT("Grey Rat")}},
        {{39.9,-17.3},{40.1,-17.5},{41.0,-18.1},{41.3,-18.1},{41.2,-17.8},{40.9,-17.7},{40.7,-17.4},{40.6,-17.1},{40.4,-16.8},{40.0,-16.7},{39.8,-16.5},{40.0,-17.0}});
    NPC3918.Add(TEXT("Collector - Red Rat Tail for 10 x Stamina Elixir"),1,3684,TEXT("Red Rat Tail"),2470,TEXT("10 x Stamina Elixir"),TEXT("Red! Very good, you get the Top Rat reward for this!"),
        {{949,TEXT("Red Rat")}},
        {{14.4,-29.0},{14.4,-28.7},{14.3,-27.3},{14.5,-26.8},{14.4,-26.5},{14.2,-26.3},{14.8,-26.5},{14.8,-27.1},{14.6,-27.5},{14.8,-27.9},{14.9,-28.2},{14.7,-28.6}});
    NPC3918.Add(TEXT("Collector - Grey Spine for 10 x Mana Potion"),1,3689,TEXT("Grey Spine"),379,TEXT("10 x Mana Potion"),TEXT("It's a trade then. Here are your potions."),
        {{2564,TEXT("Freshwater Armoredillo")}},
        {{-5.1,4.0},{-4.8,4.3},{-4.7,5.0},{-4.8,5.8},{-4.7,6.2},{-5.0,6.3},{-5.1,6.6},{-5.4,5.9},{-5.1,5.7},{-5.0,5.0},{-5.1,4.7},{-5.3,4.5}});
    NPC3918.Add(TEXT("Collector - Shore Armoredillo Spine for 10 x Mana Potion"),1,3691,TEXT("Shore Armoredillo Spine"),379,TEXT("10 x Mana Potion"),TEXT("Shore Spine, those are pretty good."),
        {{2565,TEXT("Shore Armoredillo")}},
        {{-5.1,4.0},{-4.8,4.3},{-4.7,5.0},{-4.8,5.8},{-4.7,6.2},{-5.0,6.3},{-5.1,6.6},{-5.4,5.9},{-5.1,5.7},{-5.0,5.0},{-5.1,4.7},{-5.3,4.5}});
    NPC3918.Add(TEXT("Collector - Banderling Scalp for 10 x Potion of Healing"),1,3693,TEXT("Banderling Scalp"),377,TEXT("10 x Potion of Healing"),TEXT("Set that on the leather blotter there while I"),
        {{22897,TEXT("Banderling Hierophant")},{22898,TEXT("Banderling Paragon")}},
        {{-64.9,-33.9},{-65.2,-34.0},{-65.4,-34.2},{-65.7,-34.2},{-65.9,-34.5},{-65.9,-34.8},{-66.3,-34.7},{-66.5,-34.9},{-66.5,-35.2},{-65.2,-35.1},{-65.0,-34.8},{-65.2,-34.5}});
    NPC3918.Add(TEXT("Collector - Swamp Stone for 20 x Potion of Healing"),1,3694,TEXT("Swamp Stone"),377,TEXT("20 x Potion of Healing"),TEXT("A rare Swamp Stone. Let's see, the going rate is 20."),
        {{210,TEXT("Mosswart Chief")},{211,TEXT("Mudlurk Mosswart")},{1619,TEXT("Mosswart Shaman")}},
        {{14.4,-29.0},{14.4,-28.7},{14.3,-27.3},{14.5,-26.8},{14.4,-26.5},{14.2,-26.3},{14.8,-26.5},{14.8,-27.1},{14.6,-27.5},{14.8,-27.9},{14.9,-28.2},{14.7,-28.6}});
    NPC3918.Add(TEXT("Collector - Blue Phyntos Wasp Wing for 500 x Pyreal"),1,3699,TEXT("Blue Phyntos Wasp Wing"),273,TEXT("500 x Pyreal"),TEXT("Ah, a blue wasp wing!"),
        {{215,TEXT("Blue Phyntos Wasp")}},
        {{5.5,-21.1},{5.5,-20.7},{4.0,-20.5},{3.7,-20.5},{3.5,-20.7},{3.7,-20.9},{4.1,-20.8},{4.2,-21.1},{4.6,-21.1},{4.5,-21.5},{4.9,-21.5},{5.1,-21.3}});
    NPC3918.Add(TEXT("Collector - Gold Phyntos Wasp Wing for 1000 x Pyreal"),1,3700,TEXT("Gold Phyntos Wasp Wing"),273,TEXT("1000 x Pyreal"),TEXT("These are my favorite and they are hard to find."),
        {{217,TEXT("Gold Phyntos Wasp")}},
        {{20.8,-41.9},{21.5,-41.7},{21.7,-41.3},{22.0,-41.3},{21.7,-42.0},{21.4,-42.0},{21.1,-41.9},{20.8,-42.2},{20.7,-42.6},{20.5,-43.0},{20.4,-43.4},{20.1,-43.6}});
    NPC3918.Add(TEXT("Collector - Green Phyntos Wasp Wing for 400 x Pyreal"),1,3701,TEXT("Green Phyntos Wasp Wing"),273,TEXT("400 x Pyreal"),TEXT("Hold on, I'm getting your money."),
        {{216,TEXT("Green Phyntos Wasp")}},
        {{2.8,-22.5},{2.5,-22.3},{2.2,-22.1},{1.5,-22.5},{1.0,-22.7},{0.8,-22.9},{1.0,-23.1},{1.3,-22.8},{1.7,-22.9},{1.9,-22.6},{2.2,-22.6},{2.3,-22.9}});
    NPC3918.Add(TEXT("Collector - Mire Phyntos Wasp Wing for 600 x Pyreal"),1,3702,TEXT("Mire Phyntos Wasp Wing"),273,TEXT("600 x Pyreal"),TEXT("You found one! I don't see many of these around"),
        {{1622,TEXT("Mire Phyntos Wasp")}},
        {{45.7,-18.3},{45.6,-17.7},{45.7,-17.4},{46.0,-17.0},{46.2,-16.5},{46.5,-16.7},{47.3,-16.5},{47.3,-16.8},{46.9,-16.8},{46.7,-17.0},{46.5,-17.3},{46.2,-17.5}});
    NPC3918.Add(TEXT("Collector - Red Phyntos Wasp Wing for 300 x Pyreal"),1,3703,TEXT("Red Phyntos Wasp Wing"),273,TEXT("300 x Pyreal"),TEXT("I've been seeing a lot of these..."),
        {{12,TEXT("Red Phyntos Wasp")},{12017,TEXT("Red Phyntos Drone")}},
        {{5.5,-21.1},{5.5,-20.7},{4.0,-20.5},{3.7,-20.5},{3.5,-20.7},{3.7,-20.9},{4.1,-20.8},{4.2,-21.1},{4.6,-21.1},{4.5,-21.5},{4.9,-21.5},{5.1,-21.3}});
    NPC3918.Add(TEXT("Collector - Tan Rat Tail for 150 x Pyreal"),1,4133,TEXT("Tan Rat Tail"),273,TEXT("150 x Pyreal"),TEXT("Another tan rat tail..."),
        {{4131,TEXT("Tan Rat")}},
        {{39.9,-17.3},{40.1,-17.5},{41.0,-18.1},{41.3,-18.1},{41.2,-17.8},{40.9,-17.7},{40.7,-17.4},{40.6,-17.1},{40.4,-16.8},{40.0,-16.7},{39.8,-16.5},{40.0,-17.0}});
    NPC3918.Add(TEXT("Collector - Russet Rat Tail for 175 x Pyreal"),1,4134,TEXT("Russet Rat Tail"),273,TEXT("175 x Pyreal"),TEXT("Ah, one russet rat tail..."),
        {{4132,TEXT("Russet Rat")}},
        {{39.9,-17.3},{40.1,-17.5},{41.0,-18.1},{41.3,-18.1},{41.2,-17.8},{40.9,-17.7},{40.7,-17.4},{40.6,-17.1},{40.4,-16.8},{40.0,-16.7},{39.8,-16.5},{40.0,-17.0}});
    NPC3918.Add(TEXT("Collector - Ravener Guts for 6000 x Pyreal"),1,7040,TEXT("Ravener Guts"),273,TEXT("6000 x Pyreal"),TEXT("Right, just set that there and I'll get your reward."),
        {{1610,TEXT("Drudge Ravener")}},
        {{31.1,-25.3},{31.3,-25.7},{31.4,-25.4},{31.8,-25.1},{31.8,-24.8},{31.5,-24.7},{31.7,-24.4},{32.1,-24.5},{32.5,-24.3},{32.7,-24.1},{32.5,-23.9},{31.3,-24.2}});
    NPC3918.Add(TEXT("Collector - Small Lugian Sinew for 2500 x Pyreal"),1,7042,TEXT("Small Lugian Sinew"),273,TEXT("2500 x Pyreal"),TEXT("I take it the lugian didn't need this?"),
        {{24939,TEXT("Gotrok Amploth")},{24943,TEXT("Gotrok Obeloth")}},
        {{14.4,-29.0},{14.4,-28.7},{14.3,-27.3},{14.5,-26.8},{14.4,-26.5},{14.2,-26.3},{14.8,-26.5},{14.8,-27.1},{14.6,-27.5},{14.8,-27.9},{14.9,-28.2},{14.7,-28.6}});
    NPC3918.Add(TEXT("Collector - Large Lugian Sinew for 5000 x Pyreal"),1,7043,TEXT("Large Lugian Sinew"),273,TEXT("5000 x Pyreal"),TEXT("My bowyer customers will be pleased."),
        {{7100,TEXT("Extas Lugian")},{8139,TEXT("Gigas Raider")},{11996,TEXT("Lugian Warlord")},{24494,TEXT("Gotrok Extas")},{24497,TEXT("Gotrok Tiatus")},{24940,TEXT("Gotrok Gigas")},{30901,TEXT("Banished Lugian")}},
        {{45.3,-65.5},{45.6,-65.7},{46.0,-65.8},{46.5,-65.7},{46.8,-65.6},{46.5,-66.0},{46.2,-66.2},{46.0,-66.4},{45.9,-67.0},{45.7,-66.8},{45.6,-66.2},{45.8,-66.0}});
    NPC3918.Add(TEXT("Collector - Sclavus Tongue for 4000 x Pyreal"),1,7046,TEXT("Sclavus Tongue"),273,TEXT("4000 x Pyreal"),TEXT("A sclavus tongue, put it in the jar and I'll get"),
        {{7110,TEXT("Ulu Sclavus")},{7111,TEXT("Faisi Sclavus")},{7112,TEXT("Chomu Sclavus")},{12020,TEXT("Cold One")},{23483,TEXT("Aste Sclavus Lord")},{23484,TEXT("Chomu Sclavus Lord")},{23485,TEXT("Essa Sclavus Lord")},{23486,TEXT("Faisi Sclavus Lord")},{23487,TEXT("Sata Sclavus Lord")},{23488,TEXT("Ulu Sclavus Lord")}},
        {{-45.6,-42.4},{-45.9,-42.1},{-46.1,-41.9},{-46.5,-42.0},{-46.8,-42.2},{-47.0,-42.4},{-47.0,-42.7},{-46.8,-42.9},{-47.0,-43.1},{-47.0,-43.4},{-46.8,-43.6},{-46.6,-43.1}});
    NPC3918.Add(TEXT("Collector - White Phyntos Wasp Wing for 5000 x Pyreal"),1,7603,TEXT("White Phyntos Wasp Wing"),273,TEXT("5000 x Pyreal"),TEXT("White like the snow. So beautiful, but so dangerous."),
        {{7105,TEXT("White Phyntos Wasp")}},
        {{-1.5,26.6},{-1.8,26.6},{-2.0,26.8},{-1.2,27.7},{-0.8,28.0},{-0.3,28.6},{-0.1,28.9},{-0.3,28.1},{-0.5,27.9},{-0.7,27.7},{-1.3,27.3},{-1.4,26.9}});
    NPC3918.Add(TEXT("Collector - Island Armoredillo Spine for 20 x Potion of Healing"),1,8424,TEXT("Island Armoredillo Spine"),377,TEXT("20 x Potion of Healing"),TEXT("Oh wonderful, an Island Spine! These are really"),
        {{7082,TEXT("Island Armoredillo")}},
        {{-5.1,4.0},{-4.8,4.3},{-4.7,5.0},{-4.8,5.8},{-4.7,6.2},{-5.0,6.3},{-5.1,6.6},{-5.4,5.9},{-5.1,5.7},{-5.0,5.0},{-5.1,4.7},{-5.3,4.5}});
    NPC3918.Add(TEXT("Collector - Jungle Phyntos Wasp Wing for 3000 x Pyreal"),1,8426,TEXT("Jungle Phyntos Wasp Wing"),273,TEXT("3000 x Pyreal"),TEXT("Such a pretty looking wing!"),
        {{7183,TEXT("Jungle Phyntos Wasp")}},
        {{-14.8,9.8},{-15.1,9.7},{-15.3,10.0},{-15.7,10.2},{-15.9,10.0},{-16.0,10.5},{-16.4,10.5},{-16.1,10.9},{-15.7,10.9},{-15.4,10.7},{-15.5,10.4},{-14.7,10.1}});
    NPC3918.Add(TEXT("Collector - Muddy Towel for 1000 x Pyreal"),1,10759,TEXT("Muddy Towel"),273,TEXT("1000 x Pyreal"),TEXT("This towel is filthy! But, I can always use a towel."),
        {{200,TEXT("Mud Golem")},{27255,TEXT("Mud Golem Sludge Lord")}},
        {{14.4,-29.0},{14.4,-28.7},{14.3,-27.3},{14.5,-26.8},{14.4,-26.5},{14.2,-26.3},{14.8,-26.5},{14.8,-27.1},{14.6,-27.5},{14.8,-27.9},{14.9,-28.2},{14.7,-28.6}});
    NPC3918.Add(TEXT("Collector - Wet Towel for 1250 x Pyreal"),1,10760,TEXT("Wet Towel"),273,TEXT("1250 x Pyreal"),TEXT("Yes, I take those. Towels are incredibly useful."),
        {{941,TEXT("Water Golem")}},
        {{45.7,-18.3},{45.6,-17.7},{45.7,-17.4},{46.0,-17.0},{46.2,-16.5},{46.5,-16.7},{47.3,-16.5},{47.3,-16.8},{46.9,-16.8},{46.7,-17.0},{46.5,-17.3},{46.2,-17.5}});
    NPC3918.Add(TEXT("Collector - Hoary Armoredillo Spine for 20 x Potion of Healing"),1,22950,TEXT("Hoary Armoredillo Spine"),377,TEXT("20 x Potion of Healing"),TEXT("Oh wonderful, a new spine! These are really useful."),
        {{7084,TEXT("Hoary Armoredillo")}},
        {{45.3,-65.5},{45.6,-65.7},{46.0,-65.8},{46.5,-65.7},{46.8,-65.6},{46.5,-66.0},{46.2,-66.2},{46.0,-66.4},{45.9,-67.0},{45.7,-66.8},{45.6,-66.2},{45.8,-66.0}});
    NPC3918.Add(TEXT("Collector - Plate Armoredillo Spine for 20 x Potion of Healing"),1,22951,TEXT("Plate Armoredillo Spine"),377,TEXT("20 x Potion of Healing"),TEXT("Oh wonderful, a new spine! These are really useful."),
        {{7081,TEXT("Plate Armoredillo")}},
        {{-55.5,2.5},{-55.5,2.8},{-55.4,3.3},{-55.7,3.2},{-56.0,3.3},{-56.3,3.4},{-56.2,3.0},{-56.5,3.0},{-56.4,2.7},{-56.4,2.4},{-56.1,2.6},{-55.9,2.8}});
    NPC3918.Add(TEXT("Collector - Basalt Blade for Obsidian Axe"),1,23538,TEXT("Basalt Blade"),23535,TEXT("Obsidian Axe"),TEXT("Hrm, this is rather fascinating!"),
        {{11994,TEXT("Basalt Golem")}},
        {{-7.0,22.0},{-6.9,22.4},{-6.8,23.0},{-6.8,23.6},{-7.0,23.3},{-7.4,23.3},{-7.7,23.2},{-8.0,23.1},{-7.5,23.0},{-7.6,22.7},{-7.3,22.6},{-7.3,22.3}});
    NPC3918.Add(TEXT("Collector - Banderling Savage Arm for Bludgeoning Sword"),1,24829,TEXT("Banderling Savage Arm"),25546,TEXT("Bludgeoning Sword"),TEXT("This is a fine specimen. Hmm, let me think a"),
        {{24276,TEXT("Banderling Savage")},{36819,TEXT("Banderling Savage")}},
        {{-72.9,-59.4},{-73.1,-59.8},{-73.2,-60.1},{-73.0,-60.3},{-73.0,-60.7},{-73.0,-61.0},{-73.5,-60.3},{-74.2,-59.9},{-74.6,-59.9},{-74.0,-59.5},{-73.7,-59.3},{-73.6,-59.9}});
    NPC3918.Add(TEXT("Collector - Banderling Aggressor Scalp for Aggressor Token"),1,24831,TEXT("Banderling Aggressor Scalp"),25535,TEXT("Aggressor Token"),TEXT("The scalps of these Banderlings are fairly large"),
        {{24274,TEXT("Banderling Aggressor")},{36816,TEXT("Banderling Aggressor")}},
        {{-72.9,-59.4},{-73.1,-59.8},{-73.2,-60.1},{-73.0,-60.3},{-73.0,-60.7},{-73.0,-61.0},{-73.5,-60.3},{-74.2,-59.9},{-74.6,-59.9},{-74.0,-59.5},{-73.7,-59.3},{-73.6,-59.9}});
    NPC3918.Add(TEXT("Collector - Banderling Antagonist Scalp for Antagonist Token"),1,24832,TEXT("Banderling Antagonist Scalp"),25536,TEXT("Antagonist Token"),TEXT("The scalps of these Banderlings are fairly large"),
        {{24275,TEXT("Banderling Antagonist")}},
        {{-55.5,2.5},{-55.5,2.8},{-55.4,3.3},{-55.7,3.2},{-56.0,3.3},{-56.3,3.4},{-56.2,3.0},{-56.5,3.0},{-56.4,2.7},{-56.4,2.4},{-56.1,2.6},{-55.9,2.8}});
    NPC3918.Add(TEXT("Collector - Banderling Predator Scalp for Predator Token"),1,24833,TEXT("Banderling Predator Scalp"),25537,TEXT("Predator Token"),TEXT("The scalps of these Banderlings are fairly large"),
        {{23478,TEXT("Banderling Predator")},{36818,TEXT("Banderling Predator")}},
        {{-72.9,-59.4},{-73.1,-59.8},{-73.2,-60.1},{-73.0,-60.3},{-73.0,-60.7},{-73.0,-61.0},{-73.5,-60.3},{-74.2,-59.9},{-74.6,-59.9},{-74.0,-59.5},{-73.7,-59.3},{-73.6,-59.9}});
    NPC3918.Add(TEXT("Collector - Banderling Slayer Scalp for Slayer Token"),1,24834,TEXT("Banderling Slayer Scalp"),25538,TEXT("Slayer Token"),TEXT("The scalps of these Banderlings are fairly large"),
        {{24277,TEXT("Banderling Slayer")}},
        {{-55.5,2.5},{-55.5,2.8},{-55.4,3.3},{-55.7,3.2},{-56.0,3.3},{-56.3,3.4},{-56.2,3.0},{-56.5,3.0},{-56.4,2.7},{-56.4,2.4},{-56.1,2.6},{-55.9,2.8}});
    NPC3918.Add(TEXT("Collector - Bloodletter Drudge Charm for Bloodletter Charm Necklace"),1,24835,TEXT("Bloodletter Drudge Charm"),25539,TEXT("Bloodletter Charm Necklace"),TEXT("If you had told me a few years ago that we'd"),
        {{23480,TEXT("Drudge Bloodletter")},{36822,TEXT("Drudge Bloodletter")}},
        {{-72.9,-59.4},{-73.1,-59.8},{-73.2,-60.1},{-73.0,-60.3},{-73.0,-60.7},{-73.0,-61.0},{-73.5,-60.3},{-74.2,-59.9},{-74.6,-59.9},{-74.0,-59.5},{-73.7,-59.3},{-73.6,-59.9}});
    NPC3918.Add(TEXT("Collector - Cabalist Drudge Charm for Cabalist Charm Necklace"),1,24836,TEXT("Cabalist Drudge Charm"),25540,TEXT("Cabalist Charm Necklace"),TEXT("If you had told me a few years ago that we'd"),
        {{24278,TEXT("Drudge Cabalist")},{36823,TEXT("Drudge Cabalist")}},
        {{-72.9,-59.4},{-73.1,-59.8},{-73.2,-60.1},{-73.0,-60.3},{-73.0,-60.7},{-73.0,-61.0},{-73.5,-60.3},{-74.2,-59.9},{-74.6,-59.9},{-74.0,-59.5},{-73.7,-59.3},{-73.6,-59.9}});
    NPC3918.Add(TEXT("Collector - Gloom Drudge Charm for Trade Note (50,000)"),1,24837,TEXT("Gloom Drudge Charm"),2626,TEXT("Trade Note (50,000)"),TEXT("I've seen more and more of these coming in lately."),
        {{24279,TEXT("Gloom Drudge")}},
        {{-55.3,-13.1},{-55.3,-12.8},{-55.3,-12.1},{-55.2,-11.7},{-55.3,-11.4},{-55.3,-11.0},{-55.5,-10.7},{-55.7,-10.9},{-55.6,-12.0},{-55.5,-12.3},{-55.5,-12.6},{-55.6,-12.9}});
    NPC3918.Add(TEXT("Collector - Murk Drudge Charm for 2 x Trade Note (10,000)"),1,24838,TEXT("Murk Drudge Charm"),2625,TEXT("2 x Trade Note (10,000)"),TEXT("I've seen more and more of these coming in lately."),
        {{24280,TEXT("Murk Drudge")}},
        {{-55.3,-13.1},{-55.3,-12.8},{-55.3,-12.1},{-55.2,-11.7},{-55.3,-11.4},{-55.3,-11.0},{-55.5,-10.7},{-55.7,-10.9},{-55.6,-12.0},{-55.5,-12.3},{-55.5,-12.6},{-55.6,-12.9}});
    NPC3918.Add(TEXT("Collector - Mystic Drudge Charm for Trade Note (50,000)"),1,24839,TEXT("Mystic Drudge Charm"),2626,TEXT("Trade Note (50,000)"),TEXT("I've seen more and more of these coming in lately."),
        {{24281,TEXT("Drudge Mystic")}},
        {{-55.3,-13.1},{-55.3,-12.8},{-55.3,-12.1},{-55.2,-11.7},{-55.3,-11.4},{-55.3,-11.0},{-55.5,-10.7},{-55.7,-10.9},{-55.6,-12.0},{-55.5,-12.3},{-55.5,-12.6},{-55.6,-12.9}});
    NPC3918.Add(TEXT("Collector - Peerless Drudge Charm for Peerless Drudge Charm Necklace"),1,24840,TEXT("Peerless Drudge Charm"),25541,TEXT("Peerless Drudge Charm Necklace"),TEXT("If you had told me a few years ago that we'd"),
        {{24282,TEXT("Peerless Drudge")},{36825,TEXT("Peerless Drudge")}},
        {{-72.9,-59.4},{-73.1,-59.8},{-73.2,-60.1},{-73.0,-60.3},{-73.0,-60.7},{-73.0,-61.0},{-73.5,-60.3},{-74.2,-59.9},{-74.6,-59.9},{-74.0,-59.5},{-73.7,-59.3},{-73.6,-59.9}});
    NPC3918.Add(TEXT("Collector - Sage Drudge Charm for Trade Note (50,000)"),1,24841,TEXT("Sage Drudge Charm"),2626,TEXT("Trade Note (50,000)"),TEXT("I've seen more and more of these coming in lately."),
        {{24283,TEXT("Drudge Sage")}},
        {{-55.3,-13.1},{-55.3,-12.8},{-55.3,-12.1},{-55.2,-11.7},{-55.3,-11.4},{-55.3,-11.0},{-55.5,-10.7},{-55.7,-10.9},{-55.6,-12.0},{-55.5,-12.3},{-55.5,-12.6},{-55.6,-12.9}});
    NPC3918.Add(TEXT("Collector - Telumiat Hollow Minion Essence for Potion of Endless Vigor"),1,24842,TEXT("Telumiat Hollow Minion Essence"),25544,TEXT("Potion of Endless Vigor"),TEXT("Foul stuff this, but it has a rare quality that"),
        {{23555,TEXT("Telumiat Hollow Minion")}},
        {{-60.3,-63.4},{-60.5,-63.7},{-60.4,-64.0},{-61.0,-63.8},{-61.3,-63.7},{-61.6,-63.7},{-61.9,-63.4},{-61.8,-63.1},{-61.3,-62.5},{-61.2,-62.9},{-61.4,-63.1},{-60.9,-63.4}});
    NPC3918.Add(TEXT("Collector - Essence of a Phantasm for Potion of Destiny's Wind"),1,24853,TEXT("Essence of a Phantasm"),25543,TEXT("Potion of Destiny's Wind"),TEXT("Where this comes from and how it gets left behind"),
        {{24325,TEXT("Phantasm")}},
        {{-45.6,-42.4},{-45.9,-42.1},{-46.1,-41.9},{-46.5,-42.0},{-46.8,-42.2},{-47.0,-42.4},{-47.0,-42.7},{-46.8,-42.9},{-47.0,-43.1},{-47.0,-43.4},{-46.8,-43.6},{-46.6,-43.1}});
    NPC3918.Add(TEXT("Collector - Aluvian Leg for 10000 x Pyreal"),1,28732,TEXT("Aluvian Leg"),273,TEXT("10000 x Pyreal"),TEXT("Well, that's nice and disgusting."),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Gharu'ndim Arm for 10000 x Pyreal"),1,28733,TEXT("Gharu'ndim Arm"),273,TEXT("10000 x Pyreal"),TEXT("Looks like one of the Bloodless found his way into"),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Sho Brain for 10000 x Pyreal"),1,28734,TEXT("Sho Brain"),273,TEXT("10000 x Pyreal"),TEXT("Oh dear."),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Viamontian Torso for 10000 x Pyreal"),1,28735,TEXT("Viamontian Torso"),273,TEXT("10000 x Pyreal"),TEXT("Hey, I think I know this guy."),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Penguin Wing for 10000 x Pyreal"),1,28736,TEXT("Penguin Wing"),273,TEXT("10000 x Pyreal"),TEXT("Well, I suppose now we know which one wins in a"),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Rusty Lugian Axe for 10000 x Pyreal"),1,28737,TEXT("Rusty Lugian Axe"),273,TEXT("10000 x Pyreal"),TEXT("As much as I support the Viamontian ideal, I still"),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Half-Digested Virindi Mask for 10000 x Pyreal"),1,28738,TEXT("Half-Digested Virindi Mask"),273,TEXT("10000 x Pyreal"),TEXT("Virindi? Here? That's odd."),
        {{28637,TEXT("Ravenous Eater")},{32314,TEXT("Engorged Eater")},{32315,TEXT("Famished Eater")},{32316,TEXT("Eater")}},
        {{29.351,28.933},{29.133,29.373},{25.727,30.345},{25.512,30.09},{25.38,30.785},{25.804,31.408},{27.696,31.677},{27.848,31.489},{28.122,31.595},{27.937,31.914},{29.49,32.189},{29.392,29.46}});
    NPC3918.Add(TEXT("Collector - Brown Rat Tail for 250 x Pyreal"),1,3682,TEXT("Brown Rat Tail"),273,TEXT("250 x Pyreal"),TEXT("Brown, not bad. I'll get your money."));
    NPC3918.Add(TEXT("Collector - White Rat Tail for 100 x Pyreal"),1,3685,TEXT("White Rat Tail"),273,TEXT("100 x Pyreal"),TEXT("Hold on, I'm getting your money."));
    NPC3918.Add(TEXT("Collector - Identification Plate for 10000 x Pyreal"),100,28731,TEXT("Identification Plate"),273,TEXT("10000 x Pyreal"),TEXT("What in the world? Where did this thing come from?"));
    const FExchangeList NPC3924{All,3924,TEXT("Wing Collector"),Map(0xda3b,104.606,88.639)};
    NPC3924.Add(TEXT("Wing Collector - Blue Phyntos Wasp Wing for 1000 x Pyreal"),1,3699,TEXT("Blue Phyntos Wasp Wing"),273,TEXT("1000 x Pyreal"),TEXT("Good, blue is my favorite color."),
        {{215,TEXT("Blue Phyntos Wasp")}},
        {{73.6,-41.0},{73.2,-40.9},{72.9,-40.8},{72.9,-40.4},{73.1,-40.2},{72.9,-40.0},{72.8,-39.6},{73.2,-39.6},{73.5,-39.7},{73.7,-39.9},{73.7,-40.2},{73.5,-40.6}});
    NPC3924.Add(TEXT("Wing Collector - Gold Phyntos Wasp Wing for 2000 x Pyreal"),1,3700,TEXT("Gold Phyntos Wasp Wing"),273,TEXT("2000 x Pyreal"),TEXT("This will make a great addition to my collection."),
        {{217,TEXT("Gold Phyntos Wasp")}},
        {{72.0,-55.3},{71.8,-55.6},{71.4,-55.9},{71.2,-56.4},{70.6,-56.9},{70.8,-56.5},{70.7,-56.2},{70.1,-56.0},{70.2,-55.6},{70.6,-55.9},{70.9,-55.8},{71.2,-55.7}});
    NPC3924.Add(TEXT("Wing Collector - Mire Phyntos Wasp Wing for 1250 x Pyreal"),1,3702,TEXT("Mire Phyntos Wasp Wing"),273,TEXT("1250 x Pyreal"),TEXT("Oooo, look at the colors!"),
        {{1622,TEXT("Mire Phyntos Wasp")}},
        {{73.6,-41.0},{73.2,-40.9},{72.9,-40.8},{72.9,-40.4},{73.1,-40.2},{72.9,-40.0},{72.8,-39.6},{73.2,-39.6},{73.5,-39.7},{73.7,-39.9},{73.7,-40.2},{73.5,-40.6}});
    NPC3924.Add(TEXT("Wing Collector - Red Phyntos Wasp Wing for 600 x Pyreal"),1,3703,TEXT("Red Phyntos Wasp Wing"),273,TEXT("600 x Pyreal"),TEXT("Ah, a delicate red with a translucent mottling..."),
        {{12,TEXT("Red Phyntos Wasp")},{12017,TEXT("Red Phyntos Drone")}},
        {{73.6,-41.0},{73.2,-40.9},{72.9,-40.8},{72.9,-40.4},{73.1,-40.2},{72.9,-40.0},{72.8,-39.6},{73.2,-39.6},{73.5,-39.7},{73.7,-39.9},{73.7,-40.2},{73.5,-40.6}});
    NPC3924.Add(TEXT("Wing Collector - White Phyntos Wasp Wing for Trade Note (10,000)"),1,7603,TEXT("White Phyntos Wasp Wing"),2625,TEXT("Trade Note (10,000)"),TEXT("This will be the prize of my collection!"),
        {{7105,TEXT("White Phyntos Wasp")}},
        {{69.5,-60.5},{69.6,-60.9},{69.8,-61.1},{70.1,-61.2},{70.4,-61.2},{70.6,-61.4},{70.2,-61.6},{70.0,-61.8},{69.7,-62.0},{69.6,-61.6},{69.3,-61.6},{69.4,-61.3}});
    NPC3924.Add(TEXT("Wing Collector - Jungle Phyntos Wasp Wing for 6000 x Pyreal"),1,8426,TEXT("Jungle Phyntos Wasp Wing"),273,TEXT("6000 x Pyreal"),TEXT("I don't know about you, but I enjoy collecting wasp"),
        {{7183,TEXT("Jungle Phyntos Wasp")}},
        {{67.3,-79.4},{68.4,-80.1},{68.9,-80.3},{68.7,-80.5},{68.5,-81.0},{67.8,-81.3},{68.2,-80.4},{67.6,-80.5},{67.5,-80.2},{67.0,-80.2},{67.0,-79.8},{66.7,-79.4}});
    NPC3924.Add(TEXT("Wing Collector - Ash Gromnie Wings for Dusky Winged Coat"),1,28211,TEXT("Ash Gromnie Wings"),28147,TEXT("Dusky Winged Coat"),TEXT("I usually only deal with wasp wings, but these are"),
        {{23551,TEXT("Adolescent Ash Gromnie")}},
        {{-64.8,-36.4},{-64.8,-35.9},{-65.0,-35.7},{-64.8,-35.4},{-65.3,-35.3},{-65.6,-35.4},{-65.3,-35.6},{-65.3,-35.9},{-65.1,-36.1},{-65.1,-36.4},{-65.4,-36.5},{-65.1,-36.7}});
    NPC3924.Add(TEXT("Wing Collector - Azure Gromnie Wings for Turquoise Winged Helmet"),1,28212,TEXT("Azure Gromnie Wings"),28150,TEXT("Turquoise Winged Helmet"),TEXT("I usually only deal with wasp wings, but these are"),
        {{23552,TEXT("Adolescent Azure Gromnie")}},
        {{-64.8,-36.4},{-64.8,-35.9},{-65.0,-35.7},{-64.8,-35.4},{-65.3,-35.3},{-65.6,-35.4},{-65.3,-35.6},{-65.3,-35.9},{-65.1,-36.1},{-65.1,-36.4},{-65.4,-36.5},{-65.1,-36.7}});
    NPC3924.Add(TEXT("Wing Collector - Ivory Gromnie Wings for Lustrous Winged Leggings"),1,28213,TEXT("Ivory Gromnie Wings"),28153,TEXT("Lustrous Winged Leggings"),TEXT("I usually only deal with wasp wings, but these are"),
        {{23553,TEXT("Adolescent Ivory Gromnie")}},
        {{-64.8,-36.4},{-64.8,-35.9},{-65.0,-35.7},{-64.8,-35.4},{-65.3,-35.3},{-65.6,-35.4},{-65.3,-35.6},{-65.3,-35.9},{-65.1,-36.1},{-65.1,-36.4},{-65.4,-36.5},{-65.1,-36.7}});
    NPC3924.Add(TEXT("Wing Collector - Rust Gromnie Wings for Ruddy Winged Boots"),1,28214,TEXT("Rust Gromnie Wings"),28143,TEXT("Ruddy Winged Boots"),TEXT("I usually only deal with wasp wings, but these are"),
        {{23554,TEXT("Adolescent Rust Gromnie")}},
        {{-64.8,-36.4},{-64.8,-35.9},{-65.0,-35.7},{-64.8,-35.4},{-65.3,-35.3},{-65.6,-35.4},{-65.3,-35.6},{-65.3,-35.9},{-65.1,-36.1},{-65.1,-36.4},{-65.4,-36.5},{-65.1,-36.7}});
    const FExchangeList NPC3926{All,3926,TEXT("Ivory Crafter"),Map(0x1134,66.2035,80.434)};
    NPC3926.Add(TEXT("Ivory Crafter - Skeleton's Skull for 10 x Potion of Healing"),1,3687,TEXT("Skeleton's Skull"),377,TEXT("10 x Potion of Healing"),TEXT("I hope you don't think me macabre for collecting"),
        {{7121,TEXT("Skeleton Bone Lord")},{7122,TEXT("Great Skeleton")},{7179,TEXT("Relic Bones")},{7334,TEXT("Skeleton Bone Knight")},{12026,TEXT("Dark Myrmidon")},{24313,TEXT("Armored Skeleton")},{24314,TEXT("Skeletal Champion")},{36855,TEXT("Armored Skeleton")},{36856,TEXT("Skeletal Champion")},{36858,TEXT("Great Skeleton")}},
        {{-60.0,-47.9},{-59.8,-48.2},{-59.5,-48.2},{-59.0,-48.3},{-58.5,-48.4},{-58.3,-48.1},{-58.1,-47.9},{-58.6,-48.1},{-58.7,-47.8},{-58.7,-47.4},{-59.0,-47.9},{-59.3,-47.9}});
    NPC3926.Add(TEXT("Ivory Crafter - Undead Thighbone for 3000 x Pyreal"),1,7041,TEXT("Undead Thighbone"),273,TEXT("3000 x Pyreal"),TEXT("A thighbone... hmmm, not a Dark Revenant, but I can"),
        {{619,TEXT("Revenant")}},
        {{-52.0,26.8},{-52.0,27.1},{-52.4,27.3},{-52.8,27.7},{-52.7,28.0},{-52.4,27.9},{-52.1,27.7},{-52.1,27.4},{-51.7,27.3},{-51.3,27.3},{-51.1,27.0},{-51.5,27.0}});
    NPC3926.Add(TEXT("Ivory Crafter - Dark Revenant Thighbone for Trade Note (50,000)"),1,7045,TEXT("Dark Revenant Thighbone"),2626,TEXT("Trade Note (50,000)"),TEXT("Aha! A Dark Revenant thighbone, quite exceptional!"),
        {{7124,TEXT("Dark Magus")},{12037,TEXT("Dark Sorcerer")},{24320,TEXT("Great Revenant")},{24325,TEXT("Phantasm")}},
        {{-76.2,-49.7},{-75.4,-50.3},{-75.4,-49.8},{-75.7,-49.4},{-75.4,-49.1},{-75.5,-48.4},{-75.6,-48.1},{-75.8,-47.9},{-75.9,-48.5},{-76.3,-48.6},{-75.9,-49.0},{-76.3,-49.3}});
    NPC3926.Add(TEXT("Ivory Crafter - Niffis Pearl for 3000 x Pyreal"),1,10705,TEXT("Niffis Pearl"),273,TEXT("3000 x Pyreal"),TEXT("Oh, what a beautiful niffis orb! You deserve a"),
        {{7987,TEXT("Opor Niffis")}},
        {{-34.6,-86.6},{-34.4,-86.3},{-34.3,-86.6},{-34.1,-87.0},{-33.9,-87.4},{-34.4,-87.8},{-34.5,-87.4},{-34.4,-87.1},{-34.6,-86.9}});
    NPC3926.Add(TEXT("Ivory Crafter - Grievver Tibia for 7000 x Pyreal"),1,19476,TEXT("Grievver Tibia"),273,TEXT("7000 x Pyreal"),TEXT("Tibia from a grievver if I am not mistaken."),
        {{7979,TEXT("Virulent Grievver")}},
        {{13.6,-59.3},{14.0,-59.0},{14.4,-58.3},{14.5,-58.0},{14.8,-58.0},{14.7,-58.3},{14.9,-58.6},{15.2,-58.7},{15.5,-58.7},{15.0,-59.0},{14.7,-59.2},{14.3,-59.1}});
    NPC3926.Add(TEXT("Ivory Crafter - Undead Femur bone for 5000 x Pyreal"),1,19477,TEXT("Undead Femur bone"),273,TEXT("5000 x Pyreal"),TEXT("Well Done! I expect the Lich didn't give this"),
        {{1630,TEXT("Lich Lord")}},
        {{29.6,-23.8},{29.8,-23.6},{30.0,-23.3},{30.3,-23.3},{30.5,-23.1},{30.8,-23.0},{31.4,-23.2},{31.2,-23.4},{31.0,-23.2},{30.7,-23.4},{30.8,-23.7},{30.3,-23.6}});
    NPC3926.Add(TEXT("Ivory Crafter - Sharp Tusker Slave Tusk for Trade Note (5,000)"),1,19478,TEXT("Sharp Tusker Slave Tusk"),2624,TEXT("Trade Note (5,000)"),TEXT("A Tusker Slave tusk. You can't use these on the"),
        {{1628,TEXT("Tusker Slave")}},
        {{-32.5,-80.9},{-32.1,-80.9},{-31.8,-80.4},{-31.5,-80.3},{-31.2,-80.2},{-30.5,-80.5},{-30.8,-80.2},{-31.1,-79.8},{-31.3,-79.6},{-31.5,-79.8},{-31.9,-80.1},{-32.1,-80.5}});
    NPC3926.Add(TEXT("Ivory Crafter - Bloodthirsty Monouga Idol for Trade Note (50,000)"),1,24843,TEXT("Bloodthirsty Monouga Idol"),2626,TEXT("Trade Note (50,000)"),TEXT("This is a nice find. I have a friend that would"),
        {{24287,TEXT("Bloodthirsty Monouga")},{36840,TEXT("Bloodthirsty Monouga")}},
        {{-67.7,-10.2},{-67.4,-10.2},{-67.1,-10.4},{-66.7,-10.3},{-67.0,-10.1},{-67.5,-9.7},{-67.8,-9.4},{-68.1,-9.2},{-68.6,-9.3},{-68.3,-9.6},{-68.0,-9.8},{-67.7,-9.9}});
    NPC3926.Add(TEXT("Ivory Crafter - Merciless Monouga Idol for Trade Note (50,000)"),1,24845,TEXT("Merciless Monouga Idol"),2626,TEXT("Trade Note (50,000)"),TEXT("This is a nice find. I have a friend that would"),
        {{24291,TEXT("Merciless Monouga")},{36843,TEXT("Merciless Monouga")}},
        {{-67.7,-10.2},{-67.4,-10.2},{-67.1,-10.4},{-66.7,-10.3},{-67.0,-10.1},{-67.5,-9.7},{-67.8,-9.4},{-68.1,-9.2},{-68.6,-9.3},{-68.3,-9.6},{-68.0,-9.8},{-67.7,-9.9}});
    const FExchangeList NPC4213{All,4213,TEXT("Leather Crafter"),Map(0x5b9c,125.283,136.667)};
    NPC4213.Add(TEXT("Leather Crafter - Large Armoredillo Hide for Armoredillo Hide Coat"),1,4234,TEXT("Large Armoredillo Hide"),4224,TEXT("Armoredillo Hide Coat"),TEXT("Here you go!"),
        {{7084,TEXT("Hoary Armoredillo")}},
        {{-10.2,22.1},{-9.9,22.1},{-9.6,22.1},{-9.1,22.2},{-8.9,22.4},{-8.7,22.2},{-8.4,22.4},{-8.3,22.1},{-8.7,21.8},{-9.0,21.9},{-9.8,21.5},{-10.1,21.8}});
    NPC4213.Add(TEXT("Leather Crafter - Thin Gromnie Hide for Gromnie Hide Gauntlets"),1,4235,TEXT("Thin Gromnie Hide"),28148,TEXT("Gromnie Hide Gauntlets"),TEXT("Here you go!"),
        {{23552,TEXT("Adolescent Azure Gromnie")}},
        {{-65.6,-32.2},{-65.9,-32.1},{-66.2,-31.9},{-66.8,-32.2},{-66.6,-32.5},{-66.4,-32.7},{-66.1,-33.0},{-66.1,-32.7},{-66.1,-32.4},{-65.8,-32.5},{-65.7,-32.8},{-65.4,-32.5}});
    NPC4213.Add(TEXT("Leather Crafter - Ivory Gromnie Hide for Gromnie Hide Helmet"),1,4236,TEXT("Ivory Gromnie Hide"),28149,TEXT("Gromnie Hide Helmet"),TEXT("Here you go!"),
        {{23553,TEXT("Adolescent Ivory Gromnie")}},
        {{-65.6,-32.2},{-65.9,-32.1},{-66.2,-31.9},{-66.8,-32.2},{-66.6,-32.5},{-66.4,-32.7},{-66.1,-33.0},{-66.1,-32.7},{-66.1,-32.4},{-65.8,-32.5},{-65.7,-32.8},{-65.4,-32.5}});
    NPC4213.Add(TEXT("Leather Crafter - Thick Gromnie Hide for Gromnie Hide Coat"),1,4237,TEXT("Thick Gromnie Hide"),28146,TEXT("Gromnie Hide Coat"),TEXT("Here you go!"),
        {{1616,TEXT("Swamp Gromnie")}},
        {{45.7,-17.4},{45.6,-17.7},{46.2,-17.5},{46.5,-17.3},{46.7,-17.0},{47.3,-16.8},{47.6,-16.9},{47.3,-16.5},{46.9,-16.8},{46.5,-16.7},{46.2,-16.5},{46.0,-17.0}});
    NPC4213.Add(TEXT("Leather Crafter - Small Reedshark Hide for Reedshark Hide Greaves"),1,4238,TEXT("Small Reedshark Hide"),4228,TEXT("Reedshark Hide Greaves"),TEXT("Here you go!"),
        {{223,TEXT("Reedshark Pup")}},
        {{30.0,35.1},{30.0,35.6},{30.8,35.7},{31.1,35.8},{31.0,35.5},{31.0,35.1},{31.3,34.8},{31.2,34.5},{31.1,34.2},{30.8,34.6},{30.2,34.3},{30.2,34.6}});
    NPC4213.Add(TEXT("Leather Crafter - Reedshark Hide for Reedshark Hide Leggings"),1,4239,TEXT("Reedshark Hide"),4229,TEXT("Reedshark Hide Leggings"),TEXT("Here you go!"),
        {{18,TEXT("Reedshark Elder")},{221,TEXT("Adult Reedshark")},{222,TEXT("Veteran Reedshark")},{12018,TEXT("Master of the Pack")}},
        {{27.3,15.1},{27.6,14.9},{28.1,14.6},{28.3,14.3},{28.6,14.5},{29.1,14.4},{28.9,14.7},{28.5,15.1},{28.3,14.9},{28.2,15.3},{27.9,15.4},{27.8,15.1}});
    NPC4213.Add(TEXT("Leather Crafter - Sturdy Armoredillo Hide for Fine Armoredillo Hide Shirt"),1,8471,TEXT("Sturdy Armoredillo Hide"),8472,TEXT("Fine Armoredillo Hide Shirt"),TEXT("Here you go!"),
        {{7082,TEXT("Island Armoredillo")}},
        {{-12.6,9.0},{-11.8,8.9},{-11.4,9.0},{-11.0,8.1},{-10.7,8.0},{-10.1,7.7},{-9.9,7.5},{-10.4,7.7},{-11.2,7.9},{-11.8,8.5},{-12.3,8.8},{-12.8,8.7}});
    NPC4213.Add(TEXT("Leather Crafter - Large Ursuin Hide for Ursuin Hide Coat"),1,8664,TEXT("Large Ursuin Hide"),8661,TEXT("Ursuin Hide Coat"),TEXT("Here you go!"),
        {{7992,TEXT("Esper Ursuin")}},
        {{54.2,-45.4},{54.2,-45.8},{54.5,-45.7},{54.9,-45.7},{55.8,-45.3},{56.1,-45.3},{56.4,-45.2},{55.9,-44.7},{55.7,-45.0},{55.5,-45.3},{55.1,-45.3},{54.8,-45.4}});
    NPC4213.Add(TEXT("Leather Crafter - Ursuin Scalp for Ursuin Hide Helmet"),1,8665,TEXT("Ursuin Scalp"),8663,TEXT("Ursuin Hide Helmet"),TEXT("Here you go!"),
        {{7994,TEXT("Dire Ursuin")},{12038,TEXT("Dread Ursuin")}},
        {{-10.2,22.1},{-9.9,22.1},{-9.6,22.1},{-9.1,22.2},{-8.9,22.4},{-8.7,22.2},{-8.4,22.4},{-8.3,22.1},{-8.7,21.8},{-9.0,21.9},{-9.8,21.5},{-10.1,21.8}});
    NPC4213.Add(TEXT("Leather Crafter - Sclavus Hide for Snake Skin Coat"),1,9258,TEXT("Sclavus Hide"),9245,TEXT("Snake Skin Coat"),TEXT("Here you go!"),
        {{2586,TEXT("Sata Sclavus")}},
        {{-25.2,20.0},{-24.8,20.0},{-24.5,20.0},{-24.3,19.5},{-24.0,19.5},{-24.0,19.2},{-24.0,18.9},{-23.7,19.0},{-23.4,18.6},{-23.6,18.4},{-24.2,18.6},{-24.4,18.9}});
    NPC4213.Add(TEXT("Leather Crafter - Large Sclavus Hide for Sclavus Skin Helmet"),1,9259,TEXT("Large Sclavus Hide"),9247,TEXT("Sclavus Skin Helmet"),TEXT("Here you go!"),
        {{7110,TEXT("Ulu Sclavus")},{7111,TEXT("Faisi Sclavus")},{7112,TEXT("Chomu Sclavus")},{12020,TEXT("Cold One")},{23483,TEXT("Aste Sclavus Lord")},{23484,TEXT("Chomu Sclavus Lord")},{23486,TEXT("Faisi Sclavus Lord")},{23487,TEXT("Sata Sclavus Lord")},{23488,TEXT("Ulu Sclavus Lord")}},
        {{-46.6,-36.0},{-46.3,-36.1},{-46.4,-36.4},{-46.1,-36.4},{-45.8,-36.5},{-45.5,-36.4},{-45.0,-36.8},{-45.4,-36.7},{-45.8,-36.8},{-46.3,-36.7},{-46.6,-36.9},{-46.8,-37.1}});
    NPC4213.Add(TEXT("Leather Crafter - Small Sclavus Hide for Snake Skin Boots"),1,9260,TEXT("Small Sclavus Hide"),9240,TEXT("Snake Skin Boots"),TEXT("Here you go!"),
        {{2583,TEXT("Se Sclavus")},{2584,TEXT("Aste Sclavus")}},
        {{20.8,-41.9},{21.5,-41.7},{21.7,-41.3},{22.0,-41.3},{21.7,-42.0},{21.4,-42.0},{21.1,-41.9},{20.8,-42.2},{20.7,-42.6},{20.5,-43.0},{20.4,-43.4},{20.1,-43.6}});
    NPC4213.Add(TEXT("Leather Crafter - Dire Mattekar Paw for Mattekar Arm Guard"),1,9412,TEXT("Dire Mattekar Paw"),9393,TEXT("Mattekar Arm Guard"),TEXT("Here you go!"),
        {{12000,TEXT("Tundra Mattekar")}},
        {{54.2,-45.4},{54.2,-45.8},{54.5,-45.7},{54.9,-45.7},{55.8,-45.3},{56.1,-45.3},{56.4,-45.2},{55.9,-44.7},{55.7,-45.0},{55.5,-45.3},{55.1,-45.3},{54.8,-45.4}});
    NPC4213.Add(TEXT("Leather Crafter - Dread Mattekar Paw for Mattekar Claw"),1,9413,TEXT("Dread Mattekar Paw"),9420,TEXT("Mattekar Claw"),TEXT("Here you go!"),
        {{9401,TEXT("Dread Mattekar")}},
        {{41.5,56.5},{41.6,56.9},{43.0,56.0},{44.0,56.1},{43.8,55.9},{43.8,55.5},{43.2,55.4},{42.9,55.7},{42.7,55.5},{42.2,55.7},{42.1,56.1},{41.9,56.3}});
    NPC4213.Add(TEXT("Leather Crafter - Plate Armoredillo Hide for Armoredillo Hide Cuirass"),1,24828,TEXT("Plate Armoredillo Hide"),25524,TEXT("Armoredillo Hide Cuirass"),TEXT("This is large enough to craft into a well fitting"),
        {{7081,TEXT("Plate Armoredillo")}},
        {{-56.0,6.2},{-55.9,5.9},{-56.1,5.7},{-56.0,5.4},{-55.8,5.2},{-56.5,4.7},{-56.3,5.0},{-56.3,5.4},{-56.4,5.8},{-56.4,6.3},{-56.7,6.4},{-56.7,6.7}});
    NPC4213.Add(TEXT("Leather Crafter - Reaper Reedshark Hide for Hearty Reedshark Robe"),1,24847,TEXT("Reaper Reedshark Hide"),25528,TEXT("Hearty Reedshark Robe"),TEXT("Not quite as sturdy as the tanned red hide that I"),
        {{44051,TEXT("Tamed Reaper")},{44053,TEXT("War Reaper")}},
        {{6.1,-19.7},{6.3,-19.9},{6.7,-19.9},{6.9,-19.7},{7.1,-19.9},{7.7,-19.7},{7.9,-19.9},{7.5,-19.9},{7.3,-20.1},{6.9,-20.1},{6.5,-20.1},{6.1,-20.1}});
    NPC4213.Add(TEXT("Leather Crafter - Slasher Reedshark Hide for Sturdy Reedshark Robe"),1,24848,TEXT("Slasher Reedshark Hide"),25529,TEXT("Sturdy Reedshark Robe"),TEXT("Well then. I think that this may be the first of a"),
        {{24134,TEXT("Reedshark Slasher")}},
        {{-56.0,6.2},{-56.7,6.7},{-56.7,6.4},{-56.4,6.3},{-56.3,5.9},{-56.3,5.4},{-56.3,5.0},{-56.5,4.7},{-55.8,5.2},{-56.0,5.4},{-56.1,5.7},{-55.9,5.9}});
    NPC4213.Add(TEXT("Leather Crafter - Gauloth Shreth Hide for Gauloth Leggings"),1,24849,TEXT("Gauloth Shreth Hide"),25527,TEXT("Gauloth Leggings"),TEXT("Let's see. The hide is thick and leathery, and"),
        {{7113,TEXT("Gauloth Shreth")}},
        {{-32.1,50.1},{-32.4,50.4},{-32.5,50.7},{-32.5,51.1},{-32.8,51.0},{-34.3,51.6},{-34.1,51.4},{-33.9,51.2},{-33.6,51.1},{-33.2,51.0},{-32.8,50.7},{-32.7,50.3}});
    NPC4213.Add(TEXT("Leather Crafter - Rendeath Shreth Hide for Rendeath Coat"),1,24850,TEXT("Rendeath Shreth Hide"),25523,TEXT("Rendeath Coat"),TEXT("Another fine specimen. A little thicker than the"),
        {{7114,TEXT("Rendeath Shreth")}},
        {{-74.6,-57.2},{-74.8,-57.4},{-75.8,-57.7},{-76.1,-58.0},{-76.1,-58.3},{-76.4,-58.4},{-76.4,-58.0},{-76.4,-57.7},{-76.0,-57.4},{-75.7,-57.4},{-75.4,-57.3},{-75.0,-57.2}});
    NPC4213.Add(TEXT("Leather Crafter - Hardy Gromnie Hide for Gromnie Hide Amuli Leggings"),1,28201,TEXT("Hardy Gromnie Hide"),28151,TEXT("Gromnie Hide Amuli Leggings"),TEXT("Here you go!"),
        {{11526,TEXT("Ebon Gromnie")}},
        {{-25.2,20.0},{-24.8,20.0},{-24.5,20.0},{-24.3,19.5},{-24.0,19.5},{-24.0,19.2},{-24.0,18.9},{-23.7,19.0},{-23.4,18.6},{-23.6,18.4},{-24.2,18.6},{-24.4,18.9}});
    NPC4213.Add(TEXT("Leather Crafter - Durable Gromnie Hide for Gromnie Hide Leggings"),1,28202,TEXT("Durable Gromnie Hide"),28162,TEXT("Gromnie Hide Leggings"),TEXT("Here you go!"),
        {{1614,TEXT("Jade Gromnie")}},
        {{48.9,9.0},{49.4,9.1},{49.8,9.0},{50.0,8.8},{50.4,8.6},{50.7,8.5},{51.2,8.3},{50.9,8.3},{50.3,8.3},{50.2,8.0},{49.9,8.2},{49.9,8.5}});
    NPC4213.Add(TEXT("Leather Crafter - Ruddy Gromnie Hide for Gromnie Hide Boots"),1,28203,TEXT("Ruddy Gromnie Hide"),28142,TEXT("Gromnie Hide Boots"),TEXT("Here you go!"),
        {{23554,TEXT("Adolescent Rust Gromnie")}},
        {{-65.6,-32.2},{-65.9,-32.1},{-66.2,-31.9},{-66.8,-32.2},{-66.6,-32.5},{-66.4,-32.7},{-66.1,-33.0},{-66.1,-32.7},{-66.1,-32.4},{-65.8,-32.5},{-65.7,-32.8},{-65.4,-32.5}});
    NPC4213.Add(TEXT("Leather Crafter - Sturdy Gromnie Hide for Gromnie Hide Amuli Coat"),1,28204,TEXT("Sturdy Gromnie Hide"),28144,TEXT("Gromnie Hide Amuli Coat"),TEXT("Here you go!"),
        {{11527,TEXT("Sable Gromnie")}},
        {{-25.2,20.0},{-24.8,20.0},{-24.5,20.0},{-24.3,19.5},{-24.0,19.5},{-24.0,19.2},{-24.0,18.9},{-23.7,19.0},{-23.4,18.6},{-23.6,18.4},{-24.2,18.6},{-24.4,18.9}});
    const FExchangeList NPC5195{All,5195,TEXT("Lou Ka"),Map(0xda55,134.126,111.581)};
    NPC5195.Add(TEXT("Lou Ka - Lou Ka's Trident"),1,30496,TEXT("Lou Ka's Trident"),0,TEXT("Experience"),TEXT("I never thought I'd see this again! You have my"));
    NPC5195.Add(TEXT("Lou Ka - Lou Ka's Shouken"),1,30498,TEXT("Lou Ka's Shouken"),0,TEXT("Experience"),TEXT("The mosswarts love to throw these for some reason."));
    NPC5195.Add(TEXT("Lou Ka - Lou Ka's Katar"),1,30497,TEXT("Lou Ka's Katar"),0,TEXT("Experience"),TEXT("Ah, my favorite katar. Thank you."));
    NPC5195.Add(TEXT("Lou Ka - Bai Den's Bracelet"),1,30494,TEXT("Bai Den's Bracelet"),0,TEXT("Experience"),TEXT("This is Bai Den's favorite bracelet. Those"));
    NPC5195.Add(TEXT("Lou Ka - Bai Den's Ring"),1,30493,TEXT("Bai Den's Ring"),0,TEXT("Experience"),TEXT("Bai Den was given this ring by his mother. It has"));
    NPC5195.Add(TEXT("Lou Ka - Bai Den's Necklace for Directions to Nen Ai's House"),1,30495,TEXT("Bai Den's Necklace"),26483,TEXT("Directions to Nen Ai's House"),TEXT("You have our sincere thanks for returning this to"));
    NPC5195.Add(TEXT("Braid Mansion Ruin - Lou Ka's Yaoji"),1,5190,TEXT("Lou Ka's Yaoji"),0,TEXT("Experience"),TEXT("You have recovered my yaoji! Thank you so much!"),{},{},TEXT("braidmansionruincompleted_1111"));
    NPC5195.Add(TEXT("Braid Mansion Ruin - Bai Den's Gem"),1,5186,TEXT("Bai Den's Gem"),0,TEXT("Experience"),TEXT("Bai Den will be thrilled to have this back! Thank"));
    const FExchangeList NPC5693{All,5693,TEXT("Bretself the Translator"),Map(0xba9f,42.4784,180.007)};
    NPC5693.Add(TEXT("Bretself the Translator - Hastily Scrawled Note for Field Report"),1,6409,TEXT("Hastily Scrawled Note"),6408,TEXT("Field Report"),TEXT("Curious. This is a letter home from a soldier on"));
    NPC5693.Add(TEXT("Bretself the Translator - Soiled Parchment for Decree"),1,6415,TEXT("Soiled Parchment"),6414,TEXT("Decree"),TEXT("Sweet merciful Mothers... this missive would seem"));
    NPC5693.Add(TEXT("Bretself the Translator - Linaural Urilaentai for Tome of the Elements"),1,15795,TEXT("Linaural Urilaentai"),15796,TEXT("Tome of the Elements"),TEXT("An interesting read, a bit fanatical in spot. I"));
    NPC5693.Add(TEXT("Bretself the Translator - Miadun hu Okardunai for Mana and the Elements"),1,15797,TEXT("Miadun hu Okardunai"),15798,TEXT("Mana and the Elements"),TEXT("Will wonders never cease? This book was difficult"));
    const FExchangeList NPC5695{All,5695,TEXT("Kuyiza bint Zayi the Translator"),Map(0x7f90,100.788,153.96)};
    NPC5695.Add(TEXT("Kuyiza bint Zayi the Translator - Untranslated Note for Missive to the World Shaper"),20,25691,TEXT("Untranslated Note"),25690,TEXT("Missive to the World Shaper"),TEXT("This is a personal missive, written very recently."));
    NPC5695.Add(TEXT("Kuyiza bint Zayi the Translator - Tattered Note for Mu-Miyah Note Translation"),1,7898,TEXT("Tattered Note"),7899,TEXT("Mu-Miyah Note Translation"),TEXT("Ah yes, this is interesting. This came from a"),
        {{1765,TEXT("Horrible Mu-miyah")}},
        {{32.4,-22.3},{32.7,-22.4},{33.0,-22.4},{33.3,-22.6},{33.6,-22.7},{33.0,-22.7},{32.8,-23.2},{32.5,-23.5},{32.3,-23.3},{32.5,-23.1},{32.3,-22.9},{32.5,-22.7}});
    const FExchangeList NPC5898{All,5898,TEXT("Yi Yo-Jin"),Map(0x95d6,85.8443,66.2263)};
    NPC5898.Add(TEXT("Yi Yo-Jin - Hoary Mattekar Hide for Hoary Mattekar Robe"),1,5892,TEXT("Hoary Mattekar Hide"),5893,TEXT("Hoary Mattekar Robe"),TEXT("Yes, the Hoary Mattekars are now back. Given the"),
        {{5890,TEXT("Hoary Mattekar")}},
        {{19.1,68.8},{19.4,68.7},{20.4,68.3},{21.9,67.6},{22.2,67.5},{21.6,67.6},{21.3,67.5},{21.0,67.6},{20.7,67.8},{20.3,68.0},{20.0,68.2},{19.6,68.3}});
    NPC5898.Add(TEXT("Yi Yo-Jin - Swarthy Mattekar Hide for Swarthy Mattekar Robe"),1,23096,TEXT("Swarthy Mattekar Hide"),23097,TEXT("Swarthy Mattekar Robe"),TEXT("What's this? Warmer than the Hoary that is for"),
        {{22901,TEXT("Swarthy Mattekar")}},
        {{-65.6,-32.2},{-65.9,-32.1},{-66.2,-31.9},{-66.8,-32.2},{-66.6,-32.5},{-66.4,-32.7},{-66.1,-33.0},{-66.1,-32.7},{-66.1,-32.4},{-65.8,-32.5},{-65.7,-32.8},{-65.4,-32.5}});
    const FExchangeList NPC6770{All,6770,TEXT("Kayna bint Iswas"),Map(0xad7d,34.0856,89.6832)};
    NPC6770.Add(TEXT("Kayna bint Iswas - Skeleton's Skull for The Silifi of the Crimson Stars"),1,3687,TEXT("Skeleton's Skull"),6769,TEXT("The Silifi of the Crimson Stars"),TEXT("Wonderful, wonderful!"),
        {{1760,TEXT("Skeleton Warrior")},{1761,TEXT("Skeleton Captain")},{1762,TEXT("Skeleton Lord")},{22208,TEXT("Skeleton Wraith")}},
        {{37.1,-7.4},{37.4,-7.8},{37.6,-8.0},{37.8,-8.6},{37.8,-9.9},{38.0,-9.6},{38.2,-9.2},{38.2,-8.8},{38.6,-8.4},{38.2,-8.4},{37.9,-8.2},{38.0,-7.9}});
    const FExchangeList NPC7240{All,7240,TEXT("Barnar the Tinker"),Map(0xbc9f,150.264,14.286)};
    NPC7240.Add(TEXT("Barnar the Tinker - Wood Heart for Crossbow Stock"),1,3673,TEXT("Wood Heart"),7078,TEXT("Crossbow Stock"),TEXT("Here is a stock and mechanism for your crossbow."),
        {{942,TEXT("Wood Golem")}},
        {{43.7,19.3},{43.2,19.3},{42.3,19.9},{42.3,19.6},{42.6,19.3},{43.0,19.0},{43.2,18.6},{43.0,18.0},{43.9,18.0},{44.3,17.8},{44.0,18.7},{43.6,18.7}});
    const FExchangeList NPC7560{All,7560,TEXT("Feruza ibn Salaq"),Map(0x42de,15.9289,87.3474)};
    NPC7560.Add(TEXT("Feruza ibn Salaq - Pyreal Nugget for 5 x Diamond Scarab"),1,6354,TEXT("Pyreal Nugget"),7299,TEXT("5 x Diamond Scarab"),TEXT("Ahh, a nugget of pyreal! Thank you. As a sign of"),
        {{11994,TEXT("Basalt Golem")}},
        {{18.6,77.9},{18.9,77.9},{19.3,77.8},{19.6,77.8},{19.8,78.0},{19.9,77.7},{20.3,77.8},{20.6,77.8},{20.6,78.1},{20.1,78.1},{19.6,78.3},{19.1,78.1}});
    const FExchangeList NPC8124{All,8124,TEXT("Gersan the Sureshot"),Map(0x9058,57.193,58.4352)};
    NPC8124.Add(TEXT("Gersan the Sureshot - Cracked Shard for 20 x Bundle of Crystal Arrowheads"),1,6055,TEXT("Cracked Shard"),7996,TEXT("20 x Bundle of Crystal Arrowheads"),TEXT("Excellent, I assume you seek crystal ammunition."),
        {{8014,TEXT("Fragment")}},
        {{20.8,-41.9},{21.5,-41.7},{21.7,-41.3},{22.0,-41.3},{21.7,-42.0},{21.4,-42.0},{21.1,-41.9},{20.8,-42.2},{20.7,-42.6},{20.5,-43.0},{20.4,-43.4},{20.1,-43.6}});
    NPC8124.Add(TEXT("Gersan the Sureshot - Small Shard for 40 x Bundle of Crystal Arrowheads"),1,6056,TEXT("Small Shard"),7996,TEXT("40 x Bundle of Crystal Arrowheads"),TEXT("A shard of this size makes for a sizable number of"),
        {{6041,TEXT("Dual Fragment")},{11987,TEXT("Sentient Fragment")},{28551,TEXT("Sparkling Dual Fragment")}},
        {{22.5,-71.4},{22.3,-71.9},{22.1,-72.4},{22.4,-72.2},{22.7,-72.1},{23.2,-72.1},{23.9,-71.9},{23.9,-71.5},{23.6,-71.8},{23.2,-71.7},{22.9,-71.8},{22.9,-71.4}});
    NPC8124.Add(TEXT("Gersan the Sureshot - Tiny Shard for 30 x Bundle of Crystal Arrowheads"),1,6057,TEXT("Tiny Shard"),7996,TEXT("30 x Bundle of Crystal Arrowheads"),TEXT("Seeking ammunition, are you? I hope you enjoy using"),
        {{8014,TEXT("Fragment")}},
        {{20.8,-41.9},{21.5,-41.7},{21.7,-41.3},{22.0,-41.3},{21.7,-42.0},{21.4,-42.0},{21.1,-41.9},{20.8,-42.2},{20.7,-42.6},{20.5,-43.0},{20.4,-43.4},{20.1,-43.6}});
    const FExchangeList NPC8266{All,8266,TEXT("Diyas al-Yat"),Map(0x7f90,110.697,142.459)};
    NPC8266.Add(TEXT("Diyas al-Yat - Obsidian Shard for Edicts of the Singularity"),1,9225,TEXT("Obsidian Shard"),9196,TEXT("Edicts of the Singularity"),TEXT("Excellent! Allow me to translate this for you. Very"),
        {{9242,TEXT("Innocent Doll")},{9243,TEXT("Innocuous Doll")},{9244,TEXT("Pristine Doll")},{11988,TEXT("Pure One")}},
        {{32.4,-22.3},{32.7,-22.4},{33.0,-22.4},{33.3,-22.6},{33.6,-22.7},{33.0,-22.7},{32.8,-23.2},{32.5,-23.5},{32.3,-23.3},{32.5,-23.1},{32.3,-22.9},{32.5,-22.7}});
    NPC8266.Add(TEXT("Diyas al-Yat - Obsidian Shard for Edicts of the Quiddity"),1,10804,TEXT("Obsidian Shard"),10827,TEXT("Edicts of the Quiddity"),TEXT("The Quiddity has never spoken so plainly before."),
        {{10814,TEXT("Virindi Inquisitor")}},
        {{-31.6,50.3},{-31.8,50.5},{-32.5,51.1},{-32.8,51.0},{-33.2,51.0},{-33.6,51.1},{-33.9,51.2},{-32.8,50.7},{-32.5,50.7},{-32.7,50.3},{-32.4,50.4},{-32.1,50.1}});
    const FExchangeList NPC8403{All,8403,TEXT("Janda Sulifiya"),Map(0x8588,39.194,139.596)};
    NPC8403.Add(TEXT("Janda Sulifiya - White Rabbit Carcass for White Rabbit Mask"),1,12128,TEXT("White Rabbit Carcass"),32149,TEXT("White Rabbit Mask"),TEXT("Incredible, I've seen the slippers made from this"),
        {{87094,TEXT("White Rabbit")}},
        {{72.5,22.5},{72.6,22.2},{73.0,21.8},{74.3,20.1},{74.6,19.9},{74.7,20.3},{74.4,20.3},{74.4,20.5},{72.8,22.3}});
    NPC8403.Add(TEXT("Janda Sulifiya - Burun Guruk Head for Burun Guruk Mask"),1,28886,TEXT("Burun Guruk Head"),28862,TEXT("Burun Guruk Mask"),TEXT("They wait thousands of years to seek vengeance for"),
        {{27984,TEXT("Guruk Crusher")}},
        {{-46.9,-39.9},{-47.2,-40.2},{-47.5,-40.2},{-47.8,-40.0},{-47.7,-40.6},{-47.9,-40.8},{-47.8,-41.1},{-48.1,-41.2},{-47.9,-41.5},{-47.6,-41.5},{-47.5,-41.2},{-47.3,-41.0}});
    NPC8403.Add(TEXT("Janda Sulifiya - Shadow Head for Shadow Mask"),126,34029,TEXT("Shadow Head"),34027,TEXT("Shadow Mask"),TEXT("Huh. This is very odd. One would expect a Shadow to"));
    const FExchangeList NPC8654{All,8654,TEXT("Gillian the Poacher"),Map(0xbdd2,156.552,69.0686)};
    NPC8654.Add(TEXT("Gillian the Poacher - Pulsating Wisp Heart for Essence Flare"),1,8666,TEXT("Pulsating Wisp Heart"),8669,TEXT("Essence Flare"),TEXT("Ah a Pulsating Wisp heart!"),
        {{5748,TEXT("Fire Wisp")}},
        {{56.3,71.0},{56.6,71.0},{56.7,71.3},{57.4,72.0},{57.8,72.2},{57.6,72.4},{57.3,72.3},{57.0,72.4},{56.5,72.3},{56.8,72.1},{56.7,71.7},{56.3,71.3}});
    NPC8654.Add(TEXT("Gillian the Poacher - Glowing Wisp Heart for Darker Heart"),1,8667,TEXT("Glowing Wisp Heart"),24056,TEXT("Darker Heart"),TEXT("Where did you get this?"),
        {{7127,TEXT("Nightmare Wisp")}},
        {{-61.3,-62.5},{-61.2,-62.9},{-60.2,-63.6},{-60.5,-63.7},{-60.6,-64.1},{-61.0,-63.8},{-61.0,-63.4},{-61.3,-63.6},{-61.6,-63.7},{-61.9,-63.4},{-61.7,-62.9},{-61.4,-63.1}});
    NPC8654.Add(TEXT("Gillian the Poacher - Sickly Wisp Heart for Essence Flicker"),1,8668,TEXT("Sickly Wisp Heart"),8671,TEXT("Essence Flicker"),TEXT("Ah, a Wisp heart!"),
        {{1988,TEXT("Dark Wisp")}},
        {{39.4,48.4},{39.0,47.6},{39.3,47.5},{39.8,47.3},{39.5,47.3},{39.2,47.1},{38.9,47.3},{38.8,47.0},{38.5,47.0},{38.5,47.3},{38.4,47.9},{38.7,47.8}});
    const FExchangeList NPC9226{All,9226,TEXT("Gabal Feteh"),Map(0x856e,159.03,153.85)};
    NPC9226.Add(TEXT("Gabal Feteh - A Large Mnemosyne for 100 x Soulrender Arrowhead"),1,9310,TEXT("A Large Mnemosyne"),9235,TEXT("100 x Soulrender Arrowhead"),TEXT("Thank you."),
        {{7121,TEXT("Skeleton Bone Lord")},{7122,TEXT("Great Skeleton")},{7124,TEXT("Dark Magus")},{7179,TEXT("Relic Bones")},{7334,TEXT("Skeleton Bone Knight")},{12026,TEXT("Dark Myrmidon")},{12037,TEXT("Dark Sorcerer")},{24313,TEXT("Armored Skeleton")},{24314,TEXT("Skeletal Champion")},{24315,TEXT("Skeletal Hero")},{24319,TEXT("Dark Master")},{24320,TEXT("Great Revenant")},{24325,TEXT("Phantasm")},{24326,TEXT("Risen Lord")},{36855,TEXT("Armored Skeleton")},{36856,TEXT("Skeletal Champion")},{36858,TEXT("Great Skeleton")},{36859,TEXT("Skeletal Hero")}},
        {{-47.6,-21.0},{-48.1,-21.5},{-48.4,-21.9},{-48.6,-21.7},{-48.5,-21.4},{-48.8,-21.2},{-49.2,-21.1},{-49.2,-20.8},{-49.5,-20.7},{-49.2,-20.5},{-48.3,-20.9},{-48.3,-21.2}});
    NPC9226.Add(TEXT("Gabal Feteh - A Small Mnemosyne for 100 x Fleshripper Arrowhead"),1,9312,TEXT("A Small Mnemosyne"),9234,TEXT("100 x Fleshripper Arrowhead"),TEXT("Thank you."),
        {{204,TEXT("Lich")},{1630,TEXT("Lich Lord")},{1762,TEXT("Skeleton Lord")},{9254,TEXT("Ancient Mu-miyah")}},
        {{29.9,-22.6},{30.2,-22.2},{30.4,-21.9},{30.7,-21.5},{30.9,-21.8},{31.2,-22.0},{31.6,-21.9},{32.0,-22.0},{32.4,-22.1},{33.0,-22.4},{32.7,-22.4},{32.4,-22.4}});
    NPC9226.Add(TEXT("Gabal Feteh - A Tiny Mnemosyne for 100 x Bloodletter Arrowhead"),1,9314,TEXT("A Tiny Mnemosyne"),9233,TEXT("100 x Bloodletter Arrowhead"),TEXT("Thank you."),
        {{1760,TEXT("Skeleton Warrior")},{1761,TEXT("Skeleton Captain")},{12027,TEXT("Lord of Decay")}},
        {{29.9,-22.6},{30.2,-22.2},{30.4,-21.9},{30.7,-21.5},{30.9,-21.8},{31.2,-22.0},{31.6,-21.9},{32.0,-22.0},{32.4,-22.1},{33.0,-22.4},{32.7,-22.4},{32.4,-22.4}});
    const FExchangeList NPC9227{All,9227,TEXT("Anid Al-Fadee"),Map(0x856e,158.985,157.607)};
    NPC9227.Add(TEXT("Anid Al-Fadee - A Large Mnemosyne for Gem of Stillness"),1,9310,TEXT("A Large Mnemosyne"),9193,TEXT("Gem of Stillness"),TEXT("Thank you."),
        {{7121,TEXT("Skeleton Bone Lord")},{7122,TEXT("Great Skeleton")},{7124,TEXT("Dark Magus")},{7179,TEXT("Relic Bones")},{7334,TEXT("Skeleton Bone Knight")},{12026,TEXT("Dark Myrmidon")},{12037,TEXT("Dark Sorcerer")},{24313,TEXT("Armored Skeleton")},{24314,TEXT("Skeletal Champion")},{24315,TEXT("Skeletal Hero")},{24319,TEXT("Dark Master")},{24320,TEXT("Great Revenant")},{24325,TEXT("Phantasm")},{24326,TEXT("Risen Lord")},{36855,TEXT("Armored Skeleton")},{36856,TEXT("Skeletal Champion")},{36858,TEXT("Great Skeleton")},{36859,TEXT("Skeletal Hero")}},
        {{-47.6,-21.0},{-48.1,-21.5},{-48.4,-21.9},{-48.6,-21.7},{-48.5,-21.4},{-48.8,-21.2},{-49.2,-21.1},{-49.2,-20.8},{-49.5,-20.7},{-49.2,-20.5},{-48.3,-20.9},{-48.3,-21.2}});
    NPC9227.Add(TEXT("Anid Al-Fadee - A Small Mnemosyne for Gem of Purity"),1,9312,TEXT("A Small Mnemosyne"),9192,TEXT("Gem of Purity"),TEXT("Thank you."),
        {{204,TEXT("Lich")},{1630,TEXT("Lich Lord")},{1762,TEXT("Skeleton Lord")},{9254,TEXT("Ancient Mu-miyah")}},
        {{29.9,-22.6},{30.2,-22.2},{30.4,-21.9},{30.7,-21.5},{30.9,-21.8},{31.2,-22.0},{31.6,-21.9},{32.0,-22.0},{32.4,-22.1},{33.0,-22.4},{32.7,-22.4},{32.4,-22.4}});
    NPC9227.Add(TEXT("Anid Al-Fadee - A Tiny Mnemosyne for Gem of Cleansing"),1,9314,TEXT("A Tiny Mnemosyne"),9191,TEXT("Gem of Cleansing"),TEXT("Thank you."),
        {{1760,TEXT("Skeleton Warrior")},{1761,TEXT("Skeleton Captain")},{12027,TEXT("Lord of Decay")}},
        {{29.9,-22.6},{30.2,-22.2},{30.4,-21.9},{30.7,-21.5},{30.9,-21.8},{31.2,-22.0},{31.6,-21.9},{32.0,-22.0},{32.4,-22.1},{33.0,-22.4},{32.7,-22.4},{32.4,-22.4}});
    const FExchangeList NPC12050{All,12050,TEXT("Agent of the Arcanum"),Map(0x5b9c,101.506,136.199)};
    NPC12050.Add(TEXT("Agent of the Arcanum - Major Sparking Stone for Writ of Refuge"),1,6125,TEXT("Major Sparking Stone"),11710,TEXT("Writ of Refuge"),TEXT("These crystals have many alchemical uses. Ciandra"));
    NPC12050.Add(TEXT("Agent of the Arcanum - Major Stinging Stone for Writ of Refuge"),1,6126,TEXT("Major Stinging Stone"),11710,TEXT("Writ of Refuge"),TEXT("These crystals have many alchemical uses. Ciandra"));
    NPC12050.Add(TEXT("Agent of the Arcanum - Thick Gromnie Hide for Gromnie Hide Shirt"),1,4237,TEXT("Thick Gromnie Hide"),4227,TEXT("Gromnie Hide Shirt"),TEXT("Ah yes, I seem to recall that our leather crafters"),
        {{1616,TEXT("Swamp Gromnie")}},
        {{45.7,-17.4},{45.6,-17.7},{46.2,-17.5},{46.5,-17.3},{46.7,-17.0},{47.3,-16.8},{47.6,-16.9},{47.3,-16.5},{46.9,-16.8},{46.5,-16.7},{46.2,-16.5},{46.0,-17.0}});
    NPC12050.Add(TEXT("Agent of the Arcanum - Niffis Pearl for Writ of Refuge"),1,10705,TEXT("Niffis Pearl"),11710,TEXT("Writ of Refuge"),TEXT("Thank you for bringing us this Niffis Pearl. It is"),
        {{7987,TEXT("Opor Niffis")}},
        {{-25.2,20.0},{-24.8,20.0},{-24.5,20.0},{-24.3,19.5},{-24.0,19.5},{-24.0,19.2},{-24.0,18.9},{-23.7,19.0},{-23.4,18.6},{-23.6,18.4},{-24.2,18.6},{-24.4,18.9}});
    NPC12050.Add(TEXT("Agent of the Arcanum - Diamond Powder for Writ of Refuge"),1,12689,TEXT("Diamond Powder"),11710,TEXT("Writ of Refuge"),TEXT("A rare find!"),
        {{4216,TEXT("Diamond Golem")},{11991,TEXT("Diamond Lord")},{15267,TEXT("Acidic Diamond Golem")},{36830,TEXT("Diamond Golem")}},
        {{-56.0,6.2},{-56.7,6.7},{-56.7,6.4},{-56.4,6.3},{-56.3,5.9},{-56.3,5.4},{-56.3,5.0},{-56.5,4.7},{-55.8,5.2},{-56.0,5.4},{-56.1,5.7},{-55.9,5.9}});
    NPC12050.Add(TEXT("Agent of the Arcanum - Ancient Empyrean Trinket for Writ of Refuge"),1,34276,TEXT("Ancient Empyrean Trinket"),11710,TEXT("Writ of Refuge"),TEXT("Well, you've found an Ancient Empyrean artifact I"),
        {{24495,TEXT("Gotrok Juggernaut")},{24951,TEXT("Gotrok Titan")},{36817,TEXT("Dire Champion Banderling")},{36835,TEXT("Dire Champion Lugian")},{36837,TEXT("Gotrok Juggernaut")},{36839,TEXT("Gotrok Titan")}},
        {{-76.6,-49.0},{-76.4,-49.4},{-76.5,-50.0},{-76.7,-50.2},{-77.2,-49.9},{-77.8,-50.0},{-77.7,-49.7},{-77.4,-49.7},{-77.5,-49.2},{-77.3,-49.4},{-77.0,-49.6},{-76.6,-49.6}});
    NPC12050.Add(TEXT("Agent of the Arcanum - Ancient Falatacot Trinket for Writ of Refuge"),1,34277,TEXT("Ancient Falatacot Trinket"),11710,TEXT("Writ of Refuge"),TEXT("Well, you've found an Ancient Falatacot artifact I"),
        {{36443,TEXT("Harvest Reaper")}},
        {{-27.6,26.6},{-27.4,26.9},{-26.4,27.7},{-26.7,27.7},{-27.0,27.8},{-27.2,28.0},{-27.2,27.6},{-27.5,27.5},{-27.8,27.6},{-28.0,27.8},{-28.1,27.5},{-27.7,27.3}});
    const FExchangeList NPC12127{All,12127,TEXT("William Witty"),Map(0xc07f,31.1085,150.694)};
    NPC12127.Add(TEXT("William Witty - Hulking Rabbit Pelt for Hulking Bunny Slippers"),1,35186,TEXT("Hulking Rabbit Pelt"),35180,TEXT("Hulking Bunny Slippers"),TEXT("My, oh my! Just look at the size of this thing!"),
        {{87088,TEXT("Hulking Bunny")}},
        {{74.3,20.1},{74.6,19.9},{74.7,20.3},{74.4,20.3},{74.4,20.5},{72.8,22.3},{72.5,22.5},{72.6,22.1},{73.0,21.8}});
    const FExchangeList NPC12204{All,12204,TEXT("Janda's Apprentice"),Map(0x8588,39.8493,136.848)};
    NPC12204.Add(TEXT("Janda's Apprentice - Skeleton's Skull for 100 x Flaming Skull"),1,3687,TEXT("Skeleton's Skull"),12218,TEXT("100 x Flaming Skull"),TEXT("I find a flaming skull is the best way to deter a"),
        {{1760,TEXT("Skeleton Warrior")},{1761,TEXT("Skeleton Captain")},{1762,TEXT("Skeleton Lord")},{12027,TEXT("Lord of Decay")},{22208,TEXT("Skeleton Wraith")}},
        {{4.8,8.0},{5.1,8.4},{4.8,8.6},{4.7,9.1},{4.9,9.3},{4.5,9.4},{4.0,9.6},{3.2,9.8},{3.4,9.6},{3.7,9.5},{4.5,8.7},{4.2,8.4}});
    NPC12204.Add(TEXT("Janda's Apprentice - Banderling Head for Banderling Mask"),1,8144,TEXT("Banderling Head"),8148,TEXT("Banderling Mask"),TEXT("Now let's see, carving knife into the skull to"),
        {{22809,TEXT("Banderling Bandit")}},
        {{4.2,8.4},{4.5,8.7},{4.7,9.1},{4.9,9.3},{4.5,9.4},{4.0,9.6},{3.7,9.5},{3.4,10.0},{3.2,9.8},{3.4,9.6},{3.1,9.2},{2.7,9.1}});
    NPC12204.Add(TEXT("Janda's Apprentice - Mosswart Head for Mosswart Mask"),1,8146,TEXT("Mosswart Head"),8150,TEXT("Mosswart Mask"),TEXT("Well here goes nothing. Okay paring knife to make"),
        {{210,TEXT("Mosswart Chief")}},
        {{10.4,0.4},{10.2,0.1},{9.4,-0.5},{9.4,-0.8},{9.6,-1.1},{10.1,-1.5},{10.1,-1.0},{9.8,-0.8},{9.9,-0.5},{10.2,-0.4},{10.5,-0.5},{10.7,-0.3}});
    NPC12204.Add(TEXT("Janda's Apprentice - Pumpkin Head for 100 x Flaming Pumpkinhead"),1,12215,TEXT("Pumpkin Head"),12217,TEXT("100 x Flaming Pumpkinhead"),TEXT("Carving a fierce face into a scarecrow head is a"),
        {{28878,TEXT("Naughty Scarecrow")}},
        {{-0.5,11.0},{-0.8,11.0},{-0.9,11.6},{-0.9,13.0},{-0.7,12.8},{-0.5,12.5},{-0.2,12.4},{0.1,12.0},{-0.3,12.0},{-0.2,11.6},{-0.5,11.5},{-0.3,11.3}});
    NPC12204.Add(TEXT("Janda's Apprentice - Hollow Minion's Face for Hollow Minion Mask"),1,25559,TEXT("Hollow Minion's Face"),32157,TEXT("Hollow Minion Mask"),TEXT("Ah, yes, you'll want the Hollow Minion Mask then."),
        {{38179,TEXT("Blighted Sotiris Hollow Minion")}},
        {{30.4,-21.9},{30.2,-22.2},{30.1,-22.5},{30.0,-22.8},{30.4,-23.5},{30.7,-23.5},{31.2,-23.4},{31.4,-23.2},{31.0,-23.2},{30.7,-23.2},{30.4,-23.1},{30.4,-22.7}});
    const FExchangeList NPC15774{All,15774,TEXT("Balthazar, Royal Guardian"),Map(0xdc3a,83.4148,187.428)};
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Missile Weapons for Elixir of Plasmic Being"),1,15760,TEXT("Ruined Amulet of Missile Weapons"),15749,TEXT("Elixir of Plasmic Being"),TEXT("Drudge Lurker you say! Ha! That must have been a"),
        {{1608,TEXT("Drudge Lurker")}},
        {{73.4,-56.4},{72.9,-56.2},{72.2,-56.0},{72.0,-55.7},{72.0,-55.3},{71.7,-55.6},{71.2,-55.7},{71.4,-55.9},{71.9,-56.1},{72.0,-56.4},{72.3,-56.8},{72.4,-56.4}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Light Weapons for Elixir of Might"),1,15761,TEXT("Ruined Amulet of Light Weapons"),15753,TEXT("Elixir of Might"),TEXT("Excellent work! Hmm taken from the grasp of a"),
        {{7085,TEXT("Banderling Berserker")}},
        {{63.0,65.1},{63.1,65.4},{63.5,65.6},{63.9,65.8},{63.2,66.0},{63.2,66.8},{62.9,66.8},{62.7,66.6},{62.5,66.3},{62.7,66.0},{62.8,65.5},{62.6,65.3}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Missile Weapons for Elixir of Nimbleness"),1,15762,TEXT("Ruined Amulet of Missile Weapons"),15743,TEXT("Elixir of Nimbleness"),TEXT("A Banderling Striker, eh? Well good work! You're a"),
        {{7345,TEXT("Banderling Striker")}},
        {{72.0,-55.3},{72.0,-55.7},{72.2,-56.0},{72.4,-56.4},{72.3,-56.8},{72.0,-56.4},{71.9,-56.1},{71.4,-55.9},{70.6,-55.9},{70.9,-55.8},{71.2,-55.7},{71.7,-55.6}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of the Left Hand for Elixir of Winter"),1,15763,TEXT("Ruined Amulet of the Left Hand"),15747,TEXT("Elixir of Winter"),TEXT("Another of the mosswarts from the Vesayen Isles"),
        {{8427,TEXT("Mosswart Fanatic")}},
        {{69.3,-21.1},{69.3,-20.7},{69.0,-20.4},{68.8,-20.2},{68.5,-20.3},{68.3,-20.1},{68.2,-20.4},{67.9,-20.4},{68.1,-20.7},{68.4,-20.9},{68.7,-21.0},{68.9,-20.8}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Missile Weapons for Elixir of Vigor"),1,15764,TEXT("Ruined Amulet of Missile Weapons"),15744,TEXT("Elixir of Vigor"),TEXT("Thank you for retrieving this from the Scrawed"),
        {{7978,TEXT("Scrawed Grievver")}},
        {{72.0,-55.3},{72.0,-55.7},{72.2,-56.0},{72.4,-56.4},{72.3,-56.8},{72.0,-56.4},{71.9,-56.1},{71.4,-55.9},{70.6,-55.9},{70.9,-55.8},{71.2,-55.7},{71.7,-55.6}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Finesse Weapons for Elixir of Speed"),1,15765,TEXT("Ruined Amulet of Finesse Weapons"),15751,TEXT("Elixir of Speed"),TEXT("You've hunted a Virulent Grievver and lived to tell"),
        {{7979,TEXT("Virulent Grievver")}},
        {{72.0,-55.3},{72.0,-55.7},{72.2,-56.0},{72.4,-56.4},{72.3,-56.8},{72.0,-56.4},{71.9,-56.1},{71.4,-55.9},{70.6,-55.9},{70.9,-55.8},{71.2,-55.7},{71.7,-55.6}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of the Right Hand for Elixir of Autumn"),1,15766,TEXT("Ruined Amulet of the Right Hand"),15748,TEXT("Elixir of Autumn"),TEXT("Those maddened mosswarts from the islands, the"),
        {{8429,TEXT("Mosswart Zealot")}},
        {{67.3,-79.4},{68.4,-80.1},{68.9,-80.3},{68.7,-80.5},{68.5,-81.0},{67.8,-81.3},{68.2,-80.4},{67.6,-80.5},{67.5,-80.2},{67.0,-80.2},{67.0,-79.8},{66.7,-79.4}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of the Heart for Elixir of Spring"),1,15767,TEXT("Ruined Amulet of the Heart"),15740,TEXT("Elixir of Spring"),TEXT("Soul Trapper? Those mosswarts have been traveling"),
        {{8430,TEXT("Mosswart Soul Trapper")}},
        {{69.3,-21.1},{69.3,-20.7},{69.0,-20.4},{68.8,-20.2},{68.5,-20.3},{68.3,-20.1},{68.2,-20.4},{67.9,-20.4},{68.1,-20.7},{68.4,-20.9},{68.7,-21.0},{68.9,-20.8}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Light Weapons for Elixir of Misty Form"),1,15768,TEXT("Ruined Amulet of Light Weapons"),15742,TEXT("Elixir of Misty Form"),TEXT("Raveners? You have done well to procure this item"),
        {{1610,TEXT("Drudge Ravener")}},
        {{73.4,-56.4},{72.9,-56.2},{72.2,-56.0},{72.0,-55.7},{72.0,-55.3},{71.7,-55.6},{71.2,-55.7},{71.4,-55.9},{71.9,-56.1},{72.0,-56.4},{72.3,-56.8},{72.4,-56.4}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Light Weapons for Elixir of Resolve"),1,15769,TEXT("Ruined Amulet of Light Weapons"),15754,TEXT("Elixir of Resolve"),TEXT("So you tracked down and killed a Ferocious Monouga"),
        {{9252,TEXT("Ferocious Monouga")}},
        {{-47.8,27.7},{-47.7,28.0},{-48.6,28.4},{-49.0,28.3},{-49.3,28.2},{-49.3,27.7},{-48.9,27.7},{-48.8,27.3},{-48.5,27.0},{-48.6,27.6},{-48.3,27.9},{-48.2,27.4}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Light Weapons for Elixir of the Single Mind"),1,15770,TEXT("Ruined Amulet of Light Weapons"),15746,TEXT("Elixir of the Single Mind"),TEXT("It must have been a difficult fight against the"),
        {{1630,TEXT("Lich Lord")}},
        {{73.4,-56.4},{72.9,-56.2},{72.2,-56.0},{72.0,-55.7},{72.0,-55.3},{71.7,-55.6},{71.2,-55.7},{71.4,-55.9},{71.9,-56.1},{72.0,-56.4},{72.3,-56.8},{72.4,-56.4}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Heavy Weapons for Elixir of Crystal Skin"),1,15771,TEXT("Ruined Amulet of Heavy Weapons"),15752,TEXT("Elixir of Crystal Skin"),TEXT("Was it a difficult fight? Certainly not daunting"),
        {{1609,TEXT("Drudge Stalker")}},
        {{73.4,-56.4},{72.9,-56.2},{72.2,-56.0},{72.0,-55.7},{72.0,-55.3},{71.7,-55.6},{71.2,-55.7},{71.4,-55.9},{71.9,-56.1},{72.0,-56.4},{72.3,-56.8},{72.4,-56.4}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of Light Weapons for Elixir of Preservation"),1,15772,TEXT("Ruined Amulet of Light Weapons"),15741,TEXT("Elixir of Preservation"),TEXT("A Brutish Monouga had taken this? Well then I am"),
        {{9251,TEXT("Brutish Monouga")}},
        {{72.0,-55.3},{72.0,-55.7},{72.2,-56.0},{72.4,-56.4},{72.3,-56.8},{72.0,-56.4},{71.9,-56.1},{71.4,-55.9},{70.6,-55.9},{70.9,-55.8},{71.2,-55.7},{71.7,-55.6}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of the Arm for Elixir of Summer"),1,15773,TEXT("Ruined Amulet of the Arm"),15745,TEXT("Elixir of Summer"),TEXT("Mosswarts! And from the Vesayen Islands no less."),
        {{8428,TEXT("Mosswart Idolator")}},
        {{69.3,-21.1},{69.3,-20.7},{69.0,-20.4},{68.8,-20.2},{68.5,-20.3},{68.3,-20.1},{68.2,-20.4},{67.9,-20.4},{68.1,-20.7},{68.4,-20.9},{68.7,-21.0},{68.9,-20.8}});
    NPC15774.Add(TEXT("Balthazar, Royal Guardian - Ruined Amulet of the Void for Elixir of the Single Mind"),1,43421,TEXT("Ruined Amulet of the Void"),15746,TEXT("Elixir of the Single Mind"),TEXT("It must have been a difficult fight against the"),
        {{1758,TEXT("Shadow")}},
        {{73.4,-56.4},{72.9,-56.2},{72.2,-56.0},{72.0,-55.7},{72.0,-55.3},{71.7,-55.6},{71.2,-55.7},{71.4,-55.9},{71.9,-56.1},{72.0,-56.4},{72.3,-56.8},{72.4,-56.4}});
    const FExchangeList NPC23336{All,23336,TEXT("Tackle Master"),Map(0xaab5,2.4279,33.2866)};
    NPC23336.Add(TEXT("Tackle Master - Wood Heart for Fishing Pole"),1,3673,TEXT("Wood Heart"),22256,TEXT("Fishing Pole"),TEXT("You're giving your heart to me? Bwahaha, just"),
        {{942,TEXT("Wood Golem")},{11992,TEXT("Forest Lord")}},
        {{40.3,18.3},{40.2,18.0},{40.3,17.7},{40.3,17.3},{40.2,17.0},{39.9,17.0},{39.8,16.3},{40.1,16.5},{40.5,16.7},{40.8,16.7},{41.0,17.2},{40.6,17.3}});
    const FExchangeList NPC24216{All,24216,TEXT("Black Hill Trophy Smith"),Map(0x4031,80.8736,135.185)};
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Copper Heart for 2000 x Pyreal"),1,3670,TEXT("Copper Heart"),273,TEXT("2000 x Pyreal"),TEXT("A heart of copper."),
        {{194,TEXT("Copper Golem")}},
        {{13.6,-59.3},{14.0,-59.0},{14.4,-58.3},{14.5,-58.0},{14.8,-58.0},{14.7,-58.3},{14.9,-58.6},{15.2,-58.7},{15.5,-58.7},{15.0,-59.0},{14.7,-59.2},{14.3,-59.1}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Granite Heart for 10 x Health Elixir"),1,3671,TEXT("Granite Heart"),2458,TEXT("10 x Health Elixir"),TEXT("A heart of granite."),
        {{195,TEXT("Granite Golem")}},
        {{1.4,4.5},{1.8,4.5},{2.3,4.4},{2.2,4.0},{2.6,4.2},{3.0,4.3},{2.5,4.7},{2.2,4.9},{2.2,5.5},{1.9,5.4},{1.5,5.3},{1.6,4.8}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Iron Heart for Golem Mace"),1,3672,TEXT("Iron Heart"),3719,TEXT("Golem Mace"),TEXT("A heart of iron."),
        {{197,TEXT("Iron Golem")},{27254,TEXT("Copper Golem Kingpin")}},
        {{1.4,4.5},{1.8,4.5},{2.3,4.4},{2.2,4.0},{2.6,4.2},{3.0,4.3},{2.5,4.7},{2.2,4.9},{2.2,5.5},{1.9,5.4},{1.5,5.3},{1.6,4.8}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Wood Heart for Golem Jo"),1,3673,TEXT("Wood Heart"),3718,TEXT("Golem Jo"),TEXT("A heart of wood."),
        {{942,TEXT("Wood Golem")},{11992,TEXT("Forest Lord")}},
        {{26.6,-58.2},{26.9,-58.2},{26.9,-58.5},{27.3,-58.6},{27.6,-58.8},{27.8,-58.5},{27.9,-58.2},{27.2,-57.8},{27.0,-57.6},{26.7,-57.1},{26.7,-57.4},{26.6,-57.8}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Black Rock for 10 x Health Elixir"),1,3686,TEXT("Black Rock"),2458,TEXT("10 x Health Elixir"),TEXT("Wonderful, I've been looking for more of these"),
        {{7098,TEXT("Plasma Golem")}},
        {{-60.2,-63.6},{-60.5,-63.7},{-61.0,-63.4},{-61.2,-62.9},{-61.3,-62.5},{-61.4,-63.1},{-61.8,-63.1},{-61.9,-63.4},{-61.6,-63.7},{-61.3,-63.7},{-61.0,-63.8},{-60.6,-64.1}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Grey Spine for Spine Axe"),1,3689,TEXT("Grey Spine"),3705,TEXT("Spine Axe"),TEXT("Spines are great!"),
        {{2564,TEXT("Freshwater Armoredillo")}},
        {{-5.2,4.0},{-4.8,4.3},{-4.7,5.0},{-4.8,5.8},{-4.7,6.2},{-5.0,6.3},{-5.1,6.6},{-5.4,5.9},{-5.1,5.7},{-5.0,5.0},{-5.1,4.7},{-5.3,4.5}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Shore Armoredillo Spine for Spine Axe"),1,3691,TEXT("Shore Armoredillo Spine"),3705,TEXT("Spine Axe"),TEXT("Spines are wonderful!"),
        {{2565,TEXT("Shore Armoredillo")}},
        {{-5.2,4.0},{-4.8,4.3},{-4.7,5.0},{-4.8,5.8},{-4.7,6.2},{-5.0,6.3},{-5.1,6.6},{-5.4,5.9},{-5.1,5.7},{-5.0,5.0},{-5.1,4.7},{-5.3,4.5}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Black Stone for 10 x Mana Elixir"),1,3692,TEXT("Black Stone"),2461,TEXT("10 x Mana Elixir"),TEXT("A Black Stone, so easily confused with a Black"),
        {{201,TEXT("Obsidian Golem")}},
        {{-31.9,-80.1},{-31.9,-80.4},{-31.9,-80.8},{-31.6,-81.3},{-31.4,-81.5},{-31.2,-82.0},{-31.3,-82.3},{-31.2,-82.6},{-30.9,-81.8},{-31.2,-81.7},{-31.4,-81.1},{-31.5,-80.8}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Diamond Heart for 3 x Diamond Scarab"),1,7338,TEXT("Diamond Heart"),7299,TEXT("3 x Diamond Scarab"),TEXT("A heart of diamond."),
        {{4216,TEXT("Diamond Golem")},{11991,TEXT("Diamond Lord")},{15267,TEXT("Acidic Diamond Golem")},{36830,TEXT("Diamond Golem")}},
        {{-50.0,-61.3},{-50.5,-61.1},{-50.8,-61.0},{-50.8,-60.7},{-51.0,-60.5},{-51.3,-60.4},{-51.2,-60.0},{-50.8,-60.2},{-50.8,-59.8},{-50.6,-59.6},{-50.4,-60.1},{-50.1,-60.0}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Island Armoredillo Spine for Fine Spine Axe"),1,8424,TEXT("Island Armoredillo Spine"),8473,TEXT("Fine Spine Axe"),TEXT("Well, would you look at that? I can probably make a"),
        {{7082,TEXT("Island Armoredillo")}},
        {{-5.2,4.0},{-4.8,4.3},{-4.7,5.0},{-4.8,5.8},{-4.7,6.2},{-5.0,6.3},{-5.1,6.6},{-5.4,5.9},{-5.1,5.7},{-5.0,5.0},{-5.1,4.7},{-5.3,4.5}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Obsidian Heart for 5000 x Pyreal"),1,9324,TEXT("Obsidian Heart"),273,TEXT("5000 x Pyreal"),TEXT("A heart of obsidian."),
        {{201,TEXT("Obsidian Golem")}},
        {{-9.4,18.4},{-9.9,18.7},{-9.7,19.4},{-9.5,19.6},{-9.4,19.3},{-9.1,19.6},{-9.1,20.0},{-8.9,19.8},{-8.5,19.7},{-8.2,20.0},{-7.9,19.9},{-7.7,19.6}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Mud Golem Heart for 600 x Pyreal"),1,11351,TEXT("Mud Golem Heart"),273,TEXT("600 x Pyreal"),TEXT("A heart of mud."),
        {{200,TEXT("Mud Golem")},{27255,TEXT("Mud Golem Sludge Lord")}},
        {{19.7,-22.5},{19.9,-22.3},{20.2,-22.5},{20.0,-22.7},{20.2,-22.9},{20.6,-22.7},{20.6,-23.0},{21.1,-23.0},{21.3,-22.7},{20.1,-22.0},{19.8,-21.7},{19.5,-22.1}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Vapor Golem Heart for Trade Note (50,000)"),1,11353,TEXT("Vapor Golem Heart"),2626,TEXT("Trade Note (50,000)"),TEXT("A heart of... vapor."),
        {{7099,TEXT("Vapor Golem")}},
        {{-48.8,-45.7},{-48.8,-45.4},{-48.3,-45.2},{-48.3,-44.9},{-48.5,-44.7},{-48.9,-44.6},{-48.7,-44.9},{-48.9,-45.1},{-50.1,-45.1},{-49.7,-45.3},{-49.4,-45.3},{-49.2,-45.6}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Water Golem Heart for 900 x Pyreal"),1,11354,TEXT("Water Golem Heart"),273,TEXT("900 x Pyreal"),TEXT("A heart of water."),
        {{941,TEXT("Water Golem")}},
        {{46.0,-19.9},{45.9,-19.6},{46.1,-19.3},{46.5,-19.6},{46.6,-19.9},{46.9,-19.7},{46.8,-19.4},{47.4,-19.7},{47.3,-20.0},{47.2,-20.3},{46.9,-20.1},{46.6,-20.3}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Glacial Golem Heart for 2500 x Pyreal"),1,23201,TEXT("Glacial Golem Heart"),273,TEXT("2500 x Pyreal"),TEXT("A heart of ice! How apt."),
        {{43163,TEXT("Frost Golem")},{52285,TEXT("Frost Golem")}},
        {{-6.7,83.1},{-6.3,83.1},{-5.9,83.1},{-5.5,83.1},{-5.2,83.0},{-5.3,83.3},{-5.7,83.3},{-5.9,83.5},{-6.1,83.3},{-6.5,83.3},{-6.8,83.8},{-6.7,83.5}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Platinum Golem Heart for Platinum Scarab"),1,23202,TEXT("Platinum Golem Heart"),8897,TEXT("Platinum Scarab"),TEXT("A heart of pure platinum!"),
        {{7097,TEXT("Platinum Golem")}},
        {{-60.2,-63.6},{-60.5,-63.7},{-61.0,-63.4},{-61.2,-62.9},{-61.3,-62.5},{-61.4,-63.1},{-61.8,-63.1},{-61.9,-63.4},{-61.6,-63.7},{-61.3,-63.7},{-61.0,-63.8},{-60.6,-64.1}});
    NPC24216.Add(TEXT("Black Hill Trophy Smith - Pyreal Golem Heart for Pyreal Scarab"),1,23203,TEXT("Pyreal Golem Heart"),690,TEXT("Pyreal Scarab"),TEXT("A heart of pure pyreal!"),
        {{14520,TEXT("Pyreal Golem")}},
        {{-48.6,-62.2},{-48.4,-62.5},{-47.7,-62.1},{-47.1,-62.0},{-46.1,-61.6},{-45.9,-61.4},{-46.4,-61.6},{-46.7,-61.6},{-47.0,-61.5},{-47.2,-61.7},{-47.5,-61.8},{-48.2,-62.0}});
    const FExchangeList NPC24248{All,24248,TEXT("Royal Guard"),Map(0xbc9f,92.171,75.176)};
    NPC24248.Add(TEXT("Royal Guard - Note from a Scout"),15,24252,TEXT("Note from a Scout"),0,TEXT("Experience"),TEXT("Ah, this is valuable information!"));
    const FExchangeList NPC29229{All,29229,TEXT("Ishaq the Philosopher"),Map(0x132c,39.6756,160.974)};
    NPC29229.Add(TEXT("Ishaq the Philosopher - Ishaq's Lost Key for Ishaq's Mace"),80,29233,TEXT("Ishaq's Lost Key"),29230,TEXT("Ishaq's Mace"),TEXT("There it is! The key to my storage chest! Thank you"));
    const FExchangeList NPC30479{All,30479,TEXT("Alfrin"),Map(0xa9b4,108.557,45.203)};
    NPC30479.Add(TEXT("Alfrin - Bag of Rye Seed"),1,30488,TEXT("Bag of Rye Seed"),0,TEXT("Experience"),TEXT("My rye! Thank you!"));
    NPC30479.Add(TEXT("Alfrin - Bag of Wheat Seed"),1,30489,TEXT("Bag of Wheat Seed"),0,TEXT("Experience"),TEXT("My wheat! Thank you!"));
    NPC30479.Add(TEXT("Alfrin - Bag of Corn Seed"),1,30487,TEXT("Bag of Corn Seed"),0,TEXT("Experience"),TEXT("My corn! Thank you!"));
    const FExchangeList NPC31365{All,31365,TEXT("Farmer Kao"),Map(0x88bf,160.286,131.702)};
    NPC31365.Add(TEXT("Farmer Kao - Farmer Kao's Feed Bag"),40,70025,TEXT("Farmer Kao's Feed Bag"),0,TEXT("Experience"),TEXT("There it is! My chickens will be happy that their"));
    NPC31365.Add(TEXT("Farmer Kao - Farmer Kao's Shovel"),40,31368,TEXT("Farmer Kao's Shovel"),0,TEXT("Experience"),TEXT("Hey! My missing shovel! This is great. Now I won't"));
    NPC31365.Add(TEXT("Farmer Kao - Farmer Kao's Water Bucket"),40,70026,TEXT("Farmer Kao's Water Bucket"),0,TEXT("Experience"),TEXT("My water bucket! Where did you find that? This will"));
    NPC31365.Add(TEXT("Farmer Kao - Farmer Kao's Gardening Gloves"),40,70027,TEXT("Farmer Kao's Gardening Gloves"),0,TEXT("Experience"),TEXT("There they are! I've been looking for those gloves."));
    const FExchangeList NPC32841{All,32841,TEXT("Lieutenant Allandal"),Map(0x4ab5,85.0,15.0)};
    NPC32841.Add(TEXT("Lieutenant Allandal - Tumerok Record Book"),1,32713,TEXT("Tumerok Record Book"),0,TEXT("Experience"),TEXT("I shall ensure that this is brought to Queen"));
    NPC32841.Add(TEXT("Lieutenant Allandal - Castle Pietrus Log Book"),1,32714,TEXT("Castle Pietrus Log Book"),0,TEXT("Experience"),TEXT("I shall ensure that this is brought to Queen"));
    NPC32841.Add(TEXT("Lieutenant Allandal - Lord Marsan's Log Book"),1,32847,TEXT("Lord Marsan's Log Book"),0,TEXT("Experience"),TEXT("It seems the esteemed Lord Marsan may have met a"));
    const FExchangeList NPC32842{All,32842,TEXT("Lieutenant Durgan"),Map(0x2581,163.924,68.9318)};
    NPC32842.Add(TEXT("Lieutenant Durgan - Lord Marsan's Log Book"),1,32847,TEXT("Lord Marsan's Log Book"),0,TEXT("Experience"),TEXT("There is a hint of conspiracy here. You say you"));
    NPC32842.Add(TEXT("Lieutenant Durgan - Lore of the Dark Spiral for Tethana Manifesto"),126,32848,TEXT("Lore of the Dark Spiral"),32849,TEXT("Tethana Manifesto"),TEXT("I see that you have succeeded. Never in my wildest"));
    const FExchangeList NPC33966{All,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03)};
    NPC33966.Add(TEXT("Belinda du Loc - Skeletal Atlatl for Enhanced Skeletal Atlatl"),1,23534,TEXT("Skeletal Atlatl"),87141,TEXT("Enhanced Skeletal Atlatl"),TEXT("I have enhanced this item using the essence of the"),
        {{12027,TEXT("Lord of Decay")}},
        {{32.4,-22.3},{32.7,-22.4},{33.0,-22.4},{33.3,-22.6},{33.6,-22.7},{33.0,-22.7},{32.8,-23.2},{32.5,-23.5},{32.3,-23.3},{32.5,-23.1},{32.3,-22.9},{32.5,-22.7}});
    NPC33966.Add(TEXT("Belinda du Loc - Fetid Dirk for Enhanced Fetid Dirk"),1,23536,TEXT("Fetid Dirk"),33945,TEXT("Enhanced Fetid Dirk"),TEXT("I have enhanced this item using the essence of the"),
        {{12018,TEXT("Master of the Pack")}},
        {{29.3,19.0},{29.6,19.1},{30.0,19.0},{29.8,18.8},{29.9,18.5},{30.2,18.2},{30.5,17.9},{30.2,17.7},{29.7,17.3},{29.8,17.7},{29.3,18.6},{29.5,18.8}});
    NPC33966.Add(TEXT("Belinda du Loc - Osseous Mace for Enhanced Osseous Mace"),1,23537,TEXT("Osseous Mace"),33941,TEXT("Enhanced Osseous Mace"),TEXT("I have enhanced this item using the essence of the"),
        {{12026,TEXT("Dark Myrmidon")}},
        {{-57.7,-20.0},{-57.8,-20.4},{-57.6,-20.6},{-58.0,-20.8},{-58.3,-20.7},{-58.6,-20.6},{-59.3,-20.7},{-59.6,-20.7},{-59.3,-20.1},{-59.1,-20.4},{-58.9,-20.2},{-58.6,-20.3}});
    NPC33966.Add(TEXT("Belinda du Loc - Basalt Blade for Enhanced Basalt Blade"),1,23538,TEXT("Basalt Blade"),33946,TEXT("Enhanced Basalt Blade"),TEXT("I have enhanced this item using the essence of the"),
        {{11994,TEXT("Basalt Golem")}},
        {{-2.6,58.1},{-2.2,58.1},{-2.0,57.8},{-1.4,56.4},{-1.1,56.3},{-1.5,56.1},{-1.9,56.3},{-1.8,56.6},{-2.0,56.8},{-2.4,56.9},{-2.1,57.4},{-2.4,57.5}});
    NPC33966.Add(TEXT("Belinda du Loc - Serpent's Fang for Enhanced Serpent's Fang"),1,23539,TEXT("Serpent's Fang"),33942,TEXT("Enhanced Serpent's Fang"),TEXT("I have enhanced this item using the essence of the"),
        {{12020,TEXT("Cold One")}},
        {{-47.8,-39.3},{-47.5,-39.4},{-48.9,-39.9},{-49.3,-39.8},{-49.5,-40.0},{-49.7,-39.8},{-50.2,-39.8},{-50.0,-39.6},{-49.0,-39.6},{-48.9,-39.3},{-48.5,-39.4},{-48.3,-39.2}});
    NPC33966.Add(TEXT("Belinda du Loc - Soul Staff for Enhanced Soul Staff"),1,23540,TEXT("Soul Staff"),33944,TEXT("Enhanced Soul Staff"),TEXT("I have enhanced this item using the essence of the"),
        {{11996,TEXT("Lugian Warlord")}},
        {{46.5,-80.2},{46.3,-80.4},{45.8,-81.4},{46.0,-81.2},{46.2,-81.0},{46.4,-80.8},{46.7,-80.9},{47.8,-80.7},{47.5,-80.5},{47.4,-80.2},{47.1,-80.4},{46.9,-80.2}});
    NPC33966.Add(TEXT("Belinda du Loc - Crystal Sword for Enhanced Crystal Sword"),1,23541,TEXT("Crystal Sword"),33940,TEXT("Enhanced Crystal Sword"),TEXT("I have enhanced this item using the essence of the"),
        {{11987,TEXT("Sentient Fragment")}},
        {{-2.6,58.1},{-2.2,58.1},{-2.0,57.8},{-1.4,56.4},{-1.1,56.3},{-1.5,56.1},{-1.9,56.3},{-1.8,56.6},{-2.0,56.8},{-2.4,56.9},{-2.1,57.4},{-2.4,57.5}});
    NPC33966.Add(TEXT("Belinda du Loc - Energy Crown for Enhanced Energy Crown"),1,23591,TEXT("Energy Crown"),87142,TEXT("Enhanced Energy Crown"),TEXT("I have enhanced this item using the essence of the"),
        {{11988,TEXT("Pure One")}},
        {{32.4,-22.3},{32.7,-22.4},{33.0,-22.4},{33.3,-22.6},{33.6,-22.7},{33.0,-22.7},{32.8,-23.2},{32.5,-23.5},{32.3,-23.3},{32.5,-23.1},{32.3,-22.9},{32.5,-22.7}});
    NPC33966.Add(TEXT("Belinda du Loc - Gauntlets of Marksmanship for Enhanced Gauntlets of Marksmanship"),1,23592,TEXT("Gauntlets of Marksmanship"),33949,TEXT("Enhanced Gauntlets of Marksmanship"),TEXT("I have enhanced this item using the essence of the"),
        {{12006,TEXT("Swamp King")}},
        {{-47.8,-39.3},{-47.5,-39.4},{-48.9,-39.9},{-49.3,-39.8},{-49.5,-40.0},{-49.7,-39.8},{-50.2,-39.8},{-50.0,-39.6},{-49.0,-39.6},{-48.9,-39.3},{-48.5,-39.4},{-48.3,-39.2}});
    NPC33966.Add(TEXT("Belinda du Loc - Robe of the Tundra for Enhanced Robe of the Tundra"),1,23593,TEXT("Robe of the Tundra"),33950,TEXT("Enhanced Robe of the Tundra"),TEXT("I have enhanced this item using the essence of the"),
        {{12000,TEXT("Tundra Mattekar")}},
        {{55.5,-44.2},{56.2,-44.1},{56.3,-44.4},{56.2,-44.7},{56.4,-45.2},{56.1,-45.3},{55.8,-45.3},{55.5,-45.3},{55.7,-45.0},{55.9,-44.7},{55.7,-44.5},{55.4,-44.5}});
    NPC33966.Add(TEXT("Belinda du Loc - Dark Sorcerer's Phylactery for Enhanced Dark Sorcerer's Phylactery"),1,23611,TEXT("Dark Sorcerer's Phylactery"),33953,TEXT("Enhanced Dark Sorcerer's Phylactery"),TEXT("I have enhanced this item using the essence of the"),
        {{12037,TEXT("Dark Sorcerer")}},
        {{-57.7,-20.0},{-57.8,-20.4},{-57.6,-20.6},{-58.0,-20.8},{-58.3,-20.7},{-58.6,-20.6},{-59.3,-20.7},{-59.6,-20.7},{-59.3,-20.1},{-59.1,-20.4},{-58.9,-20.2},{-58.6,-20.3}});
    const FExchangeList NPC35962{All,35962,TEXT("Havala bint Mylos"),Map(0x1134,99.0,67.0)};
    NPC35962.Add(TEXT("Havala bint Mylos - Ancient Bone for Fine Atlatl Handle"),40,33987,TEXT("Ancient Bone"),87737,TEXT("Fine Atlatl Handle"),TEXT("Yes, these bones make good handles."));
    NPC35962.Add(TEXT("Havala bint Mylos - Hardened Bone for Superb Atlatl Handle"),40,33989,TEXT("Hardened Bone"),87738,TEXT("Superb Atlatl Handle"),TEXT("Yes, this bone has the kind of tensile strength"));
    NPC35962.Add(TEXT("Havala bint Mylos - Fossilized Bone for Exquisite Atlatl Handle"),40,33988,TEXT("Fossilized Bone"),87739,TEXT("Exquisite Atlatl Handle"),TEXT("My yes, this bone will make an astoundingly good"));
    const FExchangeList NPC37400{All,37400,TEXT("Merwart Mundagurg"),Map(0x1134,31.3122,163.329)};
    NPC37400.Add(TEXT("Merwart Mundagurg - Platinum Golem Heart for Carved Platinum Heart"),1,23202,TEXT("Platinum Golem Heart"),87476,TEXT("Carved Platinum Heart"),TEXT("Oh! You want improve Club of Surprising Cunning? I"),
        {{7097,TEXT("Platinum Golem")}},
        {{-77.9,-60.5},{-77.9,-60.9},{-77.4,-60.7},{-77.0,-60.5},{-77.0,-60.8},{-76.7,-60.8},{-76.6,-60.5},{-76.1,-60.3},{-76.4,-60.3},{-76.8,-60.2},{-77.3,-60.3},{-77.5,-60.1}});
}

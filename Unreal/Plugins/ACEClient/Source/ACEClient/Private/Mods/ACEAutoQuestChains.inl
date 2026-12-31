// ACE world give/use emotes. Link only known producers. A repeatable
// trade and a quest update can share an item but have different outcomes.
static void AppendChains(TArray<FQuest>& All)
{
    auto Follow=[&](FQuest Q,uint32 Producer)
    {
        Q.SourceNPC=Producer;
        All.Add(MoveTemp(Q));
    };
    auto ReuseHunt=[&](FQuest Q)
    {
        const auto* Source=All.FindByPredicate([&](const FQuest& Candidate)
        {
            return Candidate.TrophyHunt()&&Candidate.Offers.Num()==1&&
                Candidate.Offers[0].WCID==Q.Offers[0].WCID;
        });
        check(Source);
        Q.Targets=Source->Targets;
        Q.Patrol=Source->Patrol;
        All.Add(MoveTemp(Q));
    };
    for(auto& Q:All)if(Q.NPC==37602)Q.KillReward=37618;
    for(auto& Q:All)if(Q.Prerequisite==TEXT("spoketojondor"))
        Q.Contacts={{37610,TEXT("Jondor Torgren"),0x80900014,{54.0,94.4866,124.005},0,0,TEXT("Perhaps you could help a simple scholar"),TEXT("If you have a manifesto")}};
    All.Add(FQuest{TEXT("Yaraq - Ahyara's Congratulations"),TEXT("yaraqahyaraletter"),{},1,5177,TEXT("Ahyara"),Map(0x8064,152.281,158.103),
        {},0,{},{},TEXT("My apologies for the length of the errand.  I"),TEXT("But you just gave me her letter!  Maybe if you"),{},{{5172,TEXT("Thank You Note"),0,TEXT("Experience, pyreals and a potion")}}});
    All.Last().Contacts={
        {5177,TEXT("Ahyara"),0x80640100,{152.281,158.103,27.705},0,5168,TEXT("My friend Mara al-Luq in Yaraq has just receiv")},
        {5180,TEXT("Nasun ibn Tifar"),0x7d680103,{130.769,33.2556,9.705},5168,5169,TEXT("As ever, Ahyara is swifter to act than I.  Ah")},
        {5179,TEXT("Mara al-Luq"),0x7d64013e,{85.6987,66.45,12.005},5169,5172,TEXT("How kind of Ahyara to think of me! Could you c")}};
    All.Add(FQuest{TEXT("Yaraq - Nasun's Congratulations"),TEXT("yaraqnasunletter"),{},1,5180,TEXT("Nasun ibn Tifar"),Map(0x7d68,130.769,33.2556),
        {},0,{},{},TEXT("Ah, Mara's spirit is as lovely as her face!  Y"),TEXT("But you just gave me her letter!  Maybe if you"),{},{{5173,TEXT("Thank You Note"),0,TEXT("Experience, pyreals and a potion")}}});
    All.Last().Contacts={
        {5180,TEXT("Nasun ibn Tifar"),0x7d680103,{130.769,33.2556,9.705},0,5170,TEXT("My friend Mara al-Luq, the flower of Yaraq, ha")},
        {5177,TEXT("Ahyara"),0x80640100,{152.281,158.103,27.705},5170,5171,TEXT("Ha!  Only for fair Mara would Nasun write soon")},
        {5179,TEXT("Mara al-Luq"),0x7d64013e,{85.6987,66.45,12.005},5171,5173,TEXT("Oh, what a sweet man Nasun is! I wish I could")}};
    All.Add(FQuest{TEXT("Ji Ra Ping's Letter - Water Temple Key"),{},{},1,5121,TEXT("Shin Ro"),Map(0xe53e,83.112,5.9495),
        {},0,{},{},TEXT("Oh, another letter from Ji-Ra?  My thanks.  If"),{},{},{{5125,TEXT("Letter to Shin Ro"),5757,TEXT("Key")}}});
    All.Last().Contacts={
        {5120,TEXT("Ji Ra Ping"),0xe542010d,{106.551,18.515,56.805},0,5125,TEXT("Can you please help me?  Here is the letter I")}};
    All.Add(FQuest{TEXT("Mindorla's Letter to Celcynd"),TEXT("rithwicmindorlaletter"),{},1,4795,TEXT("Celcynd the Dour"),Map(0xc88c,16.6925,147.142),
        {},0,{},{},TEXT("Oh, Mindorla!  Well, I suppose you want a rewa"),TEXT("Bah, I have no time for you now!  Maybe come a"),{},{{4798,TEXT("Letter to Celcynd"),0,TEXT("Experience, pyreals and a potion")}}});
    All.Last().Contacts={
        {4796,TEXT("Mindorla"),0xcc8c010a,{40.6375,36.9174,29.005},0,4798,TEXT("Have you been to Rithwic yet?  I'd like you to")}};
    ReuseHunt(FQuest{TEXT("Drudge Charm - Sarqah's Letter"),TEXT("sarqahdrudgecharmquest"),{},1,5154,TEXT("Sarqah bint Ak"),Map(0x905c,84.8786,61.4641),
        {},0,{},{},TEXT("Thank you.  I turn these in to Collectors for"),TEXT("Thank you, but I have enough for now.  Why don"),{},{{3669,TEXT("Drudge Charm"),5160,TEXT("Lazily Scrawled Note")}}});
    Follow(FQuest{TEXT("Jilsaya's Key - Sarqah's Letter"),{},{},1,5152,TEXT("Jilsaya bint Dah"),Map(0x9058,54.5396,54.4963),
        {},0,{},{},TEXT("You have helped Sarqah!  Thank you.  I have a"),{},{},{{5160,TEXT("Lazily Scrawled Note"),5157,TEXT("Jilsaya's Key")}}},5154);
    ReuseHunt(FQuest{TEXT("Ice Tachi - Ivory Crafter"),TEXT("icetachiturnedin"),{},10,3926,TEXT("Ivory Crafter"),Map(0x1134,66.2035,80.434),
        {},0,{},{},TEXT("What a lovely piece of work! Look at the inlay"),TEXT("Thank you, but I have plenty to study for at l"),{},{{1435,TEXT("Ice Tachi"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Acid Axe - Ivory Crafter"),TEXT("acidaxeturnedin"),{},35,3926,TEXT("Ivory Crafter"),Map(0x1134,66.2035,80.434),
        {},0,{},{},TEXT("What a lovely piece of work! Look at the inlay"),TEXT("Thank you, but I have plenty to study for at l"),{},{{1439,TEXT("Acid Axe"),0,TEXT("Experience")}}});
    Follow(FQuest{TEXT("Celcynd's Ring - Return to Brentsella"),TEXT("rithwiccelcyndring"),{},40,4794,TEXT("Brentsella"),Map(0xc888,41.499,180.1),
        {},0,{},{},TEXT("Oh, memories.   I didn't really want it back,"),TEXT("I grow tired of these love games.  Maybe tomor"),{},{{4792,TEXT("Celcynd's Ring"),44716,TEXT("Experience, gambling token and tonic")}}},4795);
    Follow(FQuest{TEXT("Celcynd's Ring - Return to Mindorla"),TEXT("rithwiccelcyndring"),{},40,4796,TEXT("Mindorla"),Map(0xcc8c,40.6375,36.9174),
        {},0,{},{},TEXT("Why that ungrateful...er, thank you for bringi"),TEXT("You dare mock my pain when my wounds are fresh"),{},{{4792,TEXT("Celcynd's Ring"),44716,TEXT("Experience, gambling token and tonic")}}},4795);
    Follow(FQuest{TEXT("Banderling Aggressor Backpack - Collector (Aggressor Token)"),{},{},1,3918,TEXT("Collector"),Map(0x9058,111.103,139.002),
        {},0,{},{},TEXT("You're in luck. I was able to procure a few of"),{},{},{{25535,TEXT("Aggressor Token"),25530,TEXT("Banderling Aggressor Backpack")}}},3918);
    Follow(FQuest{TEXT("Banderling Antagonist Backpack - Collector (Antagonist Token)"),{},{},1,3918,TEXT("Collector"),Map(0x9058,111.103,139.002),
        {},0,{},{},TEXT("You're in luck. I was able to procure a few of"),{},{},{{25536,TEXT("Antagonist Token"),25533,TEXT("Banderling Antagonist Backpack")}}},3918);
    Follow(FQuest{TEXT("Banderling Slayer Backpack - Collector (Slayer Token)"),{},{},1,3918,TEXT("Collector"),Map(0x9058,111.103,139.002),
        {},0,{},{},TEXT("You're in luck. I was able to procure a few of"),{},{},{{25538,TEXT("Slayer Token"),25532,TEXT("Banderling Slayer Backpack")}}},3918);
    Follow(FQuest{TEXT("Banderling Predator Backpack - Collector (Predator Token)"),{},{},1,3918,TEXT("Collector"),Map(0x9058,111.103,139.002),
        {},0,{},{},TEXT("You're in luck. I was able to procure a few of"),{},{},{{25537,TEXT("Predator Token"),25531,TEXT("Banderling Predator Backpack")}}},3918);
    Follow(FQuest{TEXT("Hoary Mattekar Over-robe - Yi Yo-Jin (Hoary Mattekar Robe)"),{},{},1,5898,TEXT("Yi Yo-Jin"),Map(0x95d6,85.8443,66.2263),
        {},0,{},{},TEXT("Yes, there's enough material here for me to le"),{},{},{{5893,TEXT("Hoary Mattekar Robe"),45031,TEXT("Hoary Mattekar Over-robe")}}},5898);
    Follow(FQuest{TEXT("Enhanced Robe of the Tundra - Yi Yo-Jin (Enhanced Robe of the Tundra)"),{},{},1,5898,TEXT("Yi Yo-Jin"),Map(0x95d6,85.8443,66.2263),
        {},0,{},{},TEXT("What is this? It seems to be a poorly modified"),{},{},{{33950,TEXT("Enhanced Robe of the Tundra"),33952,TEXT("Enhanced Robe of the Tundra")}}},33966);
    Follow(FQuest{TEXT("Drudge Wand - Janda Sulifiya (Drudge Mask)"),{},{},1,8403,TEXT("Janda Sulifiya"),Map(0x8588,39.194,139.596),
        {},0,{},{},TEXT("Considering that you do not seem pleased with"),{},{},{{8149,TEXT("Drudge Mask"),12221,TEXT("Drudge Wand")}}},8403);
    Follow(FQuest{TEXT("Mosswart Wand - Janda Sulifiya (Mosswart Mask)"),{},{},1,8403,TEXT("Janda Sulifiya"),Map(0x8588,39.194,139.596),
        {},0,{},{},TEXT("Considering that you do not seem pleased with"),{},{},{{8150,TEXT("Mosswart Mask"),12222,TEXT("Mosswart Wand")}}},12204);
    Follow(FQuest{TEXT("Banderling Wand - Janda Sulifiya (Banderling Mask)"),{},{},1,8403,TEXT("Janda Sulifiya"),Map(0x8588,39.194,139.596),
        {},0,{},{},TEXT("Considering that you do not seem pleased with"),{},{},{{8148,TEXT("Banderling Mask"),12220,TEXT("Banderling Wand")}}},12204);
    Follow(FQuest{TEXT("Skull Wand - Janda Sulifiya (Skull Mask)"),{},{},1,8403,TEXT("Janda Sulifiya"),Map(0x8588,39.194,139.596),
        {},0,{},{},TEXT("Considering that you do not seem pleased with"),{},{},{{8151,TEXT("Skull Mask"),12223,TEXT("Skull Wand")}}},8403);
    Follow(FQuest{TEXT("Exchange Fine Bone Handle for XP - Yuan Hanzu"),{},{},40,7241,TEXT("Yuan Hanzu"),Map(0x1134,103.419,66.3338),
        {},0,{},{},TEXT("Alright, I'll just take that then. Here are a"),{},{},{{33984,TEXT("Fine Bone Handle"),0,TEXT("Experience")}}},7241);
    Follow(FQuest{TEXT("Exchange Superb Bone Handle for XP - Yuan Hanzu"),{},{},40,7241,TEXT("Yuan Hanzu"),Map(0x1134,103.419,66.3338),
        {},0,{},{},TEXT("Alright, I'll just take that then. Here are a"),{},{},{{33983,TEXT("Superb Bone Handle"),0,TEXT("Experience")}}},7241);
    Follow(FQuest{TEXT("Exchange Exquisite Bone Handle for XP - Yuan Hanzu"),{},{},40,7241,TEXT("Yuan Hanzu"),Map(0x1134,103.419,66.3338),
        {},0,{},{},TEXT("Alright, I'll just take that then. Here are a"),{},{},{{33982,TEXT("Exquisite Bone Handle"),0,TEXT("Experience")}}},7241);
    Follow(FQuest{TEXT("Exchange Fine Atlatl Handle for XP - Havala bint Mylos"),{},{},40,35962,TEXT("Havala bint Mylos"),Map(0x1134,99.0,67.0),
        {},0,{},{},TEXT("Alright, I'll just take that then. Here are a"),{},{},{{87737,TEXT("Fine Atlatl Handle"),0,TEXT("Experience")}}},35962);
    Follow(FQuest{TEXT("Exchange Superb Atlatl Handle for XP - Havala bint Mylos"),{},{},40,35962,TEXT("Havala bint Mylos"),Map(0x1134,99.0,67.0),
        {},0,{},{},TEXT("Alright, I'll just take that then. Here are a"),{},{},{{87738,TEXT("Superb Atlatl Handle"),0,TEXT("Experience")}}},35962);
    Follow(FQuest{TEXT("Exchange Exquisite Atlatl Handle for XP - Havala bint Mylos"),{},{},40,35962,TEXT("Havala bint Mylos"),Map(0x1134,99.0,67.0),
        {},0,{},{},TEXT("Alright, I'll just take that then. Here are a"),{},{},{{87739,TEXT("Exquisite Atlatl Handle"),0,TEXT("Experience")}}},35962);
    Follow(FQuest{TEXT("Exchange Enhanced Basalt Blade for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33946,TEXT("Enhanced Basalt Blade"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Crystal Sword for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33940,TEXT("Enhanced Crystal Sword"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Dark Sorcerer's Phylactery for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33953,TEXT("Enhanced Dark Sorcerer's Phylactery"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Energy Crown for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{87142,TEXT("Enhanced Energy Crown"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Fetid Dirk for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33945,TEXT("Enhanced Fetid Dirk"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Gauntlets of Marksmanship for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33949,TEXT("Enhanced Gauntlets of Marksmanship"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Enhanced Obsidian Axe - Belinda du Loc (Obsidian Axe)"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("Belinda du Loc tells you, \"I have enhanced thi"),{},{},{{23535,TEXT("Obsidian Axe"),87143,TEXT("Enhanced Obsidian Axe")}}},3918);
    Follow(FQuest{TEXT("Exchange Enhanced Osseous Mace for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33941,TEXT("Enhanced Osseous Mace"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Robe of the Tundra for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33950,TEXT("Enhanced Robe of the Tundra"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Serpent's Fang for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33942,TEXT("Enhanced Serpent's Fang"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Skeletal Atlatl for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{87141,TEXT("Enhanced Skeletal Atlatl"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Enhanced Soul Staff for XP - Belinda du Loc"),{},{},1,33966,TEXT("Belinda du Loc"),Map(0x64d5,84.8583,111.03),
        {},0,{},{},TEXT("I see you didn't want to keep this, that's a s"),{},{},{{33944,TEXT("Enhanced Soul Staff"),0,TEXT("Experience")}}},33966);
    Follow(FQuest{TEXT("Exchange Lilitha's Bow for XP - Eldrista the Adventurer"),{},{},1,22818,TEXT("Eldrista the Adventurer"),Map(0xa9ac,37.0194,14.6406),
        {},0,{},{},TEXT("Not the archer type, huh? Ah well, I guess I c"),{},{},{{38050,TEXT("Lilitha's Bow"),0,TEXT("Experience")}}},22818);
    Follow(FQuest{TEXT("Fishing Pole - Tackle Master (Golem Jo)"),{},{},1,23336,TEXT("Tackle Master"),Map(0xaab5,2.4279,33.2866),
        {},0,{},{},TEXT("Oh, you found one! Nice length, good flex, aye"),{},{},{{3718,TEXT("Golem Jo"),22256,TEXT("Fishing Pole")}}},24216);
    Follow(FQuest{TEXT("Gem of Stillness - Xavier, Royal Guard (Missive to the World Shaper)"),{},{},20,25682,TEXT("Xavier, Royal Guard"),Map(0xb780,59.3315,58.7778),
        {},0,{},{},TEXT("Your efforts are appreciated."),{},{},{{25690,TEXT("Missive to the World Shaper"),9193,TEXT("Gem of Stillness")}}},5695);
    Follow(FQuest{TEXT("Exchange Shield of the Strathelar Elite for XP - Lieutenant Allandal"),{},{},126,32841,TEXT("Lieutenant Allandal"),Map(0x4ab5,85.0,15.0),
        {},0,{},{},TEXT("You wish not to bear the elite shield? As you"),{},{},{{32839,TEXT("Shield of the Strathelar Elite"),0,TEXT("Experience")}}},32841);
    Follow(FQuest{TEXT("Exchange Tethana Manifesto for XP - Lieutenant Durgan"),{},{},126,32842,TEXT("Lieutenant Durgan"),Map(0x2581,163.924,68.9318),
        {},0,{},{},TEXT("Although I am disappointed that you do not wis"),{},{},{{32849,TEXT("Tethana Manifesto"),0,TEXT("Experience")}}},32842);
    Follow(FQuest{TEXT("Exchange Green Mire Yari for XP - Hiro Ishigame"),{},{},1,38045,TEXT("Hiro Ishigame"),Map(0xda55,81.415,63.2578),
        {},0,{},{},TEXT("Very well, if you do not wish to keep the repa"),{},{},{{38048,TEXT("Green Mire Yari"),0,TEXT("Experience")}}},38045);
    Follow(FQuest{TEXT("Exchange Green Mire Yoroi Cuirass for XP - Hiro Ishigame"),{},{},1,38045,TEXT("Hiro Ishigame"),Map(0xda55,81.415,63.2578),
        {},0,{},{},TEXT("Very well, if you do not wish to keep the repa"),{},{},{{38044,TEXT("Green Mire Yoroi Cuirass"),0,TEXT("Experience")}}},38045);
    All.Add(FQuest{TEXT("Effigy Foundry - Banderling for Experience"),TEXT("coilbanderlinggiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19209,TEXT("Bronze Coil from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Banderling for Oxidized Statue"),TEXT("housestatuebanderlinggiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A coil from one of those Bronze Banderling sta"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19209,TEXT("Bronze Coil from a Statue"),19220,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Ben Ten for Experience"),TEXT("coilbentengiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19210,TEXT("Bronze Coil from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Ben Ten for Oxidized Statue"),TEXT("housestatuebentengiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A coil from one of those Bronze Ben Ten statue"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19210,TEXT("Bronze Coil from a Statue"),19222,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Sclavus for Experience"),TEXT("coilsclavusgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19211,TEXT("Bronze Coil from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Sclavus for Oxidized Statue"),TEXT("housestatuesclavusgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A coil from one of those Bronze Sclavus statue"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19211,TEXT("Bronze Coil from a Statue"),19236,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Skeleton for Experience"),TEXT("coilskeletongiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19212,TEXT("Bronze Coil from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Skeleton for Oxidized Statue"),TEXT("housestatueskeletongiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A coil from one of those Bronze Skeleton statu"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19212,TEXT("Bronze Coil from a Statue"),19240,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Thorsten Cragstone for Experience"),TEXT("coilthorstengiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19213,TEXT("Bronze Coil from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Thorsten Cragstone for Oxidized Statue"),TEXT("housestatuethorstengiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A coil from one of those Bronze Thorsten Crags"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19213,TEXT("Bronze Coil from a Statue"),19242,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Zharalim for Experience"),TEXT("coilzharalimgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19214,TEXT("Bronze Coil from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Effigy Foundry - Zharalim for Oxidized Statue"),TEXT("housestatuezharalimgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A coil from one of those Bronze Zharalim statu"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19214,TEXT("Bronze Coil from a Statue"),19248,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Drudge for Experience"),TEXT("geardrudgegiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19215,TEXT("Bronze Gear from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Drudge for Oxidized Statue"),TEXT("housestatuedrudgegiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A gear from one of those Bronze Drudge statues"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19215,TEXT("Bronze Gear from a Statue"),19224,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Gromnie for Experience"),TEXT("geargromniegiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19216,TEXT("Bronze Gear from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Gromnie for Oxidized Statue"),TEXT("housestatuegromniegiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A gear from one of those Bronze Gromnie statue"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19216,TEXT("Bronze Gear from a Statue"),19230,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Mosswart for Experience"),TEXT("gearmosswartgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19217,TEXT("Bronze Gear from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Mosswart for Oxidized Statue"),TEXT("housestatuemosswartgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A gear from one of those Bronze Mosswart statu"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19217,TEXT("Bronze Gear from a Statue"),19232,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mannikin Foundry - Reedshark for Oxidized Statue"),TEXT("housestatuereedsharkgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A gear from one of those Bronze Reedshark stat"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19218,TEXT("Bronze Gear from a Statue"),19234,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Colossus Foundry - Grievver for Experience"),TEXT("nutboltgrievvergiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19249,TEXT("Bronze Nuts and Bolts from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Colossus Foundry - Grievver for Oxidized Statue"),TEXT("housestatuegrievvergiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("Nuts and bolts from one of those Bronze Grievv"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19249,TEXT("Bronze Nuts and Bolts from a Statue"),19228,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Colossus Foundry - Shadow for Experience"),TEXT("nutboltshadowgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19250,TEXT("Bronze Nuts and Bolts from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Colossus Foundry - Shadow for Oxidized Statue"),TEXT("housestatueshadowgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("Nuts and bolts from one of those Bronze Shadow"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19250,TEXT("Bronze Nuts and Bolts from a Statue"),19238,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Colossus Foundry - Virindi for Experience"),TEXT("nutboltvirindigiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19251,TEXT("Bronze Nuts and Bolts from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Colossus Foundry - Virindi for Oxidized Statue"),TEXT("housestatuevirindigiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("Nuts and bolts from one of those Bronze Virind"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19251,TEXT("Bronze Nuts and Bolts from a Statue"),19246,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Golem for Experience"),TEXT("springgolemgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19252,TEXT("Bronze Spring from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Golem for Oxidized Statue"),TEXT("housestatuegolemgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A spring from one of those Bronze Golem statue"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19252,TEXT("Bronze Spring from a Statue"),19226,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Sclavus for Experience"),TEXT("springsclavusgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19253,TEXT("Bronze Spring from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Sclavus for Oxidized Statue"),TEXT("housestatuesclavushighgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A spring from one of those Bronze Sclavus stat"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19253,TEXT("Bronze Spring from a Statue"),19236,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Skeleton for Experience"),TEXT("springskeletongiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19254,TEXT("Bronze Spring from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Skeleton for Oxidized Statue"),TEXT("housestatueskeletonhighgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A spring from one of those Bronze Skeleton sta"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19254,TEXT("Bronze Spring from a Statue"),19240,TEXT("Oxidized Statue")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Tumerok for Experience"),TEXT("springtumerokgiven"),{},1,16892,TEXT("Arcanum Researcher"),Map(0x7f90,106.917,163.318),
        {},0,{},{},TEXT("The Arcanum will surely be interested in this"),TEXT("I'm sorry--I have to spend the day packing up"),{},{{19255,TEXT("Bronze Spring from a Statue"),0,TEXT("Experience")}}});
    All.Add(FQuest{TEXT("Mammet Foundry - Tumerok for Oxidized Statue"),TEXT("housestatuetumerokgiven"),{},1,19354,TEXT("Bhab, Arcanum Tinkerer"),Map(0x934b,35.0927,84.9939),
        {},0,{},{},TEXT("A spring from one of those Bronze Tumerok stat"),TEXT("I'm afraid I'm all out of spare parts at the m"),{},{{19255,TEXT("Bronze Spring from a Statue"),19244,TEXT("Oxidized Statue")}}});
    // Larinne distributes all four letters together. Collect every reply
    // before returning. The fourth distinct hand-in gives the pet token.
    const TArray<FContactStep> Post={
        {33939,TEXT("Larinne Kerendova"),0xb0ab0100,{108.646,87.2406,58.005},0,33926,TEXT("Take these letters, bring back word")},
        {28856,TEXT("Renald the Eldest"),0xa9b40029,{128.52,4.9548,94.005},33926,33933,TEXT("Another shipment of Ursuin toys, eh? She goes")},
        {32834,TEXT("Turien Di Furza"),0x32d9003a,{186.794,46.1104,52.005},33927,33934,TEXT("This paperwork seems in order. Though, why she")},
        {5197,TEXT("Nen Ai"),0xd8530100,{79.454,186.352,36.41},33928,33932,TEXT("Oh my, more food for the little Drudges? I hop")},
        {5366,TEXT("Ma'yad ibn Ibsar"),0x7d64013e,{89.9014,62.067,12.005},33929,33931,TEXT("So, Ms. Kerendova needs another shipment of En")},
        {33939,TEXT("Larinne Kerendova"),0xb0ab0100,{108.646,87.2406,58.005},33933,0,TEXT("Thank you. With the toys Renald carves for me,")},
        {33939,TEXT("Larinne Kerendova"),0xb0ab0100,{108.646,87.2406,58.005},33934,0,TEXT("Excellent. With that paperwork filed, I'll be")},
        {33939,TEXT("Larinne Kerendova"),0xb0ab0100,{108.646,87.2406,58.005},33932,0,TEXT("Great! The Drudge Chow she makes is second to")},
        {33939,TEXT("Larinne Kerendova"),0xb0ab0100,{108.646,87.2406,58.005},33931,0,TEXT("Beautiful! With that shipment of enchanted san")}};
    All.Add(FQuest{TEXT("Pet Shop - Armoredillo Egg"),{},{},1,33935,TEXT("Gharon al-Bhavarn"),Map(0xb0ab,112.602,80.3107),
        {},0,{},{},TEXT("An Armoredillo Pup, eh? Very well. Just rememb"),{},{},{{33930,TEXT("Baby Pet Token"),33923,TEXT("Armoredillo Egg")}}});
    All.Last().Contacts=Post;
    All.Add(FQuest{TEXT("Pet Shop - Baby Drudge Crate"),{},{},1,33936,TEXT("Ma-Kii"),Map(0xb0ab,108.022,86.3692),
        {},0,{},{},TEXT("A fine baby Drudge for a fine adventurer with"),{},{},{{33930,TEXT("Baby Pet Token"),33919,TEXT("Baby Drudge Crate")}}});
    All.Last().Contacts=Post;
    All.Add(FQuest{TEXT("Pet Shop - Baby Thrungus Crate"),{},{},1,33937,TEXT("Elise Du Ricard"),Map(0xb0ab,118.563,84.5189),
        {},0,{},{},TEXT("A baby Thrungus, eh? Very well. Just remember,"),{},{},{{33930,TEXT("Baby Pet Token"),33924,TEXT("Baby Thrungus Crate")}}});
    All.Last().Contacts=Post;
    All.Add(FQuest{TEXT("Pet Shop - Ursuin Cub Kennel"),{},{},1,33938,TEXT("Tamara Mistrunner"),Map(0xb0ab,116.858,76.3493),
        {},0,{},{},TEXT("A Ursuin Cub, eh? Very well. Just remember, if"),{},{},{{33930,TEXT("Baby Pet Token"),33925,TEXT("Ursuin Cub Kennel")}}});
    All.Last().Contacts=Post;
    // One letter per scout, one manifesto per society. Jondor returns
    // each book after copying it and records three distinct credit bits.
    All.Add(FQuest{TEXT("Jondor Torgren - Three Society Manifestos"),TEXT("jondorturninwait"),{},1,
        37610,TEXT("Jondor Torgren"),Map(0x8090,54,94.4866),{},0,{},{},
        TEXT("There, I've copied what I need"),TEXT("You've already shown me")});
    All.Last().Contacts={
        {37610,TEXT("Jondor Torgren"),0x80900014,{54.0,94.4866,124.005},0,0,TEXT("Perhaps you could help a simple scholar"),TEXT("If you have a manifesto")},
        {37603,TEXT("Kousu Temo"),0x482f001a,{94.1891,26.8929,4.005},0,0,TEXT("Ah, so that curious Arcanum scholar sent you.")},
        {37603,TEXT("Kousu Temo"),0x482f001a,{94.1891,26.8929,4.005},80301,37619,TEXT("Ah, the ancient scepter of Menilesh... Barely")},
        {37607,TEXT("Jawaq ibn Janath"),0x4a2d0027,{98.534,162.535,8.005},0,0,TEXT("Ah, that Arcanum scholar sent you to find out")},
        {37607,TEXT("Jawaq ibn Janath"),0x4a2d0027,{98.534,162.535,8.005},80300,80302,TEXT("I am well pleased. It brings a savage joy to m")},
        {37599,TEXT("Joku Shunja"),0x1134001b,{91.0,55.4,45.605},37618,37614,TEXT("So, Candrus tells me in this note that you hel")},
        {37598,TEXT("Qurakh al-Taal"),0x11340025,{118.0,105.0,42.005},37619,37615,TEXT("Young Temo's note tells me that you helped him")},
        {37600,TEXT("Vierana du Canamorra"),0x11340111,{137.373,82.534,42.005},80302,37616,TEXT("I see you have been of use to one of my scouts")},
        {37610,TEXT("Jondor Torgren"),0x80900014,{54.0,94.4866,124.005},37614,37614,TEXT("There, I've copied what I need")},
        {37610,TEXT("Jondor Torgren"),0x80900014,{54.0,94.4866,124.005},37615,37615,TEXT("There, I've copied what I need")},
        {37610,TEXT("Jondor Torgren"),0x80900014,{54.0,94.4866,124.005},37616,37616,TEXT("There, I've copied what I need")}};
    // Copy the stops before adding entries, which can reallocate All.
    const auto Scouts=All.Last().Contacts;
    All.Add(FQuest{TEXT("Blight Rat - Eldrytch Web Letter"),TEXT("temoscepterwait"),{},1,37603,TEXT("Kousu Temo"),Map(0x482f,94.1891,26.8929),
        {},0,{},{},Scouts[2].Reply,{},{},{{80301,TEXT("Scepter of Menilesh"),37619,TEXT("Eldrytch Web Letter of Introduction")}}});
    All.Last().Contacts={Scouts[0],Scouts[1]};
    Follow(FQuest{TEXT("Canon of the Eldrytch Web"),{},{},1,37598,TEXT("Qurakh al-Taal"),Map(0x1134,118,105),
        {},0,{},{},Scouts[6].Reply,{},{},{{37619,TEXT("Eldrytch Web Letter of Introduction"),37615,TEXT("Canon of the Eldrytch Web")}}},37603);
    Follow(FQuest{TEXT("Principles of the Celestial Hand"),{},{},1,37599,TEXT("Joku Shunja"),Map(0x1134,91,55.4),
        {},0,{},{},Scouts[5].Reply,{},{},{{37618,TEXT("Celestial Hand Letter of Introduction"),37614,TEXT("Principles of the Celestial Hand")}}},37602);
    All.Add(FQuest{TEXT("Blight Lictor - Radiant Blood Letter"),TEXT("jawaqheadwait"),{},1,37607,TEXT("Jawaq ibn Janath"),Map(0x4a2d,98.534,162.535),
        {},0,{},{},Scouts[4].Reply,{},{},{{80300,TEXT("Blight Lictor's Head"),80302,TEXT("Radiant Blood Letter of Introduction")}}});
    All.Last().Contacts={Scouts[0],Scouts[3]};
    Follow(FQuest{TEXT("Tenets of the Radiant Blood"),{},{},1,37600,TEXT("Vierana du Canamorra"),Map(0x1134,137.373,82.534),
        {},0,{},{},Scouts[7].Reply,{},{},{{80302,TEXT("Radiant Blood Letter of Introduction"),37616,TEXT("Tenets of the Radiant Blood")}}},37607);

    // The small hand-ins are independent XP awards. Their pickup flags
    // are not proof of the final boss delivery. Keep a trophy-only option.
    FQuest Alfrin{TEXT("Alfrin's Stolen Supplies"),TEXT("drudgehideoutcompleted_1111"),{},1,30479,TEXT("Alfrin"),Map(0xa9b4,108.557,45.203),
        {},0,{},{},TEXT("You killed that brute that stole my seed!"),{},{},{{30486,TEXT("Robber Baron Head"),0,TEXT("Experience")}}};
    FQuest Kao{TEXT("Farmer Kao's Plea for Help"),{},{},40,31365,TEXT("Farmer Kao"),Map(0x88bf,160.286,131.702),
        {},0,{},{},TEXT("This is some of my finest craftsmanship."),{},{},{{70028,TEXT("Head of Fazenda Terror"),31366,TEXT("Decorative Ursuin Head")}}};
    auto Delivery=[&](FQuest& Job,const TCHAR* Name,uint32 Cell,FVector Point,const TCHAR* Intro)
    {
        auto Trophy=Job;
        Trophy.Name+=TEXT(" - Head only");
        All.Add(MoveTemp(Trophy));
        Job.GatherAll=true;
        Job.Contacts.Add({Job.NPC,Name,Cell,Point,0,0,Intro});
    };
    const FVector Inn(108.557,45.203,94.005),Farm(160.286,131.702,90.005);
    Delivery(Alfrin,TEXT("Alfrin"),0xa9b40169,Inn,TEXT("If you could retrieve my seed bags for me"));
    Alfrin.Contacts.Append({
        {30479,TEXT("Alfrin"),0xa9b40169,Inn,30488,0,TEXT("My rye! Thank you!")},
        {30479,TEXT("Alfrin"),0xa9b40169,Inn,30489,0,TEXT("My wheat! Thank you!")},
        {30479,TEXT("Alfrin"),0xa9b40169,Inn,30487,0,TEXT("My corn! Thank you!")}});
    All.Add(MoveTemp(Alfrin));
    Delivery(Kao,TEXT("Farmer Kao"),0x88bf0036,Farm,TEXT("My crops! My livestock!"));
    Kao.Contacts.Append({
        {31365,TEXT("Farmer Kao"),0x88bf0036,Farm,70025,0,TEXT("There it is! My chickens will be happy")},
        {31365,TEXT("Farmer Kao"),0x88bf0036,Farm,31368,0,TEXT("Hey! My missing shovel!")},
        {31365,TEXT("Farmer Kao"),0x88bf0036,Farm,70026,0,TEXT("My water bucket! Where did you find that?")},
        {31365,TEXT("Farmer Kao"),0x88bf0036,Farm,70027,0,TEXT("There they are! I've been looking for those gloves.")}});
    All.Add(MoveTemp(Kao));

    // Braid Mansion has six loose items and two chest contents. Hand in
    // the Yaoji last because only that exchange stamps the completion flag.
    const FVector Tavern(134.126,111.581,20.005);
    FQuest Lou{TEXT("Lou Ka's Stolen Items"),TEXT("braidmansionruincompleted_1111"),{},1,5195,TEXT("Lou Ka"),Map(0xda55,Tavern.X,Tavern.Y),
        {},0,{},{},TEXT("You have recovered my yaoji! Thank you so much!"),{},{},{{5190,TEXT("Lou Ka's Yaoji"),0,TEXT("Experience")}}};
    Lou.GatherAll=true;
    Lou.Contacts={{5195,TEXT("Lou Ka"),0xda550177,Tavern,0,0,TEXT("Those thieving mosswarts have made off with my yaoji")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,30496,0,TEXT("I never thought I'd see this again!")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,30497,0,TEXT("Ah, my favorite katar.")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,30498,0,TEXT("The mosswarts love to throw these")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,30494,0,TEXT("This is Bai Den's favorite bracelet.")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,30495,26483,TEXT("You have our sincere thanks for returning this to us.")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,5186,0,TEXT("Bai Den will be thrilled to have this back!")},
        {5195,TEXT("Lou Ka"),0xda550177,Tavern,30493,0,TEXT("Bai Den was given this ring by his mother.")}};
    All.Add(MoveTemp(Lou));

    // The preliminary report (28119) has a refusal emote. Only the ten
    // subsequent reports have a Give branch and distinct item rewards.
    const FVector Pub(124.32,90.0065,42.005);
    const TCHAR* Reply=TEXT("This will provide us with more information");
    FQuest History{TEXT("Hidden Entrance - All ten rewards"),{},{},80,28094,TEXT("Ydnew"),Map(0xb470,Pub.X,Pub.Y),
        {},0,{},{},Reply,{},{},{{28129,TEXT("Report to Niarltah"),28075,TEXT("Clasp of the Arm")}}};
    History.GatherAll=true;
    // Ydnew's ordinary greeting is informational and sets no access flag.
    // Using her can instead finish RoadsUndercoverAntius. Only give reports.
    constexpr uint32 Rewards[]={28068,28069,28070,28071,28072,28076,28078,28077,28074};
    for(uint32 Id=28120;Id<28129;++Id)
        History.Contacts.Add({28094,TEXT("Ydnew"),0xb470014f,Pub,Id,Rewards[Id-28120],Reply});
    All.Add(MoveTemp(History));

    FQuest Water{TEXT("Water for Ji Ra Ping"),{},{},1,5121,TEXT("Shin Ro"),Map(0xe53e,83.112,5.9495),
        {},0,{},{},TEXT("Wonderful.  Here is a reward for your efforts."),{},{},
        {{5126,TEXT("Bottle of Water"),44716,TEXT("Mid-Stakes Gambling Token")}}};
    Water.Contacts={{5120,TEXT("Ji Ra Ping"),0xe542010d,{106.551,18.515,56.805},0,5125,TEXT("Can you please help me?  Here is the letter I")},
        {5121,TEXT("Shin Ro"),0xe53e0103,{83.112,5.9495,120.005},5125,5757,TEXT("Oh, another letter from Ji-Ra?  My thanks.")}};
    All.Add(MoveTemp(Water));
}

// ACE 644A. Only the lower west staircase leads to the boss room.
// Although the Master's desk faces the bosses, the wall between them is solid.
namespace Tower
{
static constexpr uint32 Block=0x644a;
static const uint32 Drops[]={25960,25958,25959};

bool Tassel(uint32 Item){return Item>=25958&&Item<=25960;}

static void Plan(const FQuest& Q,TArray<FTask>& Steps,const TMap<uint32,int32>& Owned,uint32 Cell)
{
    auto Have=[&](uint32 Id){return Owned.FindRef(Id)>0;};
    auto Talk=[&](int32 I)
    {
        const auto& V=Q.Contacts[I];
        Steps.Add({V.Input?ETask::Exchange:ETask::Visit,V.Output,1,V.Input,V.NPC,INDEX_NONE,0,&V});
    };
    auto Collect=[&](uint32 Id){if(!Have(Id))Steps.Add({ETask::Collect,Id});};
    auto Gate=[&](int32 I){Steps.Add({ETask::Gate,0,1,0,uint32(I)});};
    auto Approach=[&](uint32 Id){Steps.Add({ETask::Approach,0,1,0,Id});};
    const bool Bosses=!Have(25960)||!Have(25958)||!Have(25959);
    const bool NeedTower=Bosses||!Have(25979)||!Have(25980);
    const bool Inside=(Cell>>16)==Block;
    const bool AtTower=(Cell>>16)==0x709d;
    const bool Below=Inside&&uint16(Cell)<0x38d;
    if(NeedTower)
    {
        if(!Below)
        {
            const bool NeedCrest=!Have(25972)&&!Have(25977);
            if(NeedCrest)
            {
                if(!Inside)Talk(0);
                Collect(25977);
            }
            if(!Inside||NeedCrest)
            {
                if(!AtTower||NeedCrest)Approach(Ridge);
                if(!AtTower||NeedCrest||uint16(Cell)<0x100||uint16(Cell)>0x103)
                {
                    Approach(Stair);
                    Approach(Shaft);
                }
                Approach(Entry);
            }
            if(!Have(25972))Talk(1);
            for(int32 I=0;I<8;++I)Gate(I);
        }
        Collect(25980);
        if(!Have(25979)||Bosses)
        {
            // The first pair opens the route down, the next pair opens
            // the two side rooms one level below the switches.
            if(!Below||uint16(Cell)>=0x1e2)for(int32 I=8;I<12;++I)Gate(I);
            Collect(25979);
        }
        if(Bosses)
        {
            for(int32 I=12;I<Q.Gates.Num();++I)Gate(I);
            for(uint32 Drop:Drops)Collect(Drop);
        }
    }
    for(int32 I=2;I<Q.Contacts.Num();++I)Talk(I);
    // The normal final Give path consumes the Foreman's Journal.
}

FCollectionSite CrestSearch(int32 Index)
{
    // Encounter cells with the Malus camp generator (25981). The corpse
    // is generated scenery containing the crest, not a combat kill drop.
    static const FVector2D Search[]={
        {-9.8,21.5},{-10.2,23.8},{-10.6,23.7},{-11.4,21.7},{-12,20.4},
        {-13,21},{-14.2,22.9},{-14.5,23.6},{-14.8,25},{-14.5,25.6},
        {-14.9,25.6},{-15.5,26.2},{-16.2,26.5},{-16.3,25.6},{-15.3,24.9}
    };
    return {25977,0,TEXT("Malus Shreth camps"),Search[Index%UE_ARRAY_COUNT(Search)],0,{},0,{},0};
}

FCollectionSite Site(const FQuest& Q,const FTask& Task)
{
    if(Task.Output==25977)return CrestSearch(0);
    if(Task.Contact&&Task.Target!=25974)
    {
        const auto& NPC=*Task.Contact;
        return {Task.Output,0,NPC.Name,Map(NPC.Cell>>16,NPC.Point.X,NPC.Point.Y),0,{},NPC.Cell,NPC.Point,0};
    }
    // The approach to the roof uses the north-west ridge, then the
    // exterior staircase. The portal is at the bottom of the hollow tower.
    if(Task.Kind==ETask::Approach)switch(Task.Target)
    {
        case Ridge:return {0,0,TEXT("Northwest mountain pass"),{-14.6,25.6},0,{},0,{},0};
        case Stair:return {0,0,TEXT("Tower staircase"),Map(0x709d,36,85),0,{},0x709d000c,{36,85,228},0};
        case Shaft:return {0,0,TEXT("Tower roof"),Map(0x709d,38.5,36),0,{},0x709d000a,{38.5,36,253.2},0};
    }
    FCollectionSite S{Task.Output,25975,TEXT("Decrepit Tower"),Map(0x709d,35.6617,31.6957),
        0x644a03ab,{140,-50,0},0x644a03ab,{140,-50,0},0};
    if(Task.Kind==ETask::Gate)
    {
        const auto& Step=Q.Gates[Task.Target];
        S.Cell=Step.Cell;S.Point=FVector(Step.Point,Step.Floor);
    }
    else if(Task.Contact){S.Cell=Task.Contact->Cell;S.Point=Task.Contact->Point;}
    else if(Task.Output==25980){S.Cell=0x644a0276;S.Point={99.4089,-48.602,-17.921};}
    else if(Task.Output==25979){S.Cell=0x644a0194;S.Point={131.736,-62.7425,-35.921};}
    else if(Tassel(Task.Output))
    {
        S.Cell=0x644a025a;S.Point={79.5,-51.5,-18.};
        S.Creature=Task.Output==25960?25967:Task.Output==25958?25968:25969;
    }
    return S;
}

bool AtStop(const FTask& Task,const FCollectionSite& Goal,uint32 Cell,FVector Here)
{
    if(Task.Kind!=ETask::Approach)return false;
    if(Task.Target==Ridge)return uint16(Cell)<256&&
        FVector2D::Distance(Map(Cell>>16,Here.X,Here.Y),Goal.Outside)*240.<5.;
    if(Task.Target==Entry)return Goal.Contains(Cell);
    if(Cell>>16!=0x709d)return false;
    if(Task.Target==Shaft)return Cell==0x709d0102&&Here.Z<220.;
    return FVector::Distance(Here,Goal.Point)<3.;
}
}

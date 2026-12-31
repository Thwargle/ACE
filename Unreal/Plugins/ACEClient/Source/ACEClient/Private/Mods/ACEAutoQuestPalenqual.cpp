#include "Mods/ACEAutoQuest.h"

namespace ACEAutoQuest::Palenqual
{
// Index is the boon number in ACE's menhir recipes, minus one. The five
// drops all have the same display name, but distinct pickup and trade stamps.
TConstArrayView<FBoon> Boons()
{
    static const FBoon Data[]={
        {TEXT("Timaru"),{TEXT("+10 Magic Defense"),TEXT("+30 Armor"),TEXT("+10 Quickness")},70,TEXT("ringquest02"),
            {24053,TEXT("Aun Ngationa"),0x1db60106,{187.664,137.358,120.005},11155,11232,TEXT("heal the stones in the north.")},
            {0x028d010a,{20,-30,-96}},Map(0x24b8,146,153)},
        {TEXT("Carenzi"),{TEXT("Focus VI"),TEXT("Strength VI"),TEXT("Coordination VI")},60,TEXT("ringquest03"),
            {24053,TEXT("Aun Ngationa"),0x1db60106,{187.664,137.358,120.005},11154,11233,TEXT("heal the stones in the northeast.")},
            {0x028c0134,{80,-17.373,-42}},Map(0x21bc,46,125)},
        {TEXT("Siraluun"),{TEXT("Minor Focus"),TEXT("Lesser Strength of Earth"),TEXT("Lesser Hunter's Acumen")},50,TEXT("ringquest04"),
            {24053,TEXT("Aun Ngationa"),0x1db60106,{187.664,137.358,120.005},11153,11234,TEXT("heal the stones in the southeast.")},
            {0x028b0109,{99.057,-80.943,-60}},Map(0x1ec0,187,24)},
        {TEXT("Storm"),{TEXT("Avalanche"),TEXT("Crushing Blow"),TEXT("Eye of the Hunter")},40,TEXT("ringquest05"),
            {24053,TEXT("Aun Ngationa"),0x1db60106,{187.664,137.358,120.005},11152,11235,TEXT("heal the stones in the southwest.")},
            {0x028a01c8,{30,-53.527,-35.995}},Map(0x1dbe,126,166)},
        {TEXT("Tonk"),{TEXT("War Magic Mastery VI"),TEXT("Staff Mastery VI"),TEXT("Missile Weapon Mastery VI")},35,TEXT("ringquest06"),
            {24053,TEXT("Aun Ngationa"),0x1db60106,{187.664,137.358,120.005},11151,11236,TEXT("heal the stones in the northwest.")},
            {0x028902ba,{110,-3.77927,-23.995}},Map(0x1dbd,60,11)}
    };
    return Data;
}

const FBoon* Hive(uint32 Cell)
{
    if(uint16(Cell)<256)return nullptr;
    for(const auto& B:Boons())if((B.Surface.Cell>>16)==(Cell>>16))return &B;
    return nullptr;
}

const FBoon* ForRubble(uint32 Item)
{
    return Item>=11151&&Item<=11155?&Boons()[11155-Item]:nullptr;
}

// Base, partially assembled and wieldable weapons share their display
// names. The two ranges below are indexed by actual recipe result class.
static constexpr uint32 Partial[]={3,5,9,17,1,6,10,18,2,12,20,4,24,8,16};
static constexpr uint32 Complete[]={7,11,19,13,21,25,14,22,26,28};
static constexpr uint32 FirstPartial[]={11241,11266,11281};
static constexpr uint32 FirstComplete[]={11296,11256,11306};

uint32 Weapon(uint32 Base,uint32 Mask)
{
    if(Base<11238||Base>11240)return 0;
    if(!Mask)return Base;
    for(uint32 I=0;I<UE_ARRAY_COUNT(Partial);++I)if(Partial[I]==Mask)return FirstPartial[Base-11238]+I;
    for(uint32 I=0;I<UE_ARRAY_COUNT(Complete);++I)if(Complete[I]==Mask)return FirstComplete[Base-11238]+I;
    return 0;
}

FString WeaponName(uint32 Id)
{
    static const TCHAR* Names[]={TEXT("Stave of Palenqual"),TEXT("Hoeroa of Palenqual"),TEXT("Kalindan of Palenqual")};
    for(uint32 I=0;I<3;++I)
        if(Id==11238+I||Id-FirstPartial[I]<UE_ARRAY_COUNT(Partial)||Id-FirstComplete[I]<UE_ARRAY_COUNT(Complete))
            return Names[I];
    return {};
}

void FStock::Add(uint32 Base,uint32 Item,int32 Id)
{
    if(Base<11238||Base>11240)return;
    if(ForRubble(Item)){Rubble|=1u<<(11155-Item);return;}
    if(Item>=11232&&Item<=11236){Totems|=1u<<(Item-11232);return;}
    const uint32 Offset=Item-FirstPartial[Base-11238];
    if(Item!=Base&&Offset>=UE_ARRAY_COUNT(Partial))return;
    if(WeaponId){Ambiguous=true;return;}
    WeaponId=Item;Guid=Id;
    Attached=Item==Base?0:Partial[Offset];
}

FString Plan(FSequence& Out,uint32 Base,uint32 Mask,const FStock& Stock,
    int32 Level,const TMap<FString,FStamp>& Stamps,int64 Now)
{
    Out={};
    if(Stock.Ambiguous)return TEXT("Keep just one unfinished weapon of this type in your packs.");
    if((Mask&Stock.Attached)!=Stock.Attached)return TEXT("Keep the fetishes already attached to this weapon.");
    if((Mask&~31u)||FPlatformMath::CountBits(Mask)!=3)return TEXT("Choose three different fetishes.");
    // ACE v0.9.296 maps 45 + 3 to 245 on all three weapons. Build 345
    // in ascending order. Never send the ambiguous last step on a resume.
    if(Stock.Attached==24&&Mask==28)return TEXT("The server recipe for adding Siraluun last to Storm and Tonk gives Carenzi instead. Choose another fetish.");
    FSequence Seq;
    Seq.FinishedWeapon=Weapon(Base,Mask);
    if(!Seq.FinishedWeapon)return TEXT("Unknown Palenqual weapon.");
    Seq.WeaponGuid=Stock.Guid;
    const uint32 Need=Mask&~Stock.Attached;
    const uint32 Trades=Need&~Stock.Totems;
    for(int32 I=0;I<Boons().Num();++I)
    {
        if(!(Trades&(1u<<I)))continue;
        const auto& B=Boons()[I];
        if(Stamps.FindRef(B.Timer).Locked(Now))return FString(B.Name)+TEXT(" exchange is on cooldown.");
        if(Stock.Rubble&(1u<<I))continue;
        if(Level<B.Level)return FString::Printf(TEXT("%s requires level %d or its rubble in your pack."),B.Name,B.Level);
        if(Stamps.FindRef(ComponentFlag(B.Trade.Input)).Locked(Now))return FString(B.Name)+TEXT(" rubble pickup is on cooldown.");
        Seq.Steps.Add({ETask::Collect,B.Trade.Input});
    }
    for(int32 I=0;I<Boons().Num();++I)if(Trades&(1u<<I))
    {
        const auto& Trade=Boons()[I].Trade;
        Seq.Steps.Add({ETask::Exchange,Trade.Output,1,Trade.Input,Trade.NPC,INDEX_NONE,0,&Trade});
    }
    uint32 Built=Stock.Attached;
    for(int32 I=0;I<Boons().Num();++I)if(Need&(1u<<I))
    {
        const uint32 Target=Weapon(Base,Built);
        Built|=1u<<I;
        Seq.Steps.Add({ETask::Combine,Weapon(Base,Built),1,Boons()[I].Trade.Output,Target});
    }
    Out=MoveTemp(Seq);
    return {};
}
}

#include "Mods/Rynth/ACERynthLink.h"

#if PLATFORM_WINDOWS
#include "ACEPlayerController.h"
#include "ACEClientSubsystem.h"
#include "ACEInventoryRules.h"
#include "ACESession.h"
#include "Mods/ACEPluginSubsystem.h"
#include "Protocol/ACEBinaryReader.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"

namespace ACERynth
{
    FString Text(const uint8* Data, int32 Size);
    constexpr uint32 WalkForward=0x45000005, Back=0x45000006, Run=0x44000007, Ready=0x41000003;
    constexpr uint32 Right=0x6500000d, Left=0x6500000e, StepRight=0x6500000f, StepLeft=0x65000010;

    bool ReadText(FACEBinaryReader& R, FString& Text)
    {
        if (!R.CanRead(2)) return false;
        const int32 Start=R.Tell();
        const int32 Length=R.ReadUInt16();
        R.Seek(Start);
        if (!Length || !R.CanRead(Align(2+Length,4))) return false;
        Text=R.ReadString16L();
        return Text.Len()==Length && FCString::Strlen(*Text)==Length;
    }
}

bool FACERynthLink::Dispatch(uint8 Type, FACEBinaryReader& Body)
{
    const int32 N=Body.Remaining();
    if (Phase==EPhase::Hello)
        return Type==HelloAck && Acknowledge(ACERynth::Text(Body.GetData(),N));
    if (Phase!=EPhase::Ready || Type==HelloAck) return false;
    switch (Type)
    {
    case Action:
    case TrackedAction:
    {
        const bool Tracked=Type==TrackedAction;
        if (N<(Tracked?8:4) || (Tracked && !bResults)) return false;
        const uint32 Id=Tracked?Body.ReadUInt32():0;
        const uint32 Op=Body.ReadUInt32();
        uint32 Code=0;
#if !UE_BUILD_SHIPPING
        int32 Target=0;
        if (bTrace && Body.CanRead(4) && Op!=ACEGameAction::Talk && Op!=ACEGameAction::Tell
            && Op!=ACEGameAction::SoulEmote && Op!=ACEGameAction::Emote) FMemory::Memcpy(&Target,Body.GetData()+Body.Tell(),4);
#endif
        const EResult Result=Perform(Op,Body,Code);
#if !UE_BUILD_SHIPPING
        if (bTrace)
        {
            const auto* Object=Session->GetWorldObjects().Find(Target);
            UE_LOG(LogTemp,Display,TEXT("Rynth action op=%04X arg=%08X %s result=%d code=%04X"),
                Op,Target,Object?*Object->Name:TEXT(""),int32(Result),Code);
        }
#endif
        if (Tracked)
        {
            FACEBinaryWriter W;
            W.WriteUInt32(Id); W.WriteUInt8(uint8(Result)); W.WriteUInt32(Code);
            Queue(ActionResult,W.GetData());
        }
        break;
    }
    case Print:
        if (N>=4 && N<=65536)
        {
            const int32 Channel=Body.ReadInt32();
            Session->EmitChatMessage(ACERynth::Text(Body.GetData()+4,N-4),FString(),Channel);
        }
        break;
    case Select:
        if (N==4 && CanPlay())
        {
            TGuardValue<bool> FromHost(bSending,true);
            Session->SelectObject(Body.ReadInt32());
        }
        break;
    case Key: case AutoRun: case Stop: case Face: case Jump:
        if (CanPlay()) Movement(Type,Body);
        break;
    case UiTexture: return Texture(Body);
    case UiFrame: return Frame(Body);
    case Draw3D: return !CanPlay() || Shapes(Body);
    default: break; // Extensions may be ignored.
    }
    return true;
}

FACERynthLink::EResult FACERynthLink::Perform(uint32 Op, FACEBinaryReader& R, uint32& Code)
{
    using namespace ACEGameAction;
    // PlayerCreate starts RynthAi's equipment, health and quest queries
    // before the scene is visible. Never defer actions across transitions.
    const bool bReady=CanPlay();
    if (!bReady)
    {
        if (Session->GetState()!=EACESessionState::InWorld || Session->IsLogOffPending()) return EResult::Failed;
        if (Op!=IdentifyObject && Op!=QueryHealth && Op!=Talk) return EResult::Failed;
    }
    const int32 N=R.Remaining();
    const auto Known=[this,&Code](int32 Guid)
    {
        if (Guid && (Guid==Session->GetPlayerGuid() || Session->WorldObjects.Contains(Guid))) return true;
        Code=0x0038; // NoObject
        return false;
    };
    const uint32 Before=Session->NextGameActionSequence;
    TGuardValue<bool> FromHost(bSending,true);
    if (Op==Talk || Op==Tell || Op==Emote || Op==SoulEmote)
    {
        FString Message, Name;
        if (!ACERynth::ReadText(R,Message) || (Op==Tell && !ACERynth::ReadText(R,Name)) || R.Remaining())
            return EResult::Refused;
        // During loading only allow the read-only quest poll. Other Talk
        // payloads can include gameplay commands, e.g. recalls.
        if (!bReady && !Message.Equals(TEXT("@myquests"),ESearchCase::IgnoreCase)
            && !Message.Equals(TEXT("/myquests"),ESearchCase::IgnoreCase)) return EResult::Failed;
        if (Op==Talk) Session->SendTalk(Message);
        else if (Op==Tell) Session->SendTell(Name,Message);
        else if (Op==Emote) Session->SendEmote(Message);
        else Session->SendSoulEmote(Message);
    }
    else
    {
        const int32 Start=R.Tell();
        const int32 A=N>=4?R.ReadInt32():0;
        const int32 B=N>=8?R.ReadInt32():0;
        if ((Op==Use || Op==UseWithTarget || Op==CastTargetedSpell || Op==CastUntargetedSpell
            || Op==GetAndWieldItem || Op==GiveObjectRequest) && Session->IsUseBusy())
        {
            Code=0x1d;
            return EResult::Busy;
        }
        switch (Op)
        {
        case TargetedMeleeAttack:
        case TargetedMissileAttack:
        {
            if (N!=12 || !Known(A) || B<1 || B>3) return EResult::Refused;
            const float Power=R.ReadFloat();
            if (!FMath::IsFinite(Power) || Power<0 || Power>1) return EResult::Refused;
            if (Op==TargetedMeleeAttack) Session->SendTargetedMeleeAttack(A,B,Power);
            else Session->SendTargetedMissileAttack(A,B,Power);
            break;
        }
        case PutItemInContainer:
            if (N!=12 || !Known(A) || !Known(B)) return EResult::Refused;
            Session->SendPutItemInContainer(A,B,R.ReadInt32(),false);
            break;
        case GetAndWieldItem:
            if (N!=8 || !Known(A) || !B) return EResult::Refused;
            Session->SendGetAndWieldItem(A,uint32(B));
            break;
        case DropItem:
            if (N!=4 || !Known(A) || Session->ResolveContainerRoot(A)!=Session->PlayerGuid) return EResult::Refused;
            Session->SendDropItem(A);
            break;
        case TeleToLifestone:
            if (N) return EResult::Refused;
            Session->SendTeleToLifestone();
            break;
        case RaiseVital:
        case RaiseAttribute:
        case RaiseSkill:
        case TrainSkill:
            // The RynthHost Skills panel sends one (stat, cost) pair.
            if (N!=8 || A<=0 || !B) return EResult::Refused;
            if (Op==RaiseVital) Session->SendRaiseVital(A,uint32(B));
            else if (Op==RaiseAttribute) Session->SendRaiseAttribute(A,uint32(B));
            else if (Op==RaiseSkill) Session->SendRaiseSkill(A,uint32(B));
            else Session->SendTrainSkill(A,B);
            break;
        case Buy:
        case Sell:
        {
            const bool Buying=Op==Buy;
            if (!A || A!=Session->GetOpenVendorGuid() || B<1 || B>1024 || N!=8+B*8+(Buying?4:0)) return EResult::Refused;
            TArray<TPair<int32,int32>> Cart;
            TSet<int32> Seen;
            for (int32 Index=0; Index<B; ++Index)
            {
                const int32 Amount=R.ReadInt32(), Id=R.ReadInt32();
                if (Amount<1 || Amount>0xffffff || !Id || Seen.Contains(Id)) return EResult::Refused;
                Seen.Add(Id);
                if (Buying)
                {
                    const auto* Stock=Session->GetVendorMerchandise().FindByPredicate(
                        [Id](const FACEWorldObject& Item){return Item.Guid==Id;});
                    if (!Stock || Amount>ACEInventoryRules::VendorPurchaseLimit(*Stock)) return EResult::Refused;
                }
                else
                {
                    const auto* Item=Session->WorldObjects.Find(Id);
                    if (!Item || Session->ResolveContainerRoot(Id)!=Session->PlayerGuid
                        || !Session->CanVendorBuyItem(*Item) || Amount!=FMath::Max(1,Item->StackSize)) return EResult::Refused;
                }
                Cart.Emplace(Amount,Id);
            }
            if (Buying)
            {
                if (R.ReadUInt32()!=Session->VendorCurrencyWeenie) return EResult::Refused;
                Session->SendBuyItems(A,Cart);
            }
            else Session->SendSellItems(A,Cart);
            break;
        }
        case OpenTradeNegotiations:
            if (N!=4 || !Known(A) || A==Session->PlayerGuid) return EResult::Refused;
            Session->SendOpenTrade(A);
            break;
        case CloseTradeNegotiations:
        case ResetTrade:
        case DeclineTrade:
            if (N || !Session->GetTradePartnerGuid()) return EResult::Refused;
            if (Op==CloseTradeNegotiations) Session->SendCloseTrade();
            else if (Op==ResetTrade) Session->SendResetTrade();
            else Session->SendDeclineTrade();
            break;
        case AddToTrade:
            if (N!=8 || !Session->GetTradePartnerGuid() || !Known(A)
                || Session->ResolveContainerRoot(A)!=Session->PlayerGuid || B<0) return EResult::Refused;
            Session->SendAddToTrade(A,B);
            break;
        case AcceptTrade:
        {
            // Reject stale offers. Rynth stores the second GUID of RegisterTrade,
            // which is our own GUID when the other character initiated it.
            const bool Initiated=Session->TradeInitiatorGuid==Session->PlayerGuid;
            if (!Session->TradePartnerGuid || !Session->TradeInitiatorGuid || N<36
                || A!=(Initiated ? Session->TradePartnerGuid : Session->PlayerGuid)) return EResult::Refused;
            R.Seek(Start+4);
            if (R.ReadDouble()!=Session->TradeStamp || R.ReadUInt32()!=2
                || R.ReadUInt32()!=uint32(Initiated) || R.ReadUInt32()!=1
                || R.ReadUInt32()!=uint32(Session->bTradePartnerAccepted)) return EResult::Refused;
            for (const auto* Items : {&Session->TradeSelfItems,&Session->TradePartnerItems})
            {
                if (!R.CanRead(4) || R.ReadInt32()!=Items->Num() || !R.CanRead(Items->Num()*8)) return EResult::Refused;
                for (const int32 Id : *Items)
                    if (R.ReadInt32()!=Id || R.ReadUInt32()!=0) return EResult::Refused;
            }
            if (R.Remaining()) return EResult::Refused;
            Session->SendAcceptTrade();
            break;
        }
        case UseWithTarget:
            if (N!=8 || !Known(A) || !Known(B)) return EResult::Refused;
            Session->SendUseWithTarget(A,B);
            break;
        case Use:
            if (N!=4 || !Known(A)) return EResult::Refused;
            Session->SendUseItem(A);
            break;
        case CastUntargetedSpell:
            if (N!=4 || A<=0) return EResult::Refused;
            Session->SendCastSpell(A);
            break;
        case CastTargetedSpell:
            if (N!=8 || !Known(A) || B<=0) return EResult::Refused;
            Session->SendCastSpell(B,A);
            break;
        case ChangeCombatMode:
            if (N!=4 || (A!=1 && A!=2 && A!=4 && A!=8)) return EResult::Refused;
            Session->SendChangeCombatMode(A);
            break;
        case StackableMerge:
        case GiveObjectRequest:
        {
            if (N!=12 || !Known(A) || !Known(B)) return EResult::Refused;
            const int32 Amount=R.ReadInt32();
            if (Amount<=0) return EResult::Refused;
            if (Op==StackableMerge) Session->SendStackableMerge(A,B,Amount);
            else Session->SendGiveObjectRequest(A,B,Amount);
            break;
        }
        case StackableSplitToContainer:
        {
            if (N!=16 || !Known(A) || !Known(B)) return EResult::Refused;
            const int32 Slot=R.ReadInt32();
            const int32 Amount=R.ReadInt32();
            if (Amount<=0) return EResult::Refused;
            Session->SendStackableSplitToContainer(A,B,Slot,Amount);
            break;
        }
        case IdentifyObject:
            if (N!=4 || !Known(A)) return EResult::Refused;
            if (Host.IsValid())
            {
                auto* Client=Host->GetGameInstance()->GetSubsystem<UACEClientSubsystem>();
                if (!Client || Client->GetSession().Get()!=&Session.Get()) return EResult::Failed;
                // Mark the reply for observers only. The lower-level session
                // flag alone preserves chat context but opens the inspection UI.
                Client->RequestBackgroundAppraisal(A);
            }
            else Session->SendIdentifyObject(A,true);
            break;
        case NoLongerViewingContents:
            if (N!=4) return EResult::Refused;
            Session->SendNoLongerViewingContents(A);
            break;
        case CancelAttack:
            if (N) return EResult::Refused;
            Session->SendCancelAttack();
            break;
        case QueryHealth:
            if (N!=4 || (A && !Known(A))) return EResult::Refused;
            Session->SendGameActionU32(QueryHealth,A);
            break;
        case 0x0275:
        {
            if (N!=12) return EResult::Refused;
            const uint32 Choice=R.ReadUInt32();
            if (Choice>1 || !Session->RespondToConfirmation(A,B,Choice!=0)) return EResult::Refused;
            break;
        }
        case CreateTinkeringTool:
        {
            if (B<=0 || B!=R.Remaining()/4 || N%4 || B>100 || !Known(A)) return EResult::Refused;
            TArray<int32> Items;
            for (int32 I=0; I<B; ++I)
            {
                const int32 Item=R.ReadInt32();
                if (!Known(Item)) return EResult::Refused;
                Items.Add(Item);
            }
            Session->SendCreateTinkeringTool(A,Items);
            break;
        }
        default: return EResult::Refused;
        }
    }
    return Before!=Session->NextGameActionSequence ? EResult::Accepted : EResult::Refused;
}

void FACERynthLink::Release()
{
    Held.Reset();
    RunningKeys.Reset();
    Heading.Reset();
    bAutoRun=false;
    if (bOwnJump && Host.IsValid())
        if (auto* PC=Cast<AACEPlayerController>(Host->GetGameInstance()->GetFirstLocalPlayerController()))
            PC->CancelPluginJump();
    bOwnJump=false;
}

void FACERynthLink::Movement(uint8 Type, FACEBinaryReader& R)
{
    using namespace ACERynth;
    const int32 N=R.Remaining();
    if (Type==Stop && N==0) Release();
    if (Type==AutoRun && N==1) bAutoRun=R.ReadUInt8()!=0;
    if (Type==Key && N==6)
    {
        const uint32 Motion=R.ReadUInt32();
        const bool Down=R.ReadUInt8()!=0;
        const bool Running=R.ReadUInt8()!=0;
        if (Motion==Ready)
        {
            for (const uint32 M : {WalkForward,Back,Run}) { Held.Remove(M); RunningKeys.Remove(M); }
            bAutoRun=false;
            return;
        }
        if (Motion!=WalkForward && Motion!=Back && Motion!=Run && Motion!=Right && Motion!=Left
            && Motion!=StepRight && Motion!=StepLeft) return;
        if (Down) Held.Add(Motion); else Held.Remove(Motion);
        if (Down && Running) RunningKeys.Add(Motion); else RunningKeys.Remove(Motion);
        if (Down && (Motion==Right || Motion==Left)) Heading.Reset();
    }
    if (Type==Face && N==4)
    {
        const float Degrees=R.ReadFloat();
        if (FMath::IsFinite(Degrees)) Heading=FRotator::ClampAxis(Degrees);
    }
    if (Type==Jump && N==16 && Host.IsValid())
    {
        const float Extent=R.ReadFloat(), X=R.ReadFloat(), Y=R.ReadFloat(), Z=R.ReadFloat();
        if (!FMath::IsFinite(Extent) || !FMath::IsFinite(X) || !FMath::IsFinite(Y) || !FMath::IsFinite(Z)) return;
        auto* PC=Cast<AACEPlayerController>(Host->GetGameInstance()->GetFirstLocalPlayerController());
        if (!PC || !PC->GetPawn() || PC->IsPluginJumpPending() || PC->IsVRActive()) return;
        const float Yaw=Heading.IsSet()
            ? FACEPosition::QuatFromUnrealTravelDir2D(FACEPosition::UnrealDirFromAceHeadingDegrees(Heading.GetValue())).Rotator().Yaw
            : PC->GetPawn()->GetActorRotation().Yaw;
        PC->QueuePluginJump(FMath::Clamp(Extent,0.f,1.f),Yaw,FMath::Sign(Y),FMath::Sign(X),
            Y>=-2.03f && Y<=3.12f && FMath::Abs(X)<=1.25f);
        bOwnJump=PC->IsPluginJumpPending();
    }
}

bool FACERynthLink::Move(bool Manual, bool Blocked, float& F, float& R, float& T, bool& Running, TOptional<float>& Bearing)
{
    using namespace ACERynth;
    if (bOwnJump && Host.IsValid())
    {
        const auto* PC=Cast<AACEPlayerController>(Host->GetGameInstance()->GetFirstLocalPlayerController());
        if (!PC || !PC->IsPluginJumpPending()) bOwnJump=false;
    }
    if (Manual || !CanPlay()) { Release(); return false; }
    if (Blocked || (!bAutoRun && Held.IsEmpty() && !Heading.IsSet())) return false;
    F=float(bAutoRun || Held.Contains(WalkForward) || Held.Contains(Run))-float(Held.Contains(Back));
    R=float(Held.Contains(StepRight))-float(Held.Contains(StepLeft));
    T=float(Held.Contains(Right))-float(Held.Contains(Left));
    Running=bAutoRun || Held.Contains(Run) || !RunningKeys.IsEmpty();
    Bearing=Heading;
    Heading.Reset();
    return true;
}

bool UACEPluginSubsystem::ApplyRynthMovement(bool Manual, bool Blocked, float& F, float& R, float& T, bool& Running, TOptional<float>& Bearing)
{
    return RynthLink && RynthLink->Move(Manual,Blocked,F,R,T,Running,Bearing);
}
#endif

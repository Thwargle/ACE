#include "Mods/Rynth/ACERynthLink.h"

#if PLATFORM_WINDOWS
#include "ACEClientSubsystem.h"
#include "ACEDatSubsystem.h"
#include "ACESession.h"
#include "Mods/ACEPluginSubsystem.h"
#include "Protocol/ACEBinaryReader.h"
#include "Engine/GameInstance.h"
#include "SocketSubsystem.h"
#include "Sockets.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"

namespace ACERynth
{
    FString Text(const uint8* Data, int32 Size)
    {
        if (!Size) return {};
        FUTF8ToTCHAR Converted(reinterpret_cast<const ANSICHAR*>(Data), Size);
        return FString(Converted.Length(),Converted.Get());
    }

    bool Decode(const FString& Json, TSharedPtr<FJsonObject>& Object)
    {
        return FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Object) && Object.IsValid();
    }

    void Append(TArray<uint8>& Buffer, uint8 Type, TConstArrayView<uint8> Body)
    {
        const uint32 Size=1+Body.Num();
        Buffer.Append(reinterpret_cast<const uint8*>(&Size),4);
        Buffer.Add(Type);
        if (Body.Num()) Buffer.Append(Body.GetData(),Body.Num());
    }
}

FACERynthLink::FACERynthLink(UACEPluginSubsystem* Owner, TSharedRef<FACESession> InSession)
    : Host(Owner), Session(InSession)
{
    DiscoveryFile=FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA")) / TEXT("RynthCore/link.json");
    const auto State=Session->GetState();
    bWholeHistory=State==EACESessionState::Disconnected || State==EACESessionState::Connecting
        || State==EACESessionState::AwaitConnectRequest || State==EACESessionState::AwaitCharacterList;
}

void FACERynthLink::Start()
{
#if !UE_BUILD_SHIPPING
    bTrace=FParse::Param(FCommandLine::Get(),TEXT("RynthTrace"));
#endif
    Session->OnServerGameMessage.AddSP(AsShared(),&FACERynthLink::Incoming);
    Session->OnWorldMessage.AddSP(AsShared(),&FACERynthLink::ObserveAction);
    Session->OnStateChanged.AddSP(AsShared(),&FACERynthLink::StateChanged);
    Session->OnPlayerTeleportStarted.AddSP(AsShared(),&FACERynthLink::Release);
    Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(AsShared(),&FACERynthLink::Tick));
}

FACERynthLink::~FACERynthLink()
{
    FTSTicker::GetCoreTicker().RemoveTicker(Ticker);
    Session->OnServerGameMessage.RemoveAll(this);
    Session->OnWorldMessage.RemoveAll(this);
    Session->OnStateChanged.RemoveAll(this);
    Session->OnPlayerTeleportStarted.RemoveAll(this);
    Close();
}

void FACERynthLink::StateChanged(EACESessionState State)
{
    if (State!=EACESessionState::InWorld)
    {
        Release();
        ClearShapes();
        LastPose.Reset();
        LastSelection.Reset();
        LastCamera.Reset();
        if (Panels) Panels->Show(false);
    }
    if (State==EACESessionState::Connecting || State==EACESessionState::Disconnected || State==EACESessionState::Failed)
    {
        Close();
        History.Empty();
        ServerNameMessage.Empty();
        bEntered=false;
        bWholeHistory=true;
        RetryAt=0;
    }
}

void FACERynthLink::Incoming(const TArray<uint8>& Bytes)
{
    FACEBinaryReader Message(Bytes);
    if (Message.Remaining()<4) return;
    const uint32 Opcode=Message.ReadUInt32();
    if (Opcode==ACEOpcode::ServerName && Bytes.Num()<=65536) ServerNameMessage=Bytes;
    if (Opcode==ACEOpcode::PlayerCreate) bEntered=true;
    if (Opcode==ACEOpcode::CharacterList && (bEntered || !bWholeHistory))
    {
        // Keep pre-login traffic on first entry. At a character switch forget
        // the previous character, but preserve the server identity for replay.
        History.Empty();
        if (!ServerNameMessage.IsEmpty()) ACERynth::Append(History,ServerMessage,ServerNameMessage);
        bWholeHistory=true;
        bEntered=false;
    }
    // Only keep complete, ordered histories in memory. Never give a bot partial inventory.
    if (bWholeHistory && History.Num()+5+Bytes.Num()>MaxHistory)
    {
        bWholeHistory=false;
        History.Empty();
    }
    if (bWholeHistory) ACERynth::Append(History,ServerMessage,Bytes);
    if (Phase==EPhase::Ready) Queue(ServerMessage,Bytes);
}

void FACERynthLink::ObserveAction(bool Inbound, const TArray<uint8>& Bytes)
{
    if (Inbound || Phase!=EPhase::Ready || bSending || Bytes.Num()<12) return;
    FACEBinaryReader Reader(Bytes);
    if (Reader.ReadUInt32()!=ACEOpcode::GameAction) return;
    Reader.Skip(4); // strip the client's sequence
    if (Reader.ReadUInt32()!=ACEGameAction::LoginComplete)
        Queue(OwnAction,MakeArrayView(Bytes).RightChop(8));
}

void FACERynthLink::Queue(EFrame Type, TConstArrayView<uint8> Body)
{
    if (Body.Num()>=MaxFrame || Out.Num()+Body.Num()+5>2*MaxFrame)
    {
        bOverflow=true;
        return;
    }
    ACERynth::Append(Out,Type,Body);
}

void FACERynthLink::Close()
{
    Phase=EPhase::Idle;
    if (Socket)
    {
        Socket->Close();
        ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);
        Socket=nullptr;
    }
    Release();
    ClearShapes();
    if (Panels) Panels->Show(false);
    Panels.Reset();
    TextureBytes.Reset();
    Input.Reset();
    Prefixes.Reset();
    Plugins.Reset();
    OptionalPlugins.Reset();
    LastSelection.Reset();
    LastPose.Reset();
    LastCamera.Reset();
    NextTime=NextPose=0;
    In.Empty();
    Out.Empty();
    Sent=0;
    bOverflow=bResults=false;
    RetryAt=FPlatformTime::Seconds()+3;
}

void FACERynthLink::Restart()
{
    Close();
    RetryAt=0;
}

void FACERynthLink::Connect(double Now)
{
    RetryAt=Now+3;
    const int64 Size=IFileManager::Get().FileSize(*DiscoveryFile);
    FString Discovery, Token;
    int32 Port=0;
    TSharedPtr<FJsonObject> Object;
    if (Size<=0 || Size>65536 || !FFileHelper::LoadFileToString(Discovery,*DiscoveryFile)
        || !ACERynth::Decode(Discovery,Object) || !Object->TryGetNumberField(TEXT("port"),Port)
        || Port<=0 || Port>65535 || !Object->TryGetStringField(TEXT("token"),Token)
        || Token.IsEmpty() || Token.Len()>2048) return;

    auto* Net=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if (!Net) return;
    auto Address=Net->CreateInternetAddr(FNetworkProtocolTypes::IPv4);
    Address->SetLoopbackAddress();
    Address->SetPort(Port);
    Socket=Net->CreateSocket(NAME_Stream,TEXT("RynthLink"),FNetworkProtocolTypes::IPv4);
    if (!Socket || !Socket->SetNonBlocking(true) || !Socket->Connect(*Address))
    {
        Close();
        return;
    }
    Socket->SetNoDelay(true);
    if (Host.IsValid())
        if (auto* Dat=Host->GetGameInstance()->GetSubsystem<UACEDatSubsystem>())
            DatDirectory=FPaths::ConvertRelativePathToFull(Dat->GetDatDirectory());

    FString Json;
    auto Writer=TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
    Writer->WriteObjectStart();
    Writer->WriteValue(TEXT("protocol"),1);
    Writer->WriteValue(TEXT("token"),Token);
    Writer->WriteValue(TEXT("client"),TEXT("AC:Unreal"));
    Writer->WriteValue(TEXT("account"),Session->GetAccountName());
    Writer->WriteValue(TEXT("datDir"),DatDirectory);
    Writer->WriteArrayStart(TEXT("capabilities"));
    for (const TCHAR* Name : {TEXT("move"),TEXT("jump"),TEXT("select"),TEXT("own_actions"),TEXT("ui"),
        TEXT("replay"),TEXT("action_results"),TEXT("draw3d")}) Writer->WriteValue(Name);
    Writer->WriteArrayEnd();
    Writer->WriteArrayStart(TEXT("plugins"));
    for (const auto& Name : RequestedPlugins) Writer->WriteValue(Name);
    Writer->WriteArrayEnd();
    Writer->WriteObjectEnd();
    Writer->Close();
    FTCHARToUTF8 Utf8(*Json);
    if (Utf8.Length()>=65535) { Close(); return; }
    Queue(Hello,{reinterpret_cast<const uint8*>(Utf8.Get()),Utf8.Length()});
    bLate=bEntered || Session->GetState()==EACESessionState::InWorld;
    Phase=EPhase::Connecting;
    Deadline=Now+5;
}

bool FACERynthLink::Acknowledge(const FString& Json)
{
    int32 Protocol=0;
    TSharedPtr<FJsonObject> Object;
    if (!ACERynth::Decode(Json,Object) || !Object->TryGetNumberField(TEXT("protocol"),Protocol) || Protocol!=1
        || !Object->TryGetStringArrayField(TEXT("commandPrefixes"),Prefixes) || !bWholeHistory) return false;
    Prefixes.RemoveAll([](const FString& P){return !P.StartsWith(TEXT("/")) || P.Len()<2 || P.Contains(TEXT(" "));});
    TArray<FString> Features;
    Object->TryGetStringArrayField(TEXT("features"),Features);
    Object->TryGetStringArrayField(TEXT("plugins"),Plugins);
    Object->TryGetStringArrayField(TEXT("optionalPlugins"),OptionalPlugins);
    bResults=Features.Contains(TEXT("action_results"));
    if (bLate && !Features.Contains(TEXT("replay")))
    {
        History.Empty();
        bWholeHistory=false;
        return false;
    }
    Phase=EPhase::Ready;
#if !UE_BUILD_SHIPPING
    if (bTrace) UE_LOG(LogTemp,Display,TEXT("Rynth connected: %s"),*Status());
#endif
    if (bLate) Queue(ReplayBegin);
    Out.Append(History);
    if (bLate) Queue(ReplayEnd);
    Panels=MakeShared<FRynthPanels>(*this);
    return true;
}

bool FACERynthLink::ParseFrames()
{
    int32 Offset=0;
    for (int32 Count=0; Count<256 && In.Num()-Offset>=4; ++Count)
    {
        uint32 Size;
        FMemory::Memcpy(&Size,In.GetData()+Offset,4);
        if (!Size || Size>MaxFrame || (Phase==EPhase::Hello && Size>65536)) return false;
        if (In.Num()-Offset-4<int32(Size)) break;
        FACEBinaryReader Body(In.GetData()+Offset+5,int32(Size)-1);
        if (!Dispatch(In[Offset+4],Body) || bOverflow) return false;
        Offset+=4+Size;
    }
    if (Offset) In.RemoveAt(0,Offset,EAllowShrinking::No);
    return true;
}

bool FACERynthLink::Pump()
{
    if (Phase==EPhase::Connecting)
    {
        if (!Socket->Wait(ESocketWaitConditions::WaitForWrite,FTimespan::Zero())) return true;
        Phase=EPhase::Hello;
    }
    // Both directions are bounded per frame, including large font atlases and replays.
    uint8 Buffer[32768];
    for (int32 I=0; I<32 && In.Num()<MaxFrame+4; ++I)
    {
        int32 Read=0;
        if (!Socket->Recv(Buffer,sizeof(Buffer),Read)) return false;
        if (!Read) break;
        In.Append(Buffer,Read);
    }
    if (!ParseFrames()) return false;
    if (Out.Num()>Sent)
    {
        int32 Written=0;
        if (!Socket->Send(Out.GetData()+Sent,FMath::Min(Out.Num()-Sent,1024*1024),Written))
            return ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->GetLastErrorCode()==SE_EWOULDBLOCK;
        Sent+=Written;
        if (Sent==Out.Num()) { Out.Reset(); Sent=0; }
        else if (Sent>=1024*1024) { Out.RemoveAt(0,Sent,EAllowShrinking::No); Sent=0; }
    }
    return true;
}

bool FACERynthLink::CanPlay() const
{
    if (Session->GetState()!=EACESessionState::InWorld || Session->IsLogOffPending()) return false;
    return !Host.IsValid() || !Host->GetGameInstance()->GetSubsystem<UACEClientSubsystem>()->IsInPortalSpace();
}

bool FACERynthLink::Tick(float)
{
    const double Now=FPlatformTime::Seconds();
    if (Phase==EPhase::Idle)
    {
        if (bWholeHistory && Now>=RetryAt && Session->GetState()>=EACESessionState::AwaitCharacterList
            && Session->GetState()!=EACESessionState::Failed) Connect(Now);
        return true;
    }
    if (Phase==EPhase::Ready)
    {
        UpdatePlayer(Now);
        UpdateView();
    }
    if ((Phase!=EPhase::Ready && Now>Deadline) || bOverflow || !Pump()) Close();
    return true;
}

void FACERynthLink::UpdatePlayer(double Now)
{
    if (Session->HasServerTime() && Now>=NextTime)
    {
        FACEBinaryWriter W;
        W.WriteDouble(Session->GetPortalYearTicks());
        Queue(ServerTime,W.GetData());
        NextTime=Now+1;
    }
    if (!CanPlay()) return;
    const auto& P=Session->GetPlayerPosition();
#if !UE_BUILD_SHIPPING
    if (bTrace && P.IsValid() && Now>=NextTrace)
    {
        NextTrace=Now+2;
        TArray<FACEActiveEnchantment> Buffs;
        Session->GetActiveEnchantments(Buffs);
        const auto& V=Session->GetPlayerVitals();
        const auto* Bind=Session->GetRecallDestination(4);
        FString Nearby;
        for (const auto& Pair : Session->GetWorldObjects())
        {
            const auto& O=Pair.Value;
            if (!O.bHasPosition || (!O.IsDoor() && !O.IsCorpse())) continue;
            const double Range=FVector::Distance(P.ToUnrealLocation(1),O.Position.ToUnrealLocation(1));
            if (Range<9 && Nearby.Len()<280)
                Nearby+=FString::Printf(TEXT(" %s:%08X@%.1f/%08X"),*O.Name,O.Guid,Range,O.InitialMotionCommand);
        }
        UE_LOG(LogTemp,Display,TEXT("Rynth pose %08X %.2f %.2f %.2f heading=%.1f hp=%d mp=%d effects=%d keys=%d sel=%08X container=%08X bind=%08X%s"),
            P.CellId,P.Location.X,P.Location.Y,P.Location.Z,P.GetAceHeadingDegrees(),V.Health,V.Mana,Buffs.Num(),
            Held.Num()+int32(bAutoRun),Session->GetSelectedObject().Guid,Session->GetOpenExternalContainerGuid(),Bind?Bind->CellId:0,*Nearby);
    }
#endif
    if (P.IsValid() && Now>=NextPose)
    {
        FACEBinaryWriter W;
        W.WriteInt32(P.CellId);
        W.WriteFloat(P.Location.X); W.WriteFloat(P.Location.Y); W.WriteFloat(P.Location.Z);
        W.WriteFloat(P.RotationW); W.WriteFloat(P.RotationXYZ.X); W.WriteFloat(P.RotationXYZ.Y); W.WriteFloat(P.RotationXYZ.Z);
        W.WriteUInt8(Session->bAutoPosContact);
        NextPose=Now+.05;
        if (W.GetData()!=LastPose || Now>=PoseHeartbeat)
        {
            Queue(Pose,W.GetData());
            LastPose=W.GetData();
            PoseHeartbeat=Now+.95;
        }
    }
    const int32 Id=Session->GetSelectedObject().Guid;
    if (!LastSelection.IsSet() || LastSelection.GetValue()!=Id)
    {
        FACEBinaryWriter W;
        W.WriteInt32(Id);
        Queue(Selection,W.GetData());
        LastSelection=Id;
    }
}

bool FACERynthLink::Command(const FString& Line)
{
    if (Phase!=EPhase::Ready || !CanPlay()) return false;
    FString Word, Tail;
    if (!Line.Split(TEXT(" "),&Word,&Tail)) Word=Line;
    if (!Prefixes.ContainsByPredicate([&](const FString& P){return P.Equals(Word,ESearchCase::IgnoreCase);})) return false;
    FTCHARToUTF8 Utf8(*Line);
    Queue(ChatCommand,{reinterpret_cast<const uint8*>(Utf8.Get()),Utf8.Length()});
    return true;
}

FString FACERynthLink::Status() const
{
    if (Phase==EPhase::Ready)
    {
        FString Result=TEXT("Connected to RynthHost. /rui toggles panels. /rynth lists plugins.");
        if (!bWholeHistory) Result+=TEXT(" Reconnecting will require a fresh login.");
        if (!Plugins.IsEmpty()) Result+=TEXT(" Loaded ")+FString::Join(Plugins,TEXT(", "))+TEXT(".");
        if (!OptionalPlugins.IsEmpty()) Result+=TEXT(" Available with /rynthlink plugins ")+FString::Join(OptionalPlugins,TEXT(", "));
        return Result;
    }
    if (!bWholeHistory) return TEXT("RynthLink needs a fresh login. Log out, then log in with the link enabled.");
    if (Phase!=EPhase::Idle) return TEXT("Connecting to RynthHost...");
    return TEXT("RynthLink enabled. Run rynth-host on this PC before logging in.");
}

void UACEPluginSubsystem::EnableRynthLink(bool bEnable)
{
    if (bEnable && !RynthLink)
    {
        RynthLink=MakeShared<FACERynthLink>(this,GetGameInstance()->GetSubsystem<UACEClientSubsystem>()->GetSession().ToSharedRef());
        Settings->TryGetStringArrayField(TEXT("rynth.plugins"),RynthLink->RequestedPlugins);
        Settings->TryGetBoolField(TEXT("rynth.panels"),RynthLink->bShowPanels);
        RynthLink->Start();
    }
    if (!bEnable) RynthLink.Reset();
    bool Previous=false;
    Settings->TryGetBoolField(TEXT("rynth.enabled"),Previous);
    if (Previous!=bEnable)
    {
        Settings->SetBoolField(TEXT("rynth.enabled"),bEnable);
        SaveSettings();
    }
}

FString UACEPluginSubsystem::RynthStatus() const
{
    return RynthLink ? RynthLink->Status() :
        TEXT("Off. A trusted local RynthHost can read game messages including chat and control this character. Enable before login.");
}

bool UACEPluginSubsystem::DispatchRynthCommand(const FString& Line)
{
    // The retail chat binder converts '/' to '@' before dispatch.
    FString Text=Line.TrimStartAndEnd();
    if (Text.StartsWith(TEXT("@"))) Text[0]=TCHAR('/');
    if (!Text.StartsWith(TEXT("/"))) return false;
    FString Word,Args;
    if (!Text.Split(TEXT(" "),&Word,&Args)) Word=Text;
    Args.TrimStartAndEndInline();
    if (Word.Equals(TEXT("/rynthlink"),ESearchCase::IgnoreCase))
    {
        if (Args.Equals(TEXT("off"),ESearchCase::IgnoreCase)) EnableRynthLink(false);
        else if (Args.Equals(TEXT("on"),ESearchCase::IgnoreCase)) EnableRynthLink(true);
        else if (RynthLink && Args.Equals(TEXT("reconnect"),ESearchCase::IgnoreCase)) RynthLink->Restart();
        else if (RynthLink && Args.StartsWith(TEXT("plugins ")))
        {
            TArray<FString> Names;
            Args.Mid(8).Replace(TEXT(","),TEXT(" ")).ParseIntoArrayWS(Names);
            if (Names.Num()==1 && Names[0].Equals(TEXT("none"),ESearchCase::IgnoreCase)) Names.Reset();
            if (Names.Num()>64 || Names.ContainsByPredicate([](const FString& Name){return Name.Len()>64;}))
            {
                Notice=TEXT("Use /rynthlink plugins NAME,NAME or /rynthlink plugins none.");
                return true;
            }
            RynthLink->RequestedPlugins=Names;
            TArray<TSharedPtr<FJsonValue>> Values;
            for (const auto& Name : Names) Values.Add(MakeShared<FJsonValueString>(Name));
            Settings->SetArrayField(TEXT("rynth.plugins"),Values);
            SaveSettings();
            RynthLink->Restart();
        }
        else if (!Args.IsEmpty())
        {
            Notice=TEXT("/rynthlink on | off | reconnect | plugins NAME,NAME | plugins none");
            return true;
        }
        Notice=RynthStatus();
        return true;
    }
    if (!RynthLink) return false;
    if (Word.Equals(TEXT("/rui"),ESearchCase::IgnoreCase))
    {
        RynthLink->bShowPanels=!RynthLink->bShowPanels;
        Settings->SetBoolField(TEXT("rynth.panels"),RynthLink->bShowPanels);
        SaveSettings();
        Notice=RynthLink->bShowPanels ? TEXT("Rynth panels on.") : TEXT("Rynth panels off.");
        return true;
    }
    // The host advertises /vt, /mt and /ub even when their Decal originals
    // are installed. Preserve explicit ownership by a running Decal plugin.
    if (HasDecalHost() && (Word.Equals(TEXT("/vt"),ESearchCase::IgnoreCase)
        || Word.Equals(TEXT("/mt"),ESearchCase::IgnoreCase) || Word.Equals(TEXT("/ub"),ESearchCase::IgnoreCase))
        && SendDecalCommand(Word.Mid(1).ToLower(),Args)) return true;
    if (!RynthLink->Command(Text))
    {
        if (!Word.Equals(TEXT("/ra"),ESearchCase::IgnoreCase) && !Word.Equals(TEXT("/rynth"),ESearchCase::IgnoreCase))
            return false;
        Notice=RynthStatus();
        return true;
    }
    Notice.Reset();
    return true;
}
#endif

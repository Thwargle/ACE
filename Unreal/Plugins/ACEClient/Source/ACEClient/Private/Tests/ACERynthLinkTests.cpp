#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS
#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/SVirtualWindow.h"
#include "Widgets/SOverlay.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "RenderingThread.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "ACETestDatDirectory.h"
#include "ACESession.h"
#include "Mods/ACEPluginSubsystem.h"
#include "Mods/Rynth/ACERynthLink.h"
#include "Misc/ScopeExit.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACERynthLinkTest, "ACE.Plugins.RynthLink",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FACERynthLinkTest::RunTest(const FString&)
{
    using Link=FACERynthLink;
    auto Session=MakeShared<FACESession>();
    auto Bridge=MakeShared<Link>(nullptr,Session);
    Bridge->Start();
    constexpr uint32 Player=0x50000001, Item=0x80000002;
    Session->SetState(EACESessionState::Connecting);
    Session->SetState(EACESessionState::AwaitCharacterList);
    FACEBinaryWriter List;
    List.WriteUInt32(ACEOpcode::CharacterList);
    List.WriteUInt32(0); List.WriteUInt32(1); List.WriteUInt32(Player);
    List.WriteString16L(TEXT("Rynth Test"));
    List.WriteUInt32(0); List.WriteUInt32(0); List.WriteUInt32(11);
    List.WriteString16L(TEXT("rynthfixture"));
    Session->HandleGameMessage(List.GetData(),FPlatformTime::Seconds());
    TestEqual(TEXT("The character list reaches the link before login"),Bridge->History.Num(),5+List.Num());
    TestEqual(TEXT("Character selection"),Session->GetState(),EACESessionState::CharacterSelect);
    const int32 HistorySize=Bridge->History.Num();
    Bridge->ObserveAction(false,{1,2,3,4});
    TestEqual(TEXT("No outbound traffic in the replay"),Bridge->History.Num(),HistorySize);

    // Rynth's HostBridge needs all three messages before it delivers login
    // to a plugin. Only sending PlayerCreate can leave it silently uninitialized.
    FACEBinaryWriter Description;
    Description.WriteUInt32(ACEOpcode::GameEvent);
    Description.WriteUInt32(Player); Description.WriteUInt32(1);
    Description.WriteUInt32(ACEGameEvent::PlayerDescription);
    Description.WriteUInt32(0); Description.WriteUInt32(10); // properties, type
    Description.WriteUInt32(0); Description.WriteUInt32(1); // vectors, health
    Description.WriteUInt32(0); Description.WriteUInt32(0); // options
    Description.WriteUInt32(0); Description.WriteUInt32(0); Description.WriteUInt32(0); // bar, pack, equipment
    auto CreateObject=[](uint32 Id,const TCHAR* Name,float X,uint32 Type,uint32 Flags)
    {
        FACEBinaryWriter W;
        W.WriteUInt32(ACEOpcode::ObjectCreate); W.WriteUInt32(Id);
        W.WriteUInt32(0x11); W.WriteUInt32(0x8000); W.WriteUInt32(0x400408);
        W.WriteUInt32(0x09080007);
        for (float V : {X,4.f,5.f,1.f,0.f,0.f,0.f}) W.WriteFloat(V);
        W.Pad(18); W.Align(); // physics timestamps
        W.WriteUInt32(0); W.WriteString16L(Name);
        W.WriteUInt16(1); W.WriteUInt16(0);
        W.WriteUInt32(Type); W.WriteUInt32(Flags);
        return W;
    };
    const auto Create=CreateObject(Player,TEXT("Rynth Test"),3.f,0x10,0x1c);
    const auto Nearby=CreateObject(Item,TEXT("Amber Test Lever"),4.f,0x80,0);
    FACEBinaryWriter Enter;
    Enter.WriteUInt32(ACEOpcode::PlayerCreate);
    Enter.WriteUInt32(Player);
    // Use ACE Player_Networking.SendSelf ordering, so position and state
    // come through the real client decoders on both login and re-entry.
    auto Login=[&]
    {
        Session->SetState(EACESessionState::EnteringWorld);
        Session->HandleGameMessage(Description.GetData(),FPlatformTime::Seconds());
        Session->HandleGameMessage(Enter.GetData(),FPlatformTime::Seconds());
        Session->HandleGameMessage(Create.GetData(),FPlatformTime::Seconds());
        Session->HandleGameMessage(Nearby.GetData(),FPlatformTime::Seconds());
        return TestTrue(TEXT("Received character pose enters world"),Session->GetState()==EACESessionState::InWorld &&
            Session->GetPlayerPosition().CellId==0x09080007 && Session->GetPlayerPosition().Location.Equals(FVector(3,4,5)));
    };
    if (!Login()) return false;
    TestFalse(TEXT("A link enabled mid-session cannot replay a partial login"),
        MakeShared<Link>(nullptr,Session)->bWholeHistory);
    TestFalse(TEXT("No command interception when offline"),Bridge->Command(TEXT("/ra help")));

    FString HostFile;
    if (FParse::Value(FCommandLine::Get(),TEXT("RynthTestDiscovery="),HostFile))
    {
        // Optional integration run. Only synthetic character data goes to this isolated host.
        Bridge->DiscoveryFile=HostFile;
        Bridge->DatDirectory=ACETestDatDirectory();
        Bridge->RequestedPlugins={TEXT("RynthVision")};
        // First attach to a session that has already received PlayerCreate.
        // The second login below uses the same open socket.
        bool Help=false, Loaded=false;
        const auto Chat=Session->OnChatMessage.AddLambda([&](const FString& Line,const FString&,int32)
        {
            Help|=Line.Contains(TEXT("/ra help"));
            Loaded|=Line.Contains(TEXT("plugins:")) && Line.Contains(TEXT("RynthAi"));
        });
        ON_SCOPE_EXIT { Session->OnChatMessage.Remove(Chat); };
        auto WaitFor=[&](TFunctionRef<bool()> Condition)
        {
            const double Until=FPlatformTime::Seconds()+15;
            while (FPlatformTime::Seconds()<Until)
            {
                Bridge->Tick(0);
                if (Condition()) return true;
                FPlatformProcess::Sleep(.01f);
            }
            return false;
        };
        if (!TestTrue(TEXT("Original RynthHost negotiates v1"),WaitFor([&]{return Bridge->Phase==Link::EPhase::Ready;}))) return false;
        TestTrue(TEXT("Optional plugin negotiation"),Bridge->Plugins.Contains(TEXT("RynthVision")) &&
            Bridge->Plugins.Contains(TEXT("RynthAi")) && Bridge->Plugins.Contains(TEXT("RynthNav")) &&
            !Bridge->Plugins.Contains(TEXT("RynthSort")) && Bridge->OptionalPlugins.Contains(TEXT("RynthSort")));
        TestTrue(TEXT("Host advertises results and extra commands"),Bridge->bResults && Bridge->Prefixes.Contains(TEXT("/rv")));
        TestTrue(TEXT("Send /rynth to original host"),Bridge->Command(TEXT("/rynth")));
        TestTrue(TEXT("Send /ra help to original plugin"),Bridge->Command(TEXT("/ra help")));
        TestTrue(TEXT("Plugin list and help appear in local chat"),WaitFor([&]{return Loaded && Help;}));
        TestTrue(TEXT("Original RynthAi issues a turn using AC headings"),
            Bridge->Command(TEXT("/mt face 135")) && WaitFor([&]{return Bridge->Heading.Get(0)==135.f;}));
        if (Bridge->Heading.IsSet())
        {
            Session->PlayerPosition.SetAceFacingFromUnrealDir2D(
                FACEPosition::UnrealDirFromAceHeadingDegrees(Bridge->Heading.GetValue()));
            Bridge->Heading.Reset();
        }
        TestTrue(TEXT("RynthAi finds the replayed object by name and selects it"),
            Bridge->Command(TEXT("/ra select Amber Test Lever")) &&
            WaitFor([&]{return Session->GetSelectedObject().Guid==int32(Item);}));
        bool Used=false;
        auto Sent=Session->OnWorldMessage.AddLambda([&](bool Inbound,const TArray<uint8>& Bytes)
        {
            if (Inbound || Bytes.Num()!=16) return;
            FACEBinaryReader R(Bytes);
            if (R.ReadUInt32()!=ACEOpcode::GameAction) return;
            R.Skip(4);
            Used|=R.ReadUInt32()==ACEGameAction::Use && R.ReadUInt32()==Item;
        });
        TestTrue(TEXT("Original RynthAi use reaches the client game-action queue"),
            Bridge->Command(TEXT("/ra use Amber Test Lever")) && WaitFor([&]{return Used;}));
        Session->OnWorldMessage.Remove(Sent);
        FACEBinaryWriter View;
        View.WriteFloat(1600); View.WriteFloat(1000); View.WriteFloat(1); View.WriteUInt8(1);
        Bridge->Queue(Link::UiView,View.GetData());
        Bridge->Command(TEXT("/ra remote show"));
        TestTrue(TEXT("Host sends the atlas and a non-empty panel frame"),WaitFor([&]{
            return Bridge->Panels && Bridge->Panels->FramesReceived>0 && Bridge->TextureBytes.Contains(1)
                && Bridge->Panels->DrawnBounds().bIsValid;
        }));
        if (!Bridge->Panels) return false;
        // The test runs without a game viewport. Send input at the same point
        // in the frame as UpdateView does for a real controller.
        auto Hover=[&](float X,float Y,bool Want)
        {
            Bridge->PanelMouseMove(X,Y);
            Bridge->Queue(Link::UiInput,Bridge->Input.GetData());
            Bridge->Input.Reset();
            return WaitFor([&]{return Bridge->Panels && Bridge->Panels->WantsMouse()==Want;});
        };
        TestTrue(TEXT("Dashboard captures the pointer"),Hover(40,110,true));
        if (!Bridge->Panels) return false;
        TestFalse(TEXT("Quick move off the dashboard gives the game its first click"),
            Bridge->Panels->CapturesAt(FVector2f(1160,650)));
        TestTrue(TEXT("Empty space releases it"),Hover(1160,650,false));
        if (!Bridge->Panels) return false;
        if (FApp::CanEverRender() && FSlateApplication::IsInitialized())
        {
            TestTrue(TEXT("Quick move onto the dashboard captures the first click"),
                Bridge->Panels->CapturesAt(FVector2f(40,110)));
            const FVector2D Size(1600,1000);
            const auto Window=SNew(SVirtualWindow).Size(Size);
            const auto Content=SNew(SOverlay);
            Window->SetContent(Content);
            auto* Viewport=NewObject<UGameViewportClient>(GEngine);
            PRAGMA_DISABLE_DEPRECATION_WARNINGS
            Viewport->SetViewportOverlayWidget(Window,Content);
            PRAGMA_ENABLE_DEPRECATION_WARNINGS
            Bridge->Panels->Show(true,Viewport);
            FWidgetRenderer Renderer(true,true);
            auto* Target=FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,true);
            FHittestGrid Grid;
            for (int32 Pass=0;Pass<3;++Pass)
            {
                ++GFrameCounter;
                Renderer.DrawWindow(Target,Grid,Window,1.f,Size,0.f);
                FlushRenderingCommands();
            }
            TArray<FColor> Pixels;
            Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels);
            int32 Opaque=0;
            for (const FColor& Pixel : Pixels) if (Pixel.A>100 && Pixel.R>100) ++Opaque;
            TestTrue(TEXT("Slate paints foreground pixels from the host atlas"),Opaque>200);
            if (Pixels.Num()==1600*1000)
            {
                TArray64<uint8> PNG;
                FImageUtils::PNGCompressImageArray(1600,1000,Pixels,PNG);
                const FString Directory=FPaths::ProjectSavedDir()/TEXT("Automation");
                IFileManager::Get().MakeDirectory(*Directory,true);
                FFileHelper::SaveArrayToFile(PNG,*(Directory/TEXT("RynthLink.png")));
            }
            float Width=0,Height=0,Scale=0;
            bool Visible=false;
            TestTrue(TEXT("Viewport dimensions from Slate"),Bridge->Panels->TakeViewChange(Width,Height,Scale,Visible)
                && Visible && Width==1600 && Height==1000 && Scale==1);
            AddInfo(Bridge->Panels->Describe());
            Bridge->Panels->Show(false);
            TestTrue(TEXT("Hiding panels releases input and reports visibility"),
                Bridge->Panels->TakeViewChange(Width,Height,Scale,Visible) && !Visible && !Bridge->Panels->WantsMouse());
        }
        // Fresh profiles in RynthSuite 44e83da place the remote at the
        // centre of the 1600x1000 view, left of the crosshair. Click its X.
        if (TestTrue(TEXT("Mini Remote takes pointer input"),Hover(672,58,true)))
        {
            for (bool Down : {true,false})
            {
                Bridge->PanelMouseButton(0,Down);
                Bridge->Queue(Link::UiInput,Bridge->Input.GetData());
                Bridge->Input.Reset();
                Bridge->Tick(0);
                FPlatformProcess::Sleep(.08f);
            }
            TestTrue(TEXT("The close click leaves the dashboard visible"),WaitFor([&]{
                if (!Bridge->Panels) return false;
                const auto Bounds=Bridge->Panels->DrawnBounds();
                return Bounds.bIsValid && Bounds.Max.X<400 && !Bridge->Panels->WantsMouse();
            }));
        }
        // Return to character selection without reconnecting the game socket.
        Session->HandleGameMessage(List.GetData(),FPlatformTime::Seconds());
        Bridge->Tick(0);
        FPlatformProcess::Sleep(.15f);
        if (!Login()) return false;
        Help=false;
        Bridge->Command(TEXT("/ra help"));
        TestTrue(TEXT("Plugin handles a second login without reconnect"),WaitFor([&]{return Help;}));
        Bridge->Restart();
        if (!TestTrue(TEXT("Host reconnects"),WaitFor([&]{return Bridge->Phase==Link::EPhase::Ready;}))) return false;
        Help=false;
        Bridge->Command(TEXT("/ra help"));
        TestTrue(TEXT("Replay restores in-world command handling"),WaitFor([&]{return Help;}));
        Bridge->Close();
    }

    Bridge->Out.Reset();
    Bridge->bWholeHistory=true;
    auto Receive=[&](uint8 Type, const FACEBinaryWriter& W)
    {
        FACEBinaryReader R(W.GetData());
        return Bridge->Dispatch(Type,R);
    };
    FACEBinaryWriter A;
    A.WriteUInt32(9); A.WriteUInt32(ACEGameAction::ChangeCombatMode); A.WriteUInt32(8);
    Bridge->Phase=Link::EPhase::Hello;
    TestFalse(TEXT("No actions before acknowledgement"),Receive(Link::TrackedAction,A));
    TestFalse(TEXT("Reject another protocol"),Bridge->Acknowledge(TEXT("{\"protocol\":2,\"commandPrefixes\":[]}")));
    Bridge->bLate=true;
    auto OldHost=MakeShared<Link>(nullptr,Session);
    OldHost->bLate=OldHost->bWholeHistory=true;
    TestFalse(TEXT("No late attach to host without replay"),OldHost->Acknowledge(TEXT("{\"protocol\":1,\"commandPrefixes\":[]}")));
    const FTCHARToUTF8 Ack(TEXT("{\"protocol\":1,\"commandPrefixes\":[\"/ra\",\"/rynth\"],\"features\":[\"replay\",\"action_results\"]}"));
    FACEBinaryWriter Packet;
    Packet.WriteUInt32(Ack.Length()+1); Packet.WriteUInt8(Link::HelloAck);
    Packet.WriteBytes(reinterpret_cast<const uint8*>(Ack.Get()),Ack.Length());
    Bridge->In.Append(Packet.GetData().GetData(),6);
    TestTrue(TEXT("Wait for remaining TCP bytes"),Bridge->ParseFrames() && Bridge->Phase==Link::EPhase::Hello);
    Bridge->In.Append(Packet.GetData().GetData()+6,Packet.Num()-6);
    if (!TestTrue(TEXT("Fragmented hello"),Bridge->ParseFrames() && Bridge->Phase==Link::EPhase::Ready)) return false;
    TestTrue(TEXT("Ordered, delimited replay"),Bridge->Out.Num()==Bridge->History.Num()+10
        && Bridge->Out[4]==Link::ReplayBegin && Bridge->Out[9]==Link::ServerMessage && Bridge->Out.Last()==Link::ReplayEnd);

    auto* Plugins=NewObject<UACEPluginSubsystem>(NewObject<UGameInstance>());
    Plugins->RynthLink=Bridge;
    TestTrue(TEXT("Retail prefix normalization"),Plugins->DispatchRynthCommand(TEXT("@RA help")));
    TestFalse(TEXT("Only exact prefix matches"),Plugins->DispatchRynthCommand(TEXT("@radio")));
    TestFalse(TEXT("Ordinary chat is untouched"),Plugins->DispatchRynthCommand(TEXT("hello")));
    Plugins->RynthLink.Reset();

    Bridge->Out.Reset();
    Bridge->UpdatePlayer(10);
    TestTrue(TEXT("Pose, cell, contact and selection"),Bridge->Out.Num()==47 && Bridge->Out[4]==Link::Pose &&
        Bridge->Out[37]==1 && Bridge->Out[42]==Link::Selection);
    Bridge->Out.Reset();
    Session->ApplyServerTime(234567.0,FPlatformTime::Seconds(),TEXT("RynthLink test"));
    Bridge->UpdatePlayer(10.1);
    TestTrue(TEXT("Clock sync without redundant stationary pose"),Bridge->Out.Num()==13 && Bridge->Out[4]==Link::ServerTime);
    Bridge->Out.Reset();
    Bridge->UpdatePlayer(10.2);
    TestTrue(TEXT("No duplicate clock or pose"),Bridge->Out.IsEmpty());
    Bridge->UpdatePlayer(11);
    TestTrue(TEXT("Heartbeat with unchanged pose"),Bridge->Out.Num()==38 && Bridge->Out[4]==Link::Pose);
    Bridge->Out.Reset();
    const auto Before=Session->NextGameActionSequence;
    TestTrue(TEXT("Action result, no feedback loop"),Receive(Link::TrackedAction,A) && Bridge->Out.Num()==14
        && Bridge->Out[4]==Link::ActionResult && Bridge->Out[5]==9 && Bridge->Out[9]==0 && Session->NextGameActionSequence==Before+1);
    Bridge->Out.Reset();
    Session->SendCastSpell(123,Player);
    TestTrue(TEXT("Observe player casts without the sequence wrapper"),Bridge->Out.Num()==17 &&
        Bridge->Out[4]==Link::OwnAction && Bridge->Out[5]==ACEGameAction::CastTargetedSpell);
    auto Request=[&](uint32 Op, uint32 Id, uint8 Status)
    {
        Bridge->Out.Reset();
        FACEBinaryWriter RequestBody;
        RequestBody.WriteUInt32(27); RequestBody.WriteUInt32(Op); RequestBody.WriteUInt32(Id);
        return Receive(Link::TrackedAction,RequestBody) && Bridge->Out.Num()==14 && Bridge->Out[9]==Status;
    };
    {
        TGuardValue<bool> LoggingOut(Session->bLogOffPending,true);
        TestTrue(TEXT("Login queries stop at logout"),Request(ACEGameAction::IdentifyObject,Item,3)
            && Request(ACEGameAction::QueryHealth,Player,3));
    }
    TestTrue(TEXT("Movement and login cannot be sent as actions"),Request(ACEGameAction::LoginComplete,1,2));
    TestTrue(TEXT("Unknown item refused with code"),Request(ACEGameAction::Use,123,2) && Bridge->Out[10]==0x38);
    TestTrue(TEXT("Use reaches normal client busy tracking"),Request(ACEGameAction::Use,Item,0) && Session->IsUseBusy());
    TestTrue(TEXT("Concurrent use is busy"),Request(ACEGameAction::Use,Item,1) && Bridge->Out[10]==0x1d);

    // Exercise the host-to-session mapping against the actual serialized actions.
    // Give each request its own world so one test's pending inventory operation
    // or spell cannot affect the next.
    constexpr uint32 Other=0x80000003;
    auto CheckWire=[&](uint32 Opcode, std::initializer_list<uint32> Words, const TCHAR* Message=nullptr)
    {
        auto S=MakeShared<FACESession>();
        S->State=EACESessionState::InWorld;
        S->PlayerGuid=Player;
        for (uint32 Guid : {Item,Other})
        {
            auto& Object=S->WorldObjects.FindOrAdd(int32(Guid));
            Object.Guid=int32(Guid);
            Object.ContainerId=Player;
            Object.WeenieClassId=123;
            Object.StackSize=5;
            Object.MaxStackSize=100;
        }
        S->Confirmations.Add({3,7,TEXT("Test")});
        S->OpenVendorGuid=int32(Other);
        S->VendorItemTypes=0xffffffff;
        S->VendorMinValue=S->VendorMaxValue=-1;
        auto& Product=S->WorldObjects.FindChecked(int32(Item));
        Product.Value=50;
        Product.ItemType=0x80;
        Product.VendorQuantityAvailable=5;
        S->VendorMerchandise.Add(Product);
        S->TradePartnerGuid=int32(Other);
        S->TradeInitiatorGuid=Player;
        S->TradeStamp=1.0;
        S->TradeSelfItems={int32(Item)};
        auto TestLink=MakeShared<Link>(nullptr,S);
        TestLink->Phase=Link::EPhase::Ready;
        TArray<uint8> Wire;
        S->OnWorldMessage.AddLambda([&](bool Inbound,const TArray<uint8>& Bytes){if (!Inbound) Wire=Bytes;});
        FACEBinaryWriter Body;
        Body.WriteUInt32(Opcode);
        for (uint32 Word : Words) Body.WriteUInt32(Word);
        if (Message) Body.WriteString16L(Message);
        if (Opcode==0x005d) Body.WriteString16L(TEXT("Recipient"));
        FACEBinaryReader Reader(Body.GetData());
        const bool Processed=TestLink->Dispatch(Link::Action,Reader);
        if (Opcode==ACEGameAction::AcceptTrade || Opcode==ACEGameAction::Sell || Opcode==ACEGameAction::Buy)
        {
            // Same request arrives after an inventory, vendor or trade update.
            S->TradeSelfItems.Reset();
            S->VendorCurrencyWeenie=1;
            Product.StackSize++;
            FACEBinaryReader Stale(Body.GetData());
            const uint32 StaleOp=Stale.ReadUInt32();
            uint32 Code=0;
            TestTrue(TEXT("No stale transaction"),TestLink->Perform(StaleOp,Stale,Code)==Link::EResult::Refused
                && S->NextGameActionSequence==2);
        }
        FACEBinaryReader Result(Wire);
        TestTrue(*FString::Printf(TEXT("Native F7B1 wire format for 0x%04X"),Opcode),
            Processed && Result.CanRead(12) && Result.ReadUInt32()==ACEOpcode::GameAction && Result.ReadUInt32()==1
            && Result.Remaining()==Body.Num() && !FMemory::Memcmp(Result.GetData()+8,Body.GetData().GetData(),Body.Num()));
    };
    CheckWire(0x0008,{Other,1,0x3f000000});
    CheckWire(0x000a,{Other,2,0x3f800000});
    CheckWire(0x0015,{},TEXT("hi"));
    CheckWire(0x0015,{},TEXT("@myquests"));
    CheckWire(0x0019,{Item,Player,0});
    CheckWire(0x001a,{Item,uint32(ACEEquipMask::Held)});
    CheckWire(0x001b,{Item});
    CheckWire(0x0035,{Item,Other});
    CheckWire(0x0036,{Item});
    CheckWire(0x0044,{3,100});
    CheckWire(0x0045,{1,100});
    CheckWire(0x0046,{15,100});
    CheckWire(0x0047,{15,4});
    CheckWire(0x0048,{123});
    CheckWire(0x004a,{Player,123});
    CheckWire(0x0053,{8});
    CheckWire(0x0054,{Item,Other,3});
    CheckWire(0x0055,{Item,Player,0,3});
    CheckWire(0x005d,{},TEXT("Test message"));
    CheckWire(0x005f,{Other,1,2,Item,0});
    CheckWire(0x0060,{Other,1,5,Item});
    CheckWire(0x0063,{});
    CheckWire(0x00c8,{Item});
    CheckWire(0x00cd,{Other,Item,1});
    CheckWire(0x0195,{Other});
    CheckWire(0x01b7,{});
    CheckWire(0x01bf,{Other});
    CheckWire(0x01df,{},TEXT("Test"));
    CheckWire(0x01e1,{},TEXT("Test"));
    CheckWire(0x01f6,{Other});
    CheckWire(0x01f7,{});
    CheckWire(0x01f8,{Item,0});
    CheckWire(0x01fa,{Other,0,0x3ff00000,2,1,1,0,1,Item,0,0});
    CheckWire(0x01fb,{});
    CheckWire(0x0204,{});
    CheckWire(0x0275,{3,7,1});
    CheckWire(0x027d,{Item,1,Other});

    FACEBinaryWriter Keys,Turn;
    Keys.WriteUInt32(0x45000005); Keys.WriteUInt8(1); Keys.WriteUInt8(1);
    Turn.WriteFloat(270);
    Receive(Link::Key,Keys); Receive(Link::Face,Turn);
    float F=0,R=0,T=0; bool Running=false; TOptional<float> Bearing;
    auto Move=[&]{return Bridge->Move(false,false,F,R,T,Running,Bearing);};
    TestTrue(TEXT("Run forward and face west"),Move() && Running && F==1 && Bearing.Get(0)==270);
    Session->OnPlayerTeleportStarted.Broadcast();
    TestFalse(TEXT("Teleport releases keys"),Move());
    Receive(Link::Key,Keys);
    Bridge->Move(true,false,F,R,T,Running,Bearing);
    TestFalse(TEXT("Manual steering wins"),Move());

    FACEBinaryWriter Picture;
    Picture.WriteUInt32(1); Picture.WriteUInt8(7); Picture.WriteUInt32(1);
    Picture.WriteUInt32(3); Picture.WriteUInt32(3); Picture.WriteUInt32(1);
    for (int32 I=0; I<3; ++I)
    {
        Picture.WriteFloat(I==1?55:10); Picture.WriteFloat(I==2?75:10);
        Picture.WriteFloat(0); Picture.WriteFloat(0); Picture.WriteUInt32(0xffffffffu);
    }
    for (uint16 I=0; I<3; ++I) Picture.WriteUInt16(I);
    Picture.WriteFloat(0); Picture.WriteFloat(0); Picture.WriteFloat(100); Picture.WriteFloat(100);
    Picture.WriteUInt64(1); Picture.WriteUInt32(0); Picture.WriteUInt32(0); Picture.WriteUInt32(3);
    TestTrue(TEXT("Panel triangle and capture flags"),Receive(Link::UiFrame,Picture) && Bridge->Panels->WantsMouse()
        && Bridge->Panels->WantsKeyboard() && Bridge->Panels->WantsText() && Bridge->Panels->DrawnBounds().Max.Y==75);
    Picture.GetDataMutable()[81]=99;
    TestFalse(TEXT("Bad vertex index rejected"),Receive(Link::UiFrame,Picture));
    FACEPosition World;
    World.CellId=0x0a080001; World.Location=FVector(3,4,5);
    TestTrue(TEXT("Draw and project across landblock boundary"),
        FVector(Link::BlockTransform(0x09080000).TransformPosition(FVector(195,5,4))).Equals(World.ToUnrealLocation(),.01));
    FACEBinaryWriter Shapes;
    Shapes.WriteUInt32(0x09080000); Shapes.WriteUInt32(3);
    for (int32 Kind=1; Kind<=3; ++Kind)
    {
        Shapes.WriteUInt8(Kind); Shapes.WriteUInt32(0x80ff0000);
        for (int32 J=0; J<(Kind==1?7:Kind==2?6:9); ++J) Shapes.WriteFloat(J+.5f);
    }
    TestTrue(TEXT("World line, ring, triangle"),Receive(Link::Draw3D,Shapes));
    Shapes.GetDataMutable().Pop();
    TestFalse(TEXT("Truncated shape rejected"),Receive(Link::Draw3D,Shapes));
    Bridge->In={0xff,0xff,0xff,0xff};
    TestFalse(TEXT("Malformed TCP length"),Bridge->ParseFrames());
    Receive(Link::Key,Keys);
    Bridge->Close();
    TestFalse(TEXT("Disconnect releases movement"),Move());
    TestFalse(TEXT("No input capture after disconnect"),Bridge->Panels.IsValid());
    Session->HandleGameMessage(List.GetData(),FPlatformTime::Seconds());
    TestEqual(TEXT("Switching character discards old replay"),Bridge->History.Num(),HistorySize);
    Session->SetState(EACESessionState::Disconnected);
    TestTrue(TEXT("Logout discards retained data"),Bridge->History.IsEmpty());
    return true;
}
#endif

#pragma once
#include "CoreMinimal.h"

#if PLATFORM_WINDOWS
#include "ACETypes.h"
#include "Mods/Rynth/RynthPanels.h"
#include "Protocol/ACEBinaryWriter.h"

class FACESession;
class FACEBinaryReader;
class UACEPluginSubsystem;
class UProceduralMeshComponent;

// RynthLink protocol 1, draft 0.5. One opt-in connection per game instance.
// All callbacks, including nonblocking socket IO, run on the game thread.
class FACERynthLink final : public IRynthPanelInput, public TSharedFromThis<FACERynthLink>
{
public:
    FACERynthLink(UACEPluginSubsystem* Owner, TSharedRef<FACESession> InSession);
    ~FACERynthLink();
    void Start();
    bool Command(const FString& Line);
    FString Status() const;
    void Restart();
    bool Move(bool Manual, bool Blocked, float& Forward, float& Strafe, float& Turn, bool& Running, TOptional<float>& Bearing);
    TArray<FString> RequestedPlugins;
    bool bShowPanels = true;

private:
    friend class FACERynthLinkTest;
    friend class FACEAppraisalCommandContextTest;
    enum class EResult : uint8 { Accepted, Busy, Refused, Failed };
    enum class EPhase { Idle, Connecting, Hello, Ready };
    enum EFrame : uint8
    {
        Hello=1, ServerMessage=2, Pose=3, ServerTime=4, ChatCommand=5, OwnAction=6, Selection=7,
        UiView=8, UiInput=9, ReplayBegin=10, ReplayEnd=11, ActionResult=12, Camera=13,
        HelloAck=0x81, Action=0x82, Print=0x83, TrackedAction=0x84,
        Key=0x90, AutoRun=0x91, Stop=0x92, Face=0x93, Jump=0x94, Select=0xa0,
        UiTexture=0xb0, UiFrame=0xb1, Draw3D=0xc0
    };
    static constexpr int32 MaxFrame = 16 * 1024 * 1024;
    static constexpr int32 MaxHistory = 16 * 1024 * 1024;
    bool Tick(float);
    void StateChanged(EACESessionState State);
    void Incoming(const TArray<uint8>& Bytes);
    void ObserveAction(bool Inbound, const TArray<uint8>& Bytes);
    void Connect(double Now);
    void Close();
    bool Pump();
    bool ParseFrames();
    void Queue(EFrame Type, TConstArrayView<uint8> Body = {});
    bool Dispatch(uint8 Type, FACEBinaryReader& Body);
    bool Acknowledge(const FString& Json);
    void UpdatePlayer(double Now);
    bool CanPlay() const;
    EResult Perform(uint32 Op, FACEBinaryReader& Payload, uint32& Code);
    void Release();
    void Movement(uint8 Type, FACEBinaryReader& Body);

    void UpdateView();
    bool Texture(FACEBinaryReader& Data);
    bool Frame(FACEBinaryReader& Data);
    bool Shapes(FACEBinaryReader& Data);
    static FMatrix BlockTransform(uint32 Block);
    void ClearShapes();
    void PanelMouseMove(float X, float Y) override;
    void PanelMouseButton(int32 Button, bool Down) override;
    void PanelWheel(float Dx, float Dy) override;
    void PanelKey(int32 VirtualKey, bool Down) override;
    void PanelChar(uint32 CodePoint) override;
    void PanelFocusLost() override;

    TWeakObjectPtr<UACEPluginSubsystem> Host;
    TSharedRef<FACESession> Session;
    FTSTicker::FDelegateHandle Ticker;
    FString DiscoveryFile, DatDirectory;
    class FSocket* Socket = nullptr;
    EPhase Phase = EPhase::Idle;
    double RetryAt=0, Deadline=0, NextPose=0, NextTime=0, PoseHeartbeat=0;
#if !UE_BUILD_SHIPPING
    bool bTrace=false;
    double NextTrace=0;
#endif
    TArray<uint8> In, Out, History, ServerNameMessage, LastPose, LastCamera;
    int32 Sent=0;
    TOptional<int32> LastSelection;
    bool bWholeHistory=false, bEntered=false, bLate=false, bSending=false, bOverflow=false, bResults=false;
    TArray<FString> Prefixes, Plugins, OptionalPlugins;
    TSet<uint32> Held, RunningKeys;
    TOptional<float> Heading;
    bool bAutoRun=false, bOwnJump=false;
    TSharedPtr<FRynthPanels> Panels;
    FACEBinaryWriter Input;
    TMap<uint64,int32> TextureBytes;
    TWeakObjectPtr<UProceduralMeshComponent> Overlay;
};
#endif

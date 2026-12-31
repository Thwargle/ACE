#include "Mods/Rynth/ACERynthLink.h"

#if PLATFORM_WINDOWS
#include "ACEPlayerController.h"
#include "ACEDatSubsystem.h"
#include "ACESession.h"
#include "Mods/ACEPluginSubsystem.h"
#include "Protocol/ACEBinaryReader.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"
#include "SceneView.h"

void FACERynthLink::PanelMouseMove(float X, float Y)
{
    Input.WriteUInt8(1); Input.WriteFloat(X); Input.WriteFloat(Y);
}

void FACERynthLink::PanelMouseButton(int32 Button, bool Down)
{
    Input.WriteUInt8(2); Input.WriteUInt8(Button); Input.WriteUInt8(Down);
}

void FACERynthLink::PanelWheel(float Dx, float Dy)
{
    Input.WriteUInt8(3); Input.WriteFloat(Dx); Input.WriteFloat(Dy);
}

void FACERynthLink::PanelKey(int32 VirtualKey, bool Down)
{
    Input.WriteUInt8(4); Input.WriteUInt16(VirtualKey); Input.WriteUInt8(Down);
}

void FACERynthLink::PanelChar(uint32 CodePoint)
{
    Input.WriteUInt8(5); Input.WriteUInt32(CodePoint);
}

void FACERynthLink::PanelFocusLost()
{
    Input.WriteUInt8(6);
}

// Rynth uses east, up, north in metres relative to the landblock. Keep this
// matrix in double precision through projection, even at the edge of Dereth.
FMatrix FACERynthLink::BlockTransform(uint32 Block)
{
    FACEPosition Origin;
    Origin.CellId=int32(Block);
    return FMatrix(FPlane(-100,0,0,0),FPlane(0,0,100,0),FPlane(0,100,0,0),FPlane(Origin.ToUnrealLocation(),1));
}

void FACERynthLink::UpdateView()
{
    if (!Host.IsValid() || !Panels) return;
    auto* GI=Host->GetGameInstance();
    auto* PC=Cast<AACEPlayerController>(GI->GetFirstLocalPlayerController());
    auto* Viewport=GI->GetGameViewportClient();
    const bool Visible=CanPlay() && PC && Viewport && !PC->IsVRActive() && !PC->IsMobileActive()
        && !PC->IsDesktopInterfaceHidden() && !Host->IsWorldViewHidden();
    Panels->Show(Visible && bShowPanels,Viewport);
    if (Input.Num())
    {
        Queue(UiInput,Input.GetData());
        Input.Reset();
    }
    float Width,Height,Scale;
    bool Show;
    if (Panels->TakeViewChange(Width,Height,Scale,Show))
    {
        FACEBinaryWriter W;
        W.WriteFloat(Width); W.WriteFloat(Height); W.WriteFloat(Scale); W.WriteUInt8(Show);
        Queue(UiView,W.GetData());
    }
    if (Overlay.IsValid() && Overlay->IsVisible()!=Visible) Overlay->SetVisibility(Visible);
    if (!Visible || !Viewport->Viewport || !PC->GetLocalPlayer()) return;
    FSceneViewProjectionData Data;
    if (!PC->GetLocalPlayer()->GetProjectionData(Viewport->Viewport,Data)) return;
    const uint32 Block=uint32(Session->GetPlayerPosition().CellId)&0xffff0000u;
    const FMatrix M=BlockTransform(Block)*Data.ComputeViewProjectionMatrix();
    FACEBinaryWriter W;
    W.WriteUInt32(Block);
    for (int32 Row=0; Row<4; ++Row)
        for (int32 Col=0; Col<4; ++Col) W.WriteFloat(float(M.M[Row][Col]));
    W.WriteFloat(Data.GetConstrainedViewRect().Width());
    W.WriteFloat(Data.GetConstrainedViewRect().Height());
    if (W.GetData()!=LastCamera)
    {
        Queue(Camera,W.GetData());
        LastCamera=W.GetData();
    }
}

bool FACERynthLink::Texture(FACEBinaryReader& R)
{
    if (!R.CanRead(9)) return false;
    const uint64 Id=R.ReadUInt64();
    const uint8 Op=R.ReadUInt8();
    if (!Op)
    {
        TextureBytes.Remove(Id);
        Panels->DestroyTexture(Id);
        return true;
    }
    if (Op!=1 || !R.CanRead(4)) return false;
    const int32 W=R.ReadUInt16(), H=R.ReadUInt16();
    if (!W || !H || W>8192 || H>8192 || int64(W)*H*4!=R.Remaining()) return false;
    int64 Total=R.Remaining();
    for (const auto& Texture : TextureBytes) if (Texture.Key!=Id) Total+=Texture.Value;
    if (Total>64*1024*1024 || (TextureBytes.Num()>=1024 && !TextureBytes.Contains(Id))) return false;
    TextureBytes.Add(Id,R.Remaining());
    if (FApp::CanEverRender()) Panels->SetTexture(Id,W,H,R.GetData()+R.Tell());
    return true;
}

bool FACERynthLink::Frame(FACEBinaryReader& R)
{
    if (!R.CanRead(9)) return false;
    R.Skip(4);
    const uint8 Flags=R.ReadUInt8();
    const uint32 Count=R.ReadUInt32();
    if (Count>4096) return false;
    FRynthUiFrame Picture;
    Picture.bWantMouse=Flags&1;
    Picture.bWantKeyboard=Flags&2;
    Picture.bWantText=Flags&4;
    static_assert(sizeof(FRynthUiVertex)==20);
    int64 DrawIndices=0;
    for (uint32 I=0; I<Count; ++I)
    {
        if (!R.CanRead(12)) return false;
        const uint32 V=R.ReadUInt32(), J=R.ReadUInt32(), C=R.ReadUInt32();
        if (20ll*V+2ll*J+36ll*C>R.Remaining()) return false;
        auto& List=Picture.Lists.AddDefaulted_GetRef();
        List.Vertices.SetNumUninitialized(V);
        if (V) FMemory::Memcpy(List.Vertices.GetData(),R.GetData()+R.Tell(),V*20);
        R.Skip(V*20);
        for (const auto& P : List.Vertices)
            if (!FMath::IsFinite(P.X) || !FMath::IsFinite(P.Y) || !FMath::IsFinite(P.U) || !FMath::IsFinite(P.V)) return false;
        List.Indices.SetNumUninitialized(J);
        if (J) FMemory::Memcpy(List.Indices.GetData(),R.GetData()+R.Tell(),J*2);
        R.Skip(J*2);
        for (uint32 K=0; K<C; ++K)
        {
            auto& Cmd=List.Commands.AddDefaulted_GetRef();
            for (auto& Value : Cmd.Clip)
            {
                Value=R.ReadFloat();
                if (!FMath::IsFinite(Value)) return false;
            }
            Cmd.Texture=R.ReadUInt64();
            Cmd.VtxOffset=R.ReadUInt32();
            Cmd.IdxOffset=R.ReadUInt32();
            Cmd.ElemCount=R.ReadUInt32();
            DrawIndices+=Cmd.ElemCount;
            if (Cmd.VtxOffset>V || Cmd.IdxOffset>J || Cmd.ElemCount>J-Cmd.IdxOffset || Cmd.ElemCount%3
                || DrawIndices>MaxFrame/2) return false;
            for (uint32 Index=0; Index<Cmd.ElemCount; ++Index)
                if (List.Indices[Cmd.IdxOffset+Index]>=V-Cmd.VtxOffset) return false;
        }
    }
    if (R.Remaining()) return false;
    Panels->SetFrame(MoveTemp(Picture));
    return true;
}

void FACERynthLink::ClearShapes()
{
    if (Overlay.IsValid())
    {
        AActor* Owner=Overlay->GetOwner();
        Overlay->DestroyComponent();
        if (IsValid(Owner)) Owner->Destroy();
    }
    Overlay.Reset();
}

bool FACERynthLink::Shapes(FACEBinaryReader& R)
{
    if (!R.CanRead(8)) return false;
    const uint32 Block=R.ReadUInt32(), Count=R.ReadUInt32();
    if (Count>512+256+8192) return false;
    if (!Count) { ClearShapes(); return true; }
    const FMatrix Transform=BlockTransform(Block);
    TArray<FVector> Vertices;
    TArray<int32> Indices;
    TArray<FLinearColor> Colors;
    auto Quad=[&](FVector A,FVector B,FVector C,FVector D,FLinearColor Color)
    {
        const int32 Base=Vertices.Num();
        Vertices.Append({A,B,C,D});
        Colors.Append({Color,Color,Color,Color});
        Indices.Append({Base,Base+1,Base+2,Base,Base+2,Base+3});
    };
    int32 Lines=0,Rings=0,Triangles=0;
    for (uint32 I=0; I<Count; ++I)
    {
        if (!R.CanRead(5)) return false;
        const uint8 Kind=R.ReadUInt8();
        if (Kind<1 || Kind>3) break;
        const uint32 Argb=R.ReadUInt32();
        const FLinearColor Color=FLinearColor::FromSRGBColor(FColor(Argb>>16,Argb>>8,Argb,Argb>>24));
        const int32 Floats=Kind==1?7:Kind==2?6:9;
        if (!R.CanRead(4*Floats)) return false;
        float V[9]={};
        for (int32 J=0; J<Floats; ++J)
        {
            V[J]=R.ReadFloat();
            if (!FMath::IsFinite(V[J]) || FMath::Abs(V[J])>100000) return false;
        }
        auto Point=[&](int32 J){return FVector(Transform.TransformVector(FVector(V[J],V[J+1],V[J+2])));};
        const FVector A=Point(0);
        if (Kind==1)
        {
            if (++Lines>512) return false;
            const FVector B=Point(3), Dir=(B-A).GetSafeNormal();
            const FVector Side=FVector::CrossProduct(Dir,FMath::Abs(Dir.Z)>.9?FVector::RightVector:FVector::UpVector).GetSafeNormal();
            for (FVector Normal : {Side,FVector::CrossProduct(Dir,Side)})
            {
                const FVector Offset=Normal*FMath::Max(0.5f,V[6]*50.f);
                Quad(A-Offset,A+Offset,B+Offset,B-Offset,Color);
            }
        }
        else if (Kind==2)
        {
            if (++Rings>256) return false;
            const float Radius=V[3]*100, Half=FMath::Max(.5f,V[4]*50.f);
            const FVector Up(0,0,V[5]*100);
            FVector Prev=FVector::ForwardVector;
            for (int32 K=1; K<=48; ++K)
            {
                const FVector Next=FRotator(0,K*7.5,0).Vector();
                Quad(A+Prev*(Radius-Half),A+Prev*(Radius+Half),A+Next*(Radius+Half),A+Next*(Radius-Half),Color);
                if (!Up.IsNearlyZero()) Quad(A+Prev*Radius,A+Prev*Radius+Up,A+Next*Radius+Up,A+Next*Radius,Color);
                Prev=Next;
            }
        }
        else
        {
            if (++Triangles>8192) return false;
            const int32 Base=Vertices.Num();
            Vertices.Append({A,Point(3),Point(6)});
            Colors.Append({Color,Color,Color});
            Indices.Append({Base,Base+1,Base+2});
        }
    }
    if (!Host.IsValid() || !Host->GetWorld() || !FApp::CanEverRender()) return true;
    UWorld* World=Host->GetWorld();
    if (Overlay.IsValid() && Overlay->GetWorld()!=World) ClearShapes();
    if (!Overlay.IsValid())
    {
        auto* Actor=World->SpawnActor<AActor>();
        if (!Actor) return true;
        auto* Mesh=NewObject<UProceduralMeshComponent>(Actor);
        Actor->SetRootComponent(Mesh);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetMaterial(0,Host->GetGameInstance()->GetSubsystem<UACEDatSubsystem>()->GetTerrainOverlayMaterial());
        Mesh->RegisterComponentWithWorld(World);
        Overlay=Mesh;
    }
    Overlay->SetWorldLocation(Transform.GetOrigin());
    Overlay->CreateMeshSection_LinearColor(0,Vertices,Indices,{}, {},Colors,{},false);
    return true;
}
#endif

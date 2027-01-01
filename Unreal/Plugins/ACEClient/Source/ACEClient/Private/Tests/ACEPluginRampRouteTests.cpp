#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "ACETestDatDirectory.h"
#include "Misc/ScopeExit.h"
#include "Misc/FileHelper.h"
#include "Interfaces/IPluginManager.h"
#include "ACEClientSubsystem.h"
#include "ACESession.h"
#include "ACEPlayerController.h"
#include "ACEDatSubsystem.h"
#include "ACEEnvCellActor.h"
#include "ACEHoverTooltipWidget.h"
#include "Dat/ACEEnvCellMeshBuilder.h"
#include "Mods/ACEPluginSubsystem.h"
#include "Mods/ACEPluginRouteGround.h"
#include "Mods/ACEDungeonPath.h"
#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEPluginVM.h"
#include "Mods/ACEVTProfile.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerInput.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FACEPluginRampRouteTest,"ACE.Plugins.RampRoute",
 EAutomationTestFlags::EditorContext|EAutomationTestFlags::ClientContext|EAutomationTestFlags::EngineFilter)
void FACEPluginRampRouteTest::GetTests(TArray<FString>& Names,TArray<FString>& Commands) const
{
 Names.Add(TEXT("Crossings"));Commands.Add(TEXT("Crossings"));
 Names.Add(TEXT("FacilityHub"));Commands.Add(TEXT("FacilityHub"));
 Names.Add(TEXT("DungeonJumps"));Commands.Add(TEXT("DungeonJumps"));
}
bool FACEPluginRampRouteTest::RunTest(const FString& Case)
{
 const auto Values=UWorld::InitializationValues().AllowAudioPlayback(false).RequiresHitProxies(false)
  .CreatePhysicsScene(true).CreateNavigation(false).CreateAISystem(false);
 auto* World=UWorld::CreateWorld(EWorldType::Game,false,NAME_None,nullptr,true,ERHIFeatureLevel::Num,&Values);
 auto& Context=GEngine->CreateNewWorldContext(EWorldType::Game);
 auto* GI=NewObject<UGameInstance>(GEngine);World->SetGameInstance(GI);
 Context.OwningGameInstance=GI;Context.SetCurrentWorld(World);GI->OnWorldChanged(nullptr,World);GI->Init();
 ON_SCOPE_EXIT {GI->Shutdown();GEngine->DestroyWorldContext(World);World->DestroyWorld(false);};
 auto* Dat=GI->GetSubsystem<UACEDatSubsystem>();auto* C=GI->GetSubsystem<UACEClientSubsystem>();
 auto* H=GI->GetSubsystem<UACEPluginSubsystem>();auto Session=C->GetSession();
 if(!Dat->LoadDatDirectory(ACETestDatDirectory()))return false;
 const uint32 Block=0x61460000;
 const FVector Origin=FACEPosition::AceVectorToUnreal(FVector(0x61*192,0x46*192,0),100);
 // Olthoi120 points 3-5: the reported fourth point lies part way down this ramp.
 TArray<FACEPosition> Route;
 for(const auto& V:TArray<TPair<uint32,FVector>>{{0x61460369,FVector(143.8828125,-170.611328125,0)},
  {0x61460370,FVector(152.173828125,-169.5478515625,-4.196249961853027)},
  {0x6146031D,FVector(168.595703125,-170.0341796875,-6)}})
 {FACEPosition P;P.CellId=V.Key;P.Location=V.Value;Route.Add(P);}
 FACEDatLandblockInfo Info;TestTrue(TEXT("Olthoi dungeon DAT exists"),Dat->LoadLandblockInfo(Block,Info));
 TArray<AACEEnvCellActor*> Rooms;
 for(uint32 Index=0;Index<Info.NumCells;++Index)
 {
  const uint32 Id=Block|(0x100+Index);const auto* Built=Dat->GetOrBuildEnvCellMesh(Id,100);
  if(!Built||Built->Origin.X<130||Built->Origin.X>180||Built->Origin.Y< -185||Built->Origin.Y> -155)continue;
  auto* Room=World->SpawnActor<AACEEnvCellActor>();Room->LoadEnvCell(Id,Origin,100);
  Rooms.Add(Room);
 }
 TestTrue(TEXT("Actual ramp and connected rooms loaded"),Rooms.Num()>=3);
 for(bool Hidden:{true,false})
 {
  for(auto* Room:Rooms){Room->SetActorHiddenInGame(Hidden);Room->SetEnvCellCollisionActive(!Hidden);}
  FACEPluginRouteGround Ground(*World);FACEPluginSightQuery Sight(*World,nullptr);
  for(bool Reverse:{false,true})
  {
   const FVector From=Route[Reverse?2:0].ToUnrealLocation(),To=Route[Reverse?0:2].ToUnrealLocation();
   TArray<FVector> Path;
   TestTrue(TEXT("Continuous floor sampling crosses the full ramp in both directions, even with collision culled"),Ground.Path(From,To,Path));
   TestTrue(TEXT("Ramp line has close floor samples"),Path.Num()>40);
   if(Path.Num()>2)
   {
    double MaxChordError=0;
    for(int32 I=1;I<Path.Num();++I)
    {
     TestTrue(TEXT("No ground line sample skips more than 50cm horizontally"),FVector::Dist2D(Path[I-1],Path[I])<=50.1);
     const double T=FVector::Dist2D(From,Path[I])/FVector::Dist2D(From,To);
     MaxChordError=FMath::Max(MaxChordError,FMath::Abs(Path[I].Z-FMath::Lerp(From.Z,To.Z,T)));
    }
    TestTrue(TEXT("Regression uses a ramp where the direct chord is over a metre from the floor"),MaxChordError>100);
   }
   TestTrue(TEXT("Ramp remains a reachable route entry despite the ground obstructing a straight sight chord"),Ground.Reachable(From,To,Sight));
   TestFalse(TEXT("XY coincidence cannot join another floor"),Ground.Reachable(From,From-FVector(0,0,600),Sight));
  }
 }
 for(auto* Room:Rooms){Room->SetActorHiddenInGame(false);Room->SetEnvCellCollisionActive(true);}
 auto* PC=World->SpawnActor<AACEPlayerController>();PC->Client=C;
 auto* Local=NewObject<ULocalPlayer>(GEngine);GI->AddLocalPlayer(Local,FPlatformUserId::CreateFromInternalId(0));
 PC->SetPlayer(Local);World->AddController(PC);
 auto* Pawn=World->SpawnActor<APawn>();auto* Capsule=NewObject<UCapsuleComponent>(Pawn);
 Capsule->InitCapsuleSize(48,90.75);Pawn->SetRootComponent(Capsule);Pawn->AddInstanceComponent(Capsule);Capsule->RegisterComponent();
 Pawn->SetActorEnableCollision(false);PC->Possess(Pawn);
 PC->PlayerInput=NewObject<UPlayerInput>(PC);PC->SetupInputComponent();
 PC->bRetailCursorInstalled=true;PC->HoverTooltipWidget=CreateWidget<UACEHoverTooltipWidget>(GI,UACEHoverTooltipWidget::StaticClass());
 PC->bEnterWorldLoading=false;PC->bWorldRevealActive=false;
 Session->PlayerGuid=12345;Session->State=EACESessionState::InWorld;
 FACEWorldObject Self;Self.Guid=12345;Self.SetupId=0x02000001;Self.bIsPlayer=true;Self.bIsSelf=true;
 Session->WorldObjects.Add(Self.Guid,Self);C->SetRunSkill(300);
 auto Plugin=H->Find(TEXT("ucm"));Plugin->Enabled=true;Plugin->Running=true;
 FString Source,Error;FFileHelper::LoadFileToString(Source,*(IPluginManager::Get().FindPlugin(TEXT("ACEClient"))->GetBaseDir()/TEXT("ClientMods/ucm/main.lua")));
 auto BeginWalk=[&](const FACEPosition& Pose)
 {
  Session->SetLocalPosition(Pose);PC->PredictedPose=Pose;PC->bHavePredictedPose=true;PC->bHaveLastServerPose=false;
  PC->bJumpAirborne=false;PC->bStandingJumpLocked=false;PC->StepHoldSeconds=0;PC->bLocalPredicting=false;
  Pawn->SetActorLocationAndRotation(Pose.ToUnrealLocation()+FVector(0,0,Capsule->GetScaledCapsuleHalfHeight()),Pose.ToUnrealQuat());
  H->MovementOwner.Empty();H->bRouteJoinRequested=false;Plugin->NextAction=0;
  auto S=MakeShared<FJsonObject>();S->SetBoolField(TEXT("ready"),true);S->SetNumberField(TEXT("player"),12345);
  for(const TCHAR* K:{TEXT("health"),TEXT("max_health"),TEXT("stamina"),TEXT("max_stamina"),TEXT("mana"),TEXT("max_mana")})S->SetNumberField(K,100);
  return S;
 };
 auto Drive=[&](FACEPluginVM& VM,const TSharedPtr<FJsonObject>& S,int Frame,float Rate)
 {
  const auto Current=PC->PredictedPose;auto Position=MakeShared<FJsonObject>();Position->SetNumberField(TEXT("cell"),uint32(Current.CellId));
  Position->SetNumberField(TEXT("x"),Current.Location.X);Position->SetNumberField(TEXT("y"),Current.Location.Y);Position->SetNumberField(TEXT("z"),Current.Location.Z);
  S->SetObjectField(TEXT("position"),Position);S->SetNumberField(TEXT("time"),100.+Frame/Rate);
  TSharedPtr<FJsonObject> Intent;
  if(!VM.Step(S,Plugin->Profile,Intent,Error)){AddError(Error);return false;}
  if(Intent)
  {
   FString Status;Intent->TryGetStringField(TEXT("status"),Status);
   if(Status==TEXT("Route complete"))return false;
   FString Action;Intent->TryGetStringField(TEXT("action"),Action);
   if(Action==TEXT("move")){Plugin->NextAction=0;H->Execute(*Plugin,Intent);}
  }
  ++GFrameCounter;PC->PlayerTick(1.f/Rate);
  return true;
 };
 TMap<FString,FVector> NativeResults;
 for(bool Legacy:{false,true})for(bool Reverse:{false,true})for(float Rate:{30.f,60.f,144.f})
 {
  TArray<TSharedPtr<FJsonValue>> Points;
  for(int32 I=0;I<Route.Num();++I)
  {
   const auto& Pos=Route[Reverse?Route.Num()-1-I:I];auto P=MakeShared<FJsonObject>();
   if(Legacy)
   {
    P->SetNumberField(TEXT("type"),0);P->SetNumberField(TEXT("ew"),(0x61*192+Pos.Location.X-24468)/240.);
    P->SetNumberField(TEXT("ns"),(0x46*192+Pos.Location.Y-24468)/240.);P->SetNumberField(TEXT("z"),Pos.Location.Z/240.);
    P->SetArrayField(TEXT("args"),{});
   }
   else {P->SetNumberField(TEXT("cell"),uint32(Pos.CellId));P->SetNumberField(TEXT("x"),Pos.Location.X);P->SetNumberField(TEXT("y"),Pos.Location.Y);P->SetNumberField(TEXT("z"),Pos.Location.Z);P->SetStringField(TEXT("kind"),TEXT("walk"));}
   Points.Add(MakeShared<FJsonValueObject>(P));
  }
  TSharedPtr<FJsonObject> Profile=MakeShared<FJsonObject>();
  if(Legacy){auto Nav=MakeShared<FJsonObject>();Nav->SetStringField(TEXT("format"),TEXT("nav"));Nav->SetNumberField(TEXT("mode"),4);Nav->SetArrayField(TEXT("points"),Points);TArray<FString> Issues;Profile=ACEVTProfile::Convert(Nav,Issues);TestEqual(TEXT("Equivalent VT coordinates import without warnings"),Issues.Num(),0);}
  else Profile->SetArrayField(TEXT("route"),Points);
  Profile->SetBoolField(TEXT("navigation"),true);Profile->SetBoolField(TEXT("buffing"),false);Profile->SetBoolField(TEXT("recovery"),false);Profile->SetStringField(TEXT("combat"),TEXT("off"));
  Plugin->Profile=Profile;FACEPluginVM VM;TestTrue(TEXT("UCM route policy loads"),VM.Load(Source,Error));
  FACEPosition Pose=Route[Reverse?2:0];Pose.SetAceFacingFromUnrealDir2D(Route[1].ToUnrealLocation()-Pose.ToUnrealLocation());
  auto S=BeginWalk(Pose);
  bool Completed=false;
  for(int32 Frame=0;Frame<int32(Rate*30);++Frame)
   if(!Drive(VM,S,Frame,Rate)){Completed=!HasAnyErrors();break;}
  AddInfo(FString::Printf(TEXT("Olthoi ramp legacy=%d reverse=%d fps=%.0f completed=%d final=%s"),Legacy,Reverse,Rate,Completed,*PC->PredictedPose.Location.ToString()));
  TestTrue(TEXT("Native and imported routes traverse step 4 under real player collision in both directions"),Completed);
  const FString Key=FString::Printf(TEXT("%d %.0f"),Reverse,Rate);
  if(!Legacy)NativeResults.Add(Key,PC->PredictedPose.Location);
  else TestTrue(TEXT("Imported VT and native UCM arrive at the same position"),PC->PredictedPose.Location.Equals(NativeResults[Key],.001));
 }
 // Load each ramp together with its adjoining rooms and the floor below.
 // The walkable incline in both dungeons is a static object in the lower room.
 auto LoadRoom=[&](uint32 Id)
 {
  const FVector Base=FACEPosition::AceVectorToUnreal(FVector((Id>>24)*192,((Id>>16)&255)*192,0),100);
  const auto* Built=Dat->GetOrBuildEnvCellMesh(Id,100);
  if(!TestNotNull(TEXT("Ramp room loads"),Built))return false;
  const auto Stabs=Built->StaticObjects;
  for(const auto& Obj:Stabs)Dat->GetOrBuildSetupMesh(Obj.Id,100,UACEDatSubsystem::ACEPlacementResting);
  auto* Room=World->SpawnActor<AACEEnvCellActor>();Room->LoadEnvCell(Id,Base,100);
  Rooms.Add(Room);Room->SetEnvCellCollisionActive(true);Room->EnsureStaticObjectsQueued();
  for(int I=0;I<200&&Room->HasPendingStaticObjects();++I)
  {++GFrameCounter;Room->Tick(.016f);FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);}
  return TestFalse(TEXT("Ramp collision is resident"),Room->HasPendingStaticObjects());
 };
 PC->ApplyPlayerCapsuleFromSetup(Self.SetupId);
 if(Case==TEXT("FacilityHub")||Case==TEXT("DungeonJumps"))
 {
  using namespace ACEAutoQuest;
  using FStop=FCollectionSite::FStop;
  // Replay the installed plugin's routes against the player collision scene.
  // Load adjacent rooms too, including connectors sharing the same origin.
  TSet<uint32> Loaded;
  uint32 LastBlock=0;
  int Hz=60,Skill=500;
  FParse::Value(FCommandLine::Get(),TEXT("HubHz="),Hz);
  FParse::Value(FCommandLine::Get(),TEXT("HubSkill="),Skill);
  if(Hz<=0||Hz>240||Skill<0)return false;
  C->SetRunSkill(Skill);C->SetJumpSkill(500);
  int Wardens=0,Exits=0,Offers=0,Legs=0,Jumps=0;
  auto Walk=[&](const FString& Label,FStop From,uint32 Goal,FVector2D Target,bool Descent,bool OnlyJumps=false)
  {
   TArray<FVector> Path;
   if(!TestTrue(*Label,ACEDungeonPath::Find(Dat,From.Cell,From.Point,Goal,Target,Path,Descent)))return From;
   if(Path.IsEmpty())return From;
   const FStop End{Goal,Path.Last()};
   if(OnlyJumps)
   {
    bool HasJump=false;
    for(int I=1;I<Path.Num();++I)
     if(ACEDungeonPath::JumpEdge(From.Cell,Path[I-1],Path[I])){HasJump=true;break;}
    if(!HasJump)return End;
   }
   if(LastBlock!=(From.Cell>>16))
   {
    for(auto* R:Rooms)R->Destroy();
    Rooms.Reset();Loaded.Reset();LastBlock=From.Cell>>16;
   }
   FACEDatLandblockInfo LB;
   if(!TestTrue(*Label,Dat->LoadLandblockInfo(From.Cell&0xffff0000u,LB)))return End;
   for(uint32 I=0;I<LB.NumCells;++I)
   {
    const uint32 Id=(From.Cell&0xffff0000u)+0x100+I;
    if(Loaded.Contains(Id))continue;
    FACEDatEnvCell Cell;
    if(!Dat->LoadEnvCell(Id,Cell))continue;
    FVector Previous=From.Point;
    for(const auto& P:Path)
    {
     if(FMath::PointDistToSegmentSquared(FVector(Cell.Origin),Previous,P)<15*15)
     {
      Loaded.Add(Id);
      if(!LoadRoom(Id))return End;
      break;
     }
     Previous=P;
    }
   }
   FACEPosition Pose;Pose.CellId=From.Cell;Pose.Location=From.Point+FVector(0,0,.005);
   PC->CancelPluginJump();PC->LandingWorldAceVelocity=FVector::ZeroVector;PC->LandingRootTrack.Reset();
   auto S=BeginWalk(Pose);
   auto Profile=MakeShared<FJsonObject>();Profile->SetBoolField(TEXT("buffing"),false);
   Plugin->Profile=Profile;FACEPluginVM VM;
   if(!TestTrue(TEXT("Load UCM"),VM.Load(Source,Error)))return End;
   FRun Run;Run.NetworkCell=Pose.CellId;Run.Gallery=MoveTemp(Path);
   int Frame=0;
   while(!Run.Gallery.IsEmpty())
   {
    const FVector P=Run.Gallery[0];
    const bool Jump=Run.Gallery.Num()>=2&&ACEDungeonPath::JumpEdge(Pose.CellId,P,Run.Gallery[1]);
    const double Radius=Jump?ACEDungeonPath::ApproachRadius(Run.Gallery):.8;
    auto Distance=[&](){return FVector::Distance(PC->PredictedPose.Location,P);};
    int Budget=int(Hz*(5+Distance()/3));
    if(Distance()>Radius||(Jump&&PC->IsLandingMotionActive()))
    {
     Run.Walk=Map(From.Cell>>16,P.X,P.Y);++Run.Revision;
     Configure({},Run,*Profile,PC->PredictedPose.Location.Z,false);
     while(Budget-->0)
     {
      if(Distance()>Radius)
      {
       if(!Drive(VM,S,++Frame,Hz))break;
      }
      else if(Jump&&(PC->IsPluginJumpPending()||PC->IsLandingMotionActive()))
      {
       H->MovementOwner.Empty();
       ++GFrameCounter;PC->PlayerTick(1.f/Hz);++Frame;
      }
      else break;
     }
     if(Budget<0||Distance()>Radius)
     {
      AddError(FString::Printf(TEXT("%s stopped at %s walking to %s"),*Label,*PC->PredictedPose.Location.ToString(),*P.ToString()));
      return End;
     }
    }
    if(Jump)
    {
     FACEPosition Landing=PC->PredictedPose;Landing.Location=Run.Gallery[1];
     const auto Here=PC->PredictedPose.Location;
     const auto Input=ACEDungeonPath::PlanJump(*C,Here,P,Landing.Location);
     if(!TestTrue(*Label,Input.IsSet()))return End;
     Landing.SetAceFacingFromUnrealDir2D(Landing.ToUnrealLocation()-PC->PredictedPose.ToUnrealLocation());
     H->MovementOwner.Empty();
     PC->QueuePluginJump(Input->Charge,Landing.ToUnrealQuat().Rotator().Yaw,Input->Forward);
     for(int Tick=0;Tick<Hz*6&&PC->IsPluginJumpPending();++Tick)
     {
      // The plugin holds Space by wall time. Advance it with the simulated frames.
      if(PC->PluginJumpStarted)PC->PluginJumpStarted-=1./Hz;
      ++GFrameCounter;PC->PlayerTick(1.f/Hz);++Frame;
     }
     const auto At=PC->PredictedPose.Location;
     if(PC->IsPluginJumpPending()||FVector::Distance(At,Landing.Location)>2.5)
     {
      AddError(FString::Printf(TEXT("%s jump from %s to %s ended at %s"),*Label,*Here.ToString(),*Landing.Location.ToString(),*At.ToString()));
      return End;
     }
     ++Jumps;
    }
    Run.Gallery.RemoveAt(0,Jump?2:1);
   }
   if(Descent)++Legs;
   return End;
  };
  // Re-entering with keys already in inventory can skip intermediate stops.
  // Replay all direct collection routes with jumps, even outside the Hub.
  if(Case==TEXT("DungeonJumps"))
  {
   for(const auto& Place:CollectionSites())if(Place.Portal)
   {
    const auto Label=FString::Printf(TEXT("%s, item %u"),Place.Entrance,Place.Item);
    // Both vaults have a ramp underneath a lip. Exercise them even when
    // the safe route has no jumps left after choosing the stairs.
    const bool Underpass=Place.Item==6126||Place.Item==25699;
    Walk(Label,{Place.EntryCell,Place.Arrival},Place.Cell,FVector2D(Place.Point),true,!Underpass);
   }
   TestTrue(TEXT("Replayed dungeon jumps"),Jumps>0);
   AddInfo(FString::Printf(TEXT("Dungeon collection at %d Hz: %d routes including %d jumps"),Hz,Legs,Jumps));
   Session->State=EACESessionState::Disconnected;
   return !HasAnyErrors();
  }
  // Every quest, including outdoor hunts, starts and returns here.
  // Eastham unlocks two separate portals for the same reward.
  FACEDatEnvCell Hub;
  if(!Dat->LoadEnvCell(0x8a020212,Hub))return false;
  const FStop Arrival{0x8a020212,{58.6391,-89.9231,Hub.Origin.Z}};
  const auto HubPoint=[](FVector2D At){return (At-Map(0x8a02,0,0))*240.;};
  for(const auto& Q:Catalog())if(Q.HubCell)
  {
   const auto Warden=Walk(Q.Name,Arrival,Q.HubCell,HubPoint(Q.Meeting),false);
   ++Wardens;
   FRun Run;Run.Access.Add(Q.Access);
   while(HubExit(Run,Q.Access,Q.Meeting,275))
   {
    const auto& Portal=Run.Plan.Last();
    Walk(Portal.Name,Warden,Run.PortalCell,HubPoint(Portal.Coordinates),false);
    if(!TestFalse(TEXT("Do not revisit an exit"),Run.Avoid.Contains(Portal.Coordinates.ToString())))return false;
    Run.Avoid.Add(Portal.Coordinates.ToString());
    ++Exits;
   }
  }
  TestEqual(TEXT("All Facility Hub Wardens"),Wardens,22);
  TestEqual(TEXT("Unlocked quest exits"),Exits,23);
  // Resolve the actual acquisition quest for each proof, then visit the
  // keys, switches, intermediate drops and reward in plugin order.
  for(int Index=0;Index<Catalog().Num();++Index)
  {
   const auto& Q=Catalog()[Index];if(!Q.HubCell)continue;
   for(int Offer=0;Offer<Q.Offers.Num();++Offer)
   {
    ++Offers;
    auto Choice=AcquisitionChoice(Index,Offer);
    const int Stage=Catalog()[Choice.Index].Preparation(Choice.Offer);
    if(Stage!=INDEX_NONE)Choice={Stage,0};
    const auto& Objective=Catalog()[Choice.Index];
    const auto* Final=Objective.Offers.IsValidIndex(Choice.Offer)?CollectionSite(Objective.Offers[Choice.Offer].WCID):nullptr;
    FSequence Seq;Seq.Plan(Choice.Index,Choice.Offer,{},Arrival.Cell);
    TestTrue(*Objective.Name,Seq.Error.IsEmpty());
    FStop Start{};
    auto Site=[&](const FCollectionSite* Place)
    {
     if(!Place||!Place->Portal)return;
     if(!Place->Contains(Start.Cell))Start={Place->EntryCell,Place->Arrival};
     const auto Label=FString::Printf(TEXT("%s, item %u"),*Q.Name,Place->Item);
     Start=Walk(Label,Start,Place->Cell,FVector2D(Place->Point),true);
     TestTrue(*Label,FVector::Distance(Start.Point,Place->Point)<3.);
    };
    for(const auto& Task:Seq.Steps)
    {
     if(Task.Kind==ETask::Collect)Site(CollectionSite(Task.Output,Task.Camp));
     if(const auto* Control=Task.Mechanism)
     {
      if(!TestNotNull(*Q.Name,Final))return false;
      if(!Start.Cell)Start={Final->EntryCell,Final->Arrival};
      Start=Walk(Control->Name,Start,Control->Cell,Control->Point,true);
      TestTrue(Control->Name,FVector::Distance(Start.Point,FVector(Control->Point,Control->Floor))<2.5);
     }
    }
    Site(Final);
   }
  }
  TestEqual(TEXT("All Warden reward choices"),Offers,39);
  TestTrue(TEXT("Dungeon collection and mechanism legs"),Legs>=40);
  TestTrue(TEXT("Includes shaft drops and surveyed jumps"),Jumps>0);
  AddInfo(FString::Printf(TEXT("Facility Hub at %d Hz, run skill %d: %d Wardens, %d exits, %d dungeon legs, %d jumps"),Hz,Skill,Wardens,Exits,Legs,Jumps));
  Session->State=EACESessionState::Disconnected;
  return !HasAnyErrors();
 }
 // Drive one gallery point at a time, using the same arrival radii as Auto Quest.
 // Stop before an intentional jump, or at the item for a continuous walk.
 auto WalkGallery=[&](const FACEPosition& Pose,uint32 Goal,FVector2D Target,bool ToShaft)
 {
  TArray<FVector> Path;
  if(!TestTrue(TEXT("Dungeon objective reachable"),
    ACEDungeonPath::Find(Dat,Pose.CellId,Pose.Location,Goal,Target,Path,true)&&!Path.IsEmpty()))return;
  int Last=0;
  while(Last+1<Path.Num()&&!ACEDungeonPath::JumpEdge(Pose.CellId,Path[Last],Path[Last+1]))++Last;
  if(ToShaft)
  {
   if(!TestTrue(TEXT("Walk down to the shaft before jumping"),
     Last+1<Path.Num()&&FMath::Abs(Path[Last].Z+30)<.05&&FMath::Abs(Path[Last+1].Z+36)<.05))return;
  }
  else if(!TestTrue(TEXT("No jumps off the ramp toward the bow"),
    Last==Path.Num()-1&&FVector2D::Distance(FVector2D(Path.Last()),Target)<.5))return;
  for(int Hz:{30,60,144})for(int Skill:{100,593})
  {
   C->SetRunSkill(Skill);
   auto S=BeginWalk(Pose);
   auto Profile=MakeShared<FJsonObject>();Profile->SetBoolField(TEXT("buffing"),false);
   Plugin->Profile=Profile;FACEPluginVM VM;
   if(!TestTrue(TEXT("Load UCM for ramp descent"),VM.Load(Source,Error)))return;
   ACEAutoQuest::FRun Run;Run.NetworkCell=Pose.CellId;Run.Gallery=Path;
   bool Arrived=false,Airborne=false;
   for(int Frame=0;Frame<20*Hz;++Frame)
   {
    const auto Current=PC->PredictedPose;
    while(Run.Revision<Last&&FVector::Dist(Current.Location,Run.Gallery[0])<.8)
    {Run.Gallery.RemoveAt(0);++Run.Revision;Run.Walk.Reset();}
    if(Run.Revision==Last&&FVector::Dist(Current.Location,Run.Gallery[0])<(ToShaft?ACEDungeonPath::ApproachRadius(Run.Gallery):.8))
    {
     Arrived=ToShaft||(uint32(Current.CellId)==Goal&&FVector2D::Distance(FVector2D(Current.Location),Target)<1.5);
     break;
    }
    if(!Run.Walk)
    {
     Run.Walk=ACEAutoQuest::Map(uint32(Pose.CellId)>>16,Run.Gallery[0].X,Run.Gallery[0].Y);
     ACEAutoQuest::Configure({},Run,*Profile,Current.Location.Z,false);
    }
    if(!Drive(VM,S,Frame,Hz))break;
    Airborne|=PC->bJumpAirborne;
   }
   const auto& End=PC->PredictedPose;
   AddInfo(FString::Printf(TEXT("Ramp %08X from %s at %d Hz skill %d, ended in %08X at %s toward %s grounded=%d"),
    Pose.CellId,*Pose.Location.ToString(),Hz,Skill,End.CellId,*End.Location.ToString(),*Run.Gallery[0].ToString(),!Airborne));
   TestTrue(TEXT("UCM reaches the landing on foot"),Arrived&&!Airborne);
  }
 };
 for(uint32 Id:{0x013b0218u,0x013b0217u,0x013b0220u,0x013b0223u,0x013b01ecu})
  if(!LoadRoom(Id))return false;
 for(const FVector& Start:{FVector(28.946528,-37.759921,-28.494090),FVector(30,-37.785,-27.687),FVector(36.5,-40,-23.995)})
 {
  FACEPosition Pose;Pose.CellId=Start.X>35?0x013b0223:0x013b0218;Pose.Location=Start;
  Pose.RotationW=.999936f;Pose.RotationXYZ.Z=.011294;
  WalkGallery(Pose,0x013b0173,{80.2854,-19.9364},true);
 }
 // Hunter's Leap. The final approach climbs one ramp, turns, then descends
 // another. Include the reported south-facing stop and a mid-combat restart.
 // Several room tiles have separate connector cells at the same origin.
 // Include them so the ledge check sees the floor through every doorway.
 FACEDatLandblockInfo Leap;
 if(!Dat->LoadLandblockInfo(0x01c60000,Leap))return false;
 for(uint32 Index=0;Index<Leap.NumCells;++Index)
 {
  const uint32 Id=0x01c60100+Index;
  FACEDatEnvCell Cell;
  if(!Dat->LoadEnvCell(Id,Cell))return false;
  const auto& P=Cell.Origin;
  if(P.X>=10&&P.X<=30&&P.Y>=-50&&P.Y<=-30&&P.Z<=0&&!LoadRoom(Id))return false;
 }
 FACEPosition Bow;Bow.CellId=0x01c60104;
 Bow.Location={9.999849,-42.204442,-3.680874};Bow.RotationW=.000040f;Bow.RotationXYZ.Z=-1.;
 const auto ToBow=[&](){WalkGallery(Bow,0x01c60111,{21.9895,-53.2311},false);};
 ToBow();
 Bow.Location={9.948,-41.577,-3.654};ToBow();
 Bow.CellId=0x01c6018e;Bow.Location={18.850,-39.826,.005};Bow.SetAceFacingFromUnrealDir2D(FVector(1,0,0));ToBow();
 Bow.CellId=0x01c60116;Bow.Location={29.898,-53.491,-5.994};Bow.SetAceFacingFromUnrealDir2D(FVector(0,1,0));ToBow();
 Session->State=EACESessionState::Disconnected;
 return !HasAnyErrors();
}
#endif

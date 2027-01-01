#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "ProceduralMeshComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "Chaos/TriangleMeshImplicitObject.h"
#include "Interfaces/Interface_CollisionDataProvider.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEVisualMeshCollisionTest, "ACE.Rendering.VisualMeshCollision",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FACEVisualMeshCollisionTest::RunTest(const FString&)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>();
    const TArray<FVector> V={FVector(0,0,0),FVector(100,0,0),FVector(0,100,0)};
    const TArray<int32> I={0,1,2};
    auto Section=[&](int32 Index,bool Collide) { Mesh->CreateMeshSection(Index,V,I,{}, {}, {}, {},Collide); };
    // BodySetupGuid covers simple geometry in 5.9. Exercise the provider key
    // and actual cooked triangle mesh for complex section edits.
    auto MeshId=[&]() { FString Id; Mesh->GetMeshId(Id); return Id; };
    auto& Cooked=Mesh->GetBodySetup()->TriMeshGeometries;
    const FString Empty=MeshId();
    for(int S=0;S<64;++S) Section(S,false);
    TestEqual(TEXT("Visual clothing/LOD sections do not recook a physics body"),MeshId(),Empty);
    Mesh->ClearMeshSection(8); Mesh->ClearAllMeshSections();
    TestEqual(TEXT("Clearing visual sections does not rebuild physics"),MeshId(),Empty);
    Section(0,true);
    const FString Solid=MeshId();
    if(!TestEqual(TEXT("The physical triangle was cooked"),Cooked.Num(),1))return false;
    const auto Original=Cooked[0];
    TestTrue(TEXT("Adding physical geometry rebuilds collision"),Solid!=Empty);
    Section(1,false); Mesh->ClearMeshSection(1);
    TestEqual(TEXT("A visual addition preserves existing physical geometry"),MeshId(),Solid);
    TestTrue(TEXT("Visual edits keep the cooked triangle mesh"),Cooked.Num()==1 && Cooked[0]==Original);
    FTriMeshCollisionData Data; Mesh->GetPhysicsTriMeshData(&Data,false);
    TestEqual(TEXT("Visual changes retain the physical triangle"),Data.Indices.Num(),1);
    Section(0,false);
    TestTrue(TEXT("Replacing a solid section removes its cooked collision"),Cooked.IsEmpty());
    TestEqual(TEXT("Only visual geometry remains"),MeshId(),Empty);
    TestFalse(TEXT("Replaced geometry no longer collides"),Mesh->ContainsPhysicsTriMeshData(false));
    Section(0,true);
    TestEqual(TEXT("Identical physical content has a stable key"),MeshId(),Solid);
    TArray<FVector> Slope=V;
    Slope[2].Z=50;
    Mesh->CreateMeshSection(0,Slope,I,{}, {}, {}, {},true);
    TestTrue(TEXT("Raising a ramp vertex changes the physics key"),MeshId()!=Solid);
    TestTrue(TEXT("The new collision includes the ramp rise"),Cooked.Num()==1 && Cooked[0]->BoundingBox().Max().Z==50);
    Mesh->ClearMeshSection(0);
    TestTrue(TEXT("Clearing a solid section removes its physics"),Cooked.IsEmpty());
    Section(0,true);
    TestFalse(TEXT("Recreated solid section has physics"),Cooked.IsEmpty());
    Mesh->ClearAllMeshSections();
    TestTrue(TEXT("Clearing all sections removes the cooked collision"),Cooked.IsEmpty());
    TestFalse(TEXT("No stale collision remains after clearing"),Mesh->ContainsPhysicsTriMeshData(false));
    {
        UProceduralMeshComponent::FScopedSectionUpdate Outer(*Mesh);
        Section(0, true);
        {
            UProceduralMeshComponent::FScopedSectionUpdate Inner(*Mesh);
            Section(1, true);
            Section(2, false);
            Mesh->SetMeshSectionCollisionEnabled(0, false);
            Mesh->SetMeshSectionCollisionEnabled(2, true);
        }
        TestTrue(TEXT("Nested edits do not cook intermediate bodies"), Cooked.IsEmpty());
    }
    if(!TestEqual(TEXT("Completing a section batch cooks the finished body"),Cooked.Num(),1))return false;
    const auto AfterBatch=Cooked[0];
    FTriMeshCollisionData Final;
    Mesh->GetPhysicsTriMeshData(&Final, false);
    TestEqual(TEXT("Only the two enabled sections collide"), Final.Indices.Num(), 2);
    if (TestEqual(TEXT("Each physical triangle retains its material"), Final.MaterialIndices.Num(), 2))
    {
        TestEqual(TEXT("First selected section"), int32(Final.MaterialIndices[0]), 1);
        TestEqual(TEXT("Second selected section"), int32(Final.MaterialIndices[1]), 2);
    }
    Mesh->SetMeshSectionCollisionEnabled(1, true);
    TestTrue(TEXT("Reapplying the same flags reuses the body"),Cooked.Num()==1 && Cooked[0]==AfterBatch);
    TestTrue(TEXT("Batch publishes final mesh bounds"), Mesh->CalcBounds(FTransform::Identity).BoxExtent.X >= 50.);
    Mesh->CreateCollisionSection(1, V, I, {});
    Mesh->SetMeshSectionVisible(1, true);
    TestFalse(TEXT("Physics BSP has no drawable surface"), Mesh->IsMeshSectionVisible(1));
    TestTrue(TEXT("Physics BSP remains available for traces"), Mesh->GetProcMeshSection(1)->bEnableCollision);
    Section(1, false);
    TestTrue(TEXT("Reusing the index for drawable geometry restores visibility"), Mesh->IsMeshSectionVisible(1));
    return true;
}
#endif

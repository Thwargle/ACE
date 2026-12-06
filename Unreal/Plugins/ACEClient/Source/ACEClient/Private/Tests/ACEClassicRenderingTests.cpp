#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "RenderingThread.h"
#include "TextureResource.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "HAL/IConsoleManager.h"
#include "ACEDatSubsystem.h"
#include "ACERuntimeOptions.h"
#include "ACETestDatDirectory.h"
#include "Dat/ACEDatTextureResolver.h"
#include "Personal/PersonalFarTerrain.h"
#include "Sky/ACELegionsEnvironment.h"
#include "Sky/ACELegionsSky.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FACEClassicRenderingTest, "ACE.Rendering.ClassicToggle",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FACEClassicRenderingTest::RunTest(const FString&)
{
    const FString PreviousIni = GGameUserSettingsIni;
    GGameUserSettingsIni = FPaths::ProjectSavedDir() / TEXT("Automation/ClassicRenderingPreferences.ini");
    FConfigFile Settings;
    GConfig->SetFile(GGameUserSettingsIni, &Settings);
    ON_SCOPE_EXIT { GGameUserSettingsIni = PreviousIni; ACERuntimeOptions::Apply(); };
    ACERuntimeOptions::Set(TEXT("LandscapeRadius"), 14);
    ACERuntimeOptions::Set(TEXT("ScreenBrightness"), 1.3f);
    ACERuntimeOptions::Set(TEXT("DynamicLightingQuality"), 0);
    ACERuntimeOptions::Set(TEXT("PersonalFarTerrain"), 1);
    ACERuntimeOptions::Set(TEXT("LegionsSky"), 1);
    bool HasArtwork = false;
    ACELegionsSky::HasCache(nullptr, &HasArtwork);
    ACERuntimeOptions::Set(TEXT("LegionsGround"), HasArtwork);
    ACERuntimeOptions::Set(TEXT("LegionsGrass"), 0);
    ACERuntimeOptions::Set(TEXT("LegionsTrees"), HasArtwork);
    ACERuntimeOptions::Set(TEXT("LegionsGroundCover"), HasArtwork);
    ACERuntimeOptions::Set(TEXT("ClassicRendering"), 0);
    ACERuntimeOptions::Apply();
    const auto OriginalArt = ACELegionsSky::ActiveEnvironment();
    if (HasArtwork) TestTrue(TEXT("Fixture starts with imported trees and ground"),
        (OriginalArt->Enabled & ACELegionsSky::Trees) && (OriginalArt->Enabled & ACELegionsSky::Ground));
    auto* Brightness = IConsoleManager::Get().FindConsoleVariable(TEXT("ace.Display.Brightness"));
    if (!TestNotNull(TEXT("Display extension is loaded"), Brightness)) return false;

    TStrongObjectPtr<UGameInstance> Game(NewObject<UGameInstance>());
    TStrongObjectPtr<UACEDatSubsystem> Dat(NewObject<UACEDatSubsystem>(Game.Get()));
    if (!TestTrue(TEXT("Retail portal and highres archives open"), Dat->LoadDatDirectory(ACETestDatDirectory()))) return false;
    auto* Resolver = Dat->GetTextureResolver();
    FACEDatDecodedSurface Original, Retail;
    constexpr uint32 Id = 0x0800000D;
    if (!TestTrue(TEXT("Fixture has both retail DAT image sources"), Resolver->ResolveSurface(Id, Original) &&
        Original.bHasClassicAlternative && Resolver->ResolveSurfaceWithAppearance(Id, INDEX_NONE, nullptr, Retail, 0, true))) return false;
    TStrongObjectPtr<UTexture2D> Texture(Resolver->GetOrCreateUTexture(Id, Dat.Get()));
    if (!TestNotNull(TEXT("World texture exists before switching"), Texture.Get())) return false;
    FlushRenderingCommands();
    const int32 OriginalGpuWidth = Texture->GetResource()->GetSizeX();
    const auto OriginalFilter = Texture->Filter;

    ACERuntimeOptions::ToggleClassicRendering();
    FlushRenderingCommands();
    const auto ClassicArt = ACELegionsSky::ActiveEnvironment();
    TestTrue(TEXT("Terrain workers see the classic profile"), ClassicArt->bClassicRendering);
    TestEqual(TEXT("Only AC1 artwork is active"), int32(ClassicArt->Enabled), 0);
    TestTrue(TEXT("Classic grass cards are absent"), ClassicArt->GrassCards.Mips.IsEmpty());
    TestNotEqual(TEXT("Original and classic terrain bakes have separate cache keys"),
        OriginalArt->TerrainCacheKey(1), ClassicArt->TerrainCacheKey(1));
    TestFalse(TEXT("Extended scenery is disabled"), PersonalFarTerrain::IsOn());
    TestFalse(TEXT("AC2 sky is disabled"), ACERuntimeOptions::LegionsSky());
    TestEqual(TEXT("Retail terrain radius is eight blocks"), ACERuntimeOptions::LandscapeDrawRadius(), 8);
    TestEqual(TEXT("Classic lighting activates authored lighting without extra fixtures"), ACERuntimeOptions::DynamicLightingQuality(), 1);
    TestEqual(TEXT("Classic brightness is neutral"), Brightness->GetFloat(), 1.f);
    TestEqual(TEXT("Resident world texture switches to the second DAT source"), Texture->GetSizeX(), Retail.Width);
    TestEqual(TEXT("First uploaded mip matches retail detail level two"),
        int32(Texture->GetResource()->GetSizeX()), FMath::Max(1, Retail.Width / 2));
    TestEqual(TEXT("Bilinear world sampler"), Texture->Filter.GetValue(), TF_Bilinear);
    TStrongObjectPtr<UTexture2D> NewTexture(Resolver->GetOrCreateUTexture(Id, Dat.Get(), true));
    if (!TestNotNull(TEXT("Texture streamed in while classic is active"), NewTexture.Get())) return false;
    TestEqual(TEXT("New texture starts with the classic DAT source"), NewTexture->GetSizeX(), Retail.Width);
    ACERuntimeOptions::Apply();
    TestEqual(TEXT("Applying options in classic mode retains the saved radius"), ACERuntimeOptions::Get(TEXT("LandscapeRadius")), 14.f);

    ACERuntimeOptions::ToggleClassicRendering();
    FlushRenderingCommands();
    TestTrue(TEXT("Original texture object is still bound"), Resolver->GetOrCreateUTexture(Id, Dat.Get()) == Texture.Get());
    TestEqual(TEXT("Texture first streamed in classic can restore its enhanced source"), NewTexture->GetSizeX(), Original.Width);
    TestEqual(TEXT("Original texture source restored"), Texture->GetSizeX(), Original.Width);
    TestEqual(TEXT("Original GPU resolution restored"), int32(Texture->GetResource()->GetSizeX()), OriginalGpuWidth);
    TestEqual(TEXT("Original filtering restored"), Texture->Filter.GetValue(), OriginalFilter.GetValue());
    TestEqual(TEXT("Original terrain cache restored"), ACELegionsSky::ActiveEnvironment()->TerrainCacheKey(1), OriginalArt->TerrainCacheKey(1));
    TestEqual(TEXT("Individual imported artwork choices restored"), ACELegionsSky::ActiveEnvironment()->Enabled, OriginalArt->Enabled);
    TestEqual(TEXT("Grass cards restored"), ACELegionsSky::ActiveEnvironment()->GrassCards.Width, OriginalArt->GrassCards.Width);
    TestTrue(TEXT("Original far scenery preference restored"), PersonalFarTerrain::IsOn());
    TestTrue(TEXT("Original sky preference restored"), ACERuntimeOptions::LegionsSky());
    TestEqual(TEXT("Original radius restored"), ACERuntimeOptions::LandscapeDrawRadius(), 14);
    TestEqual(TEXT("Saved lighting quality restored"), ACERuntimeOptions::DynamicLightingQuality(), 0);
    TestEqual(TEXT("Original brightness restored"), Brightness->GetFloat(), 1.3f);
    AddInfo(FString::Printf(TEXT("DAT surface %08X, GPU widths %d -> %d -> %d"),
        Id, OriginalGpuWidth, Retail.Width / 2, Texture->GetResource()->GetSizeX()));
    return true;
}
#endif

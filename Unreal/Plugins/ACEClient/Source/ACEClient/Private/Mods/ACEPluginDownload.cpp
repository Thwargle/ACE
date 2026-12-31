#include "Mods/ACEPluginCatalog.h"
#include "Mods/ACEPluginSubsystem.h"
#include "ACEUpdateSubsystem.h"
#include "Engine/GameInstance.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

namespace ACEPluginCatalog
{
void Fetch(FHttpRequestPtr& Request,const FString& URL,int32 Limit,TFunction<void(const TArray<uint8>*)> Complete)
{
    const auto Bytes=MakeShared<TArray<uint8>,ESPMode::ThreadSafe>();
    const auto Overflow=MakeShared<TAtomic<bool>,ESPMode::ThreadSafe>(false);
    const auto R=FHttpModule::Get().CreateRequest();Request=R;
    R->SetURL(URL);R->SetVerb(TEXT("GET"));R->SetTimeout(45);
    R->SetDelegateThreadPolicy(EHttpRequestDelegateThreadPolicy::CompleteOnGameThread);
    R->SetResponseBodyReceiveStreamDelegateV2(FHttpRequestStreamDelegateV2::CreateLambda([Bytes,Overflow,Limit](void* Data,int64& N)
    {
        if(N<0||N>Limit-Bytes->Num()){Overflow->Store(true);N=0;return;}
        if(N)Bytes->Append(static_cast<const uint8*>(Data),int32(N));
    }));
    R->OnProcessRequestComplete().BindLambda([Bytes,Overflow,URL,Done=MoveTemp(Complete)](FHttpRequestPtr,FHttpResponsePtr Response,bool OK) mutable
    {
        if(!Done)return;
        auto Finish=MoveTemp(Done);
        const FString Final=Response?Response->GetEffectiveURL():FString();
        const bool Allowed=Final==URL||(URL!=IndexURL&&Final.StartsWith(TEXT("https://release-assets.githubusercontent.com/")));
        Finish(OK&&Response&&Response->GetResponseCode()==200&&!Overflow->Load()&&Allowed?&*Bytes:nullptr);
    });
    if(!R->ProcessRequest()&&Request==R)R->OnProcessRequestComplete().ExecuteIfBound(R,nullptr,false);
}

// v189 shipped Auto Quest as a manifest pointing at code inside the client.
// Only migrate that exact official receipt. A fresh install can have it too.
static bool HasLegacyQuestPanel(const FString& Root)
{
    FString Digest;
    const FString Active=ActiveDirectory(Root,TEXT("autoquest"),&Digest);
    return !Active.IsEmpty()&&Digest.Equals(TEXT("62d260a93ba61a36bc01d9ae7e581f45e646ab4b5c4e2a754b9f1b505a1ebae5"),ESearchCase::IgnoreCase)
        &&IFileManager::Get().FileExists(*(Active/TEXT("official.txt")));
}

TSharedPtr<FLegacyRestore> FLegacyRestore::Prepare(UACEPluginSubsystem& Host)
{
    const FString Root=Host.UserDirectory(),Dir=Root/TEXT("Catalog/Legacy"),Marker=Dir/TEXT("origin.txt");
    auto& FS=IFileManager::Get();
    FString Origin;
    if(!FFileHelper::LoadFileToString(Origin,*Marker))
    {
        const bool Existing=FS.FileExists(*(Root/TEXT("settings.json")))||FS.DirectoryExists(*(Root/TEXT("Profiles")))||
            FS.FileExists(*(Root/TEXT("ucm-log.json")))||FS.FileExists(*(FPaths::GetPath(Root)/TEXT("Login/LastLogin.dat")))||
            FS.FileExists(*(FPaths::ProjectDir()/TEXT("legacy-client-install.txt")));
        FS.MakeDirectory(*Dir,true);
        FFileHelper::SaveStringToFile(Existing?TEXT("upgrade"):TEXT("fresh"),*Marker,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&FS,FILEWRITE_NoReplaceExisting);
        if(!FFileHelper::LoadFileToString(Origin,*Marker))return nullptr;
    }
    const bool UpgradeQuest=HasLegacyQuestPanel(Root);
    if(Origin!=TEXT("upgrade")&&!UpgradeQuest)return nullptr;
    FString XML,Error;
    const auto Plugin=IPluginManager::Get().FindPlugin(TEXT("ACEClient"));
    auto Restore=MakeShared<FLegacyRestore>();
    if(!Plugin)return nullptr;
    if(Origin==TEXT("upgrade")&&FFileHelper::LoadFileToString(XML,*(Plugin->GetBaseDir()/TEXT("ClientMods/legacy-plugins.xml")))&&Parse(XML,Restore->Pending,Error))
        Restore->Pending.RemoveAll([&](const FEntry& E){return !IsOfficial(E)||FS.FileExists(*(Dir/E.Id));});
    TArray<FEntry> Upgrades;
    if(UpgradeQuest&&FFileHelper::LoadFileToString(XML,*(Plugin->GetBaseDir()/TEXT("ClientMods/plugin-upgrades.xml")))&&Parse(XML,Upgrades,Error))
        for(const auto& E:Upgrades)
            if(E.Id==TEXT("autoquest")&&IsOfficial(E))Restore->Pending.Add(E);
    if(Restore->Pending.IsEmpty())return nullptr;
    return Restore;
}

FLegacyRestore::~FLegacyRestore(){if(Request)Request->CancelRequest();}

void FLegacyRestore::Tick(UACEPluginSubsystem& Host)
{
    if(Request||Pending.IsEmpty()||FPlatformTime::Seconds()<RetryAt||
       !Host.GetGameInstance()->GetSubsystem<UACEUpdateSubsystem>()->CanUseLobby())return;
    const FEntry E=Pending.Pop();
    const bool Upgrade=E.Id==TEXT("autoquest");
    const FString Stamp=Upgrade?FString():Host.UserDirectory()/TEXT("Catalog/Legacy")/E.Id;
    if(Upgrade?!HasLegacyQuestPanel(Host.UserDirectory()):IFileManager::Get().FileExists(*Stamp))return;
    if(Host.Plugins.ContainsByPredicate([&](const auto& P){return P->Id==E.Id;}))
    {
        if(!Upgrade)FFileHelper::SaveStringToFile(TEXT("installed"),*Stamp);
        return;
    }
    const TWeakPtr<FLegacyRestore> Weak=AsShared();
    const TWeakObjectPtr<UACEPluginSubsystem> Owner=&Host;
    Fetch(Request,E.Download,E.Bytes,[Weak,Owner,E,Stamp,Upgrade](const TArray<uint8>* Bytes)
    {
        const auto Self=Weak.Pin();if(!Self||!Owner.IsValid())return;
        Self->Request.Reset();
        // A manual upgrade or removal may have won the race while downloading.
        if(Upgrade?!HasLegacyQuestPanel(Owner->UserDirectory()):IFileManager::Get().FileExists(*Stamp))return;
        FString Error;
        if(Bytes&&Install(*Owner.Get(),E,*Bytes,Error,false,!Upgrade))
        {
            if(!Upgrade)FFileHelper::SaveStringToFile(TEXT("installed"),*Stamp);
        }
        else
        {
            Self->Pending.Insert(E,0);
            Self->RetryAt=FPlatformTime::Seconds()+30;
        }
    });
}
}

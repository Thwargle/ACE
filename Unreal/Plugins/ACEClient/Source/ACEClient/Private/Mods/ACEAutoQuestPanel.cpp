#include "Mods/ACEAutoQuest.h"
#include "Mods/ACEPluginStyle.h"
#include "Mods/ACEWaypoint.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SEditableTextBox.h"

namespace
{
class SAutoQuestPanel : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SAutoQuestPanel){} SLATE_ARGUMENT(UACEPluginSubsystem*,Host) SLATE_END_ARGS()
    void Construct(const FArguments& Args)
    {
        Host=Args._Host;
        Style=FACEPluginStyle::Use(Host.Get(),TEXT("autoquest"));
        Host->RefreshAutoQuestTimers();
        State=Host->AutoQuest;
        LoadFetishes(true);
        const FLinearColor QuestGold(1.f,.76f,.25f),QuestMuted(.85f,.81f,.72f);
        ChildSlot[SNew(SBorder).BorderImage(&Style->Background).Padding(12)[SNew(SVerticalBox)
            +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,8)[SNew(SHorizontalBox)
                +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
                    [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Bold",17)).ColorAndOpacity(QuestGold).Text(FText::FromString(TEXT("Auto Quest")))]
                +SHorizontalBox::Slot().AutoWidth()
                    [SNew(SACEPluginButton).ButtonStyle(&Style->Button).Text(FText::FromString(TEXT("Refresh timers")))
                    .IsEnabled_Lambda([this]{return Host.IsValid()&&!State->Running&&FPlatformTime::Seconds()-State->Requested>=10.;})
                    .OnClicked_Lambda([this]{if(Host.IsValid())Host->RefreshAutoQuestTimers();return FReply::Handled();})]]
            +SVerticalBox::Slot().AutoHeight()[SAssignNew(Picker,SACEPluginComboButton).ComboButtonStyle(&Style->Combo)
                .Tag(TEXT("AutoQuest.Picker")).IsEnabled_Lambda([this]{return !State->Running;})
                .OnGetMenuContent(this,&SAutoQuestPanel::Menu).ButtonContent()
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",15))
                .AutoWrapText(true).Text_Lambda([this]{return FText::FromString(Series()?Series()->Name:Selected()?Selected()->DisplayName():TEXT("Choose a quest..."));})]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,3)[SAssignNew(OfferPicker,SACEPluginComboButton)
                .Tag(TEXT("AutoQuest.TurnIn")).ComboButtonStyle(&Style->Combo)
                .Visibility_Lambda([this]{return Selected()&&Selected()->Offers.Num()>1?EVisibility::Visible:EVisibility::Collapsed;})
                .IsEnabled_Lambda([this]{return !State->Running;})
                .OnGetMenuContent(this,&SAutoQuestPanel::Offers).ButtonContent()
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",13)).AutoWrapText(true)
                    .Text_Lambda([this]{return OfferText(State->SelectedOffer);})]]
            +SVerticalBox::Slot().FillHeight(1).Padding(0,8)[SNew(SScrollBox)
                +SScrollBox::Slot()[FetishPicker()]
                +SScrollBox::Slot()[SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",13))
                    .AutoWrapText(true).ColorAndOpacity(QuestMuted).Text_Lambda([this]
                    {
                        const auto* Q=Selected();
                        if(const auto* Group=Series())
                        {
                            FString Text=State->Progress(*Group);
                            if(!State->Running&&State->NextStep(*Group)!=INDEX_NONE)
                                Text+=TEXT("\n")+(Group->Description.IsEmpty()?FString(TEXT("Runs in order. Skips credited quests and checks requirements before each start.")):Group->Description);
                            return FText::FromString(Text);
                        }
                        if(!Q)return FText::FromString(TEXT("Search by quest, monster or contact. UCM runs the route and stops after a confirmed reward."));
                        if(Q->PalenqualWeapon())return FText::FromString(TEXT("Uses an unfinished weapon from your packs or hunts Hea Temenua for the base. Collects missing rubble, trades with Aun Ngationa and permanently attaches the three fetishes."));
                        if(!Q->Gates.IsEmpty())return FText::FromString(TEXT("Level 40+. Find the crest, get Yalik's key and solve the tower. Bring pack space, enough Jump for broken stairs and a Facility Hub Portal Gem. This trades both journals and spends all three tassels on Ufet's rewards."));
                        FString Steps;
                        if(Q->Offers.IsEmpty())Steps=FString::Printf(TEXT("Speak to %s, get %d kills and return for the reward."),*Q->Contact,Q->Required);
                        else if(!Q->Offers.IsValidIndex(State->SelectedOffer))Steps=TEXT("Choose the item to turn in before starting.");
                        else
                        {
                            const auto& Choice=Q->Offers[State->SelectedOffer];
                            if(const int32 Stage=Q->Preparation(State->SelectedOffer);Stage!=INDEX_NONE)
                            {
                                const auto& Source=ACEAutoQuest::Catalog()[Stage];
                                Steps=Source.KillReward?TEXT("If missing, complete ")+Source.DisplayName()+TEXT(" for ")+Source.Contact+TEXT(". "):
                                    TEXT("If missing, trade one ")+Source.Offers[0].Item+TEXT(" to ")+Source.Contact+TEXT(". ");
                            }
                            if(Q->TrophyHunt())Steps=TEXT("Hunt ")+Q->Targets[0].Name+TEXT(" and loot the trophy. ");
                            const ACEAutoQuest::FCollectionSite* Next=nullptr;
                            if(const auto* Site=ACEAutoQuest::CollectionLeg(ACEAutoQuest::CollectionSite(Choice.WCID),0,Next))
                                Steps=Site->Portal?FString::Printf(TEXT("If missing, collect it via %s and use a %s to return. "),
                                    Site->Entrance,Q->NPC==9056?TEXT("Lyceum Recall Gem"):TEXT("Facility Hub Portal Gem")):
                                    FString::Printf(TEXT("If missing, collect it at %s. "),Site->Entrance);
                            if((Choice.WCID>=11739&&Choice.WCID<=11762)||(Choice.WCID>=11765&&Choice.WCID<=11788))
                                Steps=TEXT("Collect materials at the clan camp, assemble the design and return by Facility Hub Portal Gem. ");
                            Steps+=Q->HubCell?TEXT("Show ")+Choice.Item+TEXT(" at the Facility Hub. You keep the item."):
                                TEXT("Trade one ")+Choice.Item+TEXT(" for ")+Choice.Label+TEXT(".");
                        }
                        if(Q->NPC==5121&&Q->Offers.Num()==1&&Q->Offers[0].WCID==5126)
                            Steps=TEXT("Deliver the letter for the key, open the Water Temple chest and return the bottle to Shin Ro. Bring a Facility Hub Portal Gem.");
                        else if(Q->GatherAll)Steps=Q->NPC==28094?
                            TEXT("Get the fortress blueprints. Recover ten reward reports through the Halls. Return them to Ydnew. Bring pack space and a Facility Hub Portal Gem."):Q->NPC==5195?
                            TEXT("Recover all eight items in Braid Mansion Ruin, including two chest items. Return the Yaoji last. Bring a Facility Hub Portal Gem."):Q->NPC==30479?
                            TEXT("Collect all three seed bags and the Robber Baron Head in the Drudge Hideout. Return the head last. Bring a Facility Hub Portal Gem."):
                            TEXT("Recover four tools and the Head of Fazenda Terror in the caves. Return the head last for the decoration. Bring a Facility Hub Portal Gem.");
                        else if(Q->Research())Steps=TEXT("Help Candrus, Kousu and Jawaq. Trade the three letters for manifestos and have Jondor copy each book. Bring room for the books.");
                        else if(Q->PetShop())Steps=TEXT("Deliver Larinne's four letters, take all replies back and trade the Baby Pet Token for ")+Q->Offers[0].Label+TEXT(". If already held, use the token directly.");
                        else if(!Q->Contacts.IsEmpty())
                        {
                            FString Visits;
                            for(const auto& Visit:Q->Contacts)
                                if(Visit.NPC!=Q->NPC&&!Visits.EndsWith(FString(Visit.Name)+TEXT(" > ")))Visits+=FString(Visit.Name)+TEXT(" > ");
                            Steps=Visits+Q->Contact+TEXT(". ")+Steps;
                        }
                        if(Q->FullSet)Steps=TEXT("Collect stones and crystals, trade for all three pieces and kindle the set. May buy a dagger. Failed crafts consume stones.");
                        else if(Q->NPC==9056)Steps=TEXT("Obtain Lyceum access, gather the requested item and return to Eaushi. May buy a dagger.");
                        if(Q->HubCell&&Q->Offers.IsValidIndex(State->SelectedOffer))
                        {
                            const uint32 Id=Q->Offers[State->SelectedOffer].WCID;
                            if(Id==2018||Id==2019)Steps+=TEXT(" May buy one Trothyr's Rest Key.");
                        }
                        if(Q->NPC==28094&&!Q->GatherAll)Steps+=TEXT(" Choose All ten rewards for the full report route.");
                        if(Q->Name==TEXT("Grave Rat"))Steps+=TEXT(" Outdoor rats spawn during daylight.");
                        const auto Route=ACEAutoQuest::AcquisitionChoice(State->Selected,State->SelectedOffer);
                        if(Route.Index!=State->Selected||Route.Offer!=State->SelectedOffer)
                        {
                            const auto& Alt=ACEAutoQuest::Catalog()[Route.Index].Offers[Route.Offer];
                            if(Q->HubCell)Steps+=TEXT(" If missing, obtain and show ")+Alt.Item+
                                FString::Printf(TEXT(" (#%u) instead. Same Warden credit."),Alt.WCID);
                            else Steps+=TEXT(" If the retired token is missing, build a ")+Alt.Item+
                                TEXT(" for the same weapon and XP. No Special Token on this route. Bring a Facility Hub Portal Gem.");
                        }
                        if(Q->ContractId&&!Q->DisplayName().StartsWith(Q->Guide))Steps+=TEXT("\nWiki guide: ")+Q->Guide;
                        return FText::FromString(Steps+TEXT("\n")+Q->Contact+TEXT("  •  ")+(Q->HubCell?FString(TEXT("Facility Hub")):ACEWaypoint::Format(Q->Meeting))
                            +FString::Printf(TEXT("  •  Level %d+"),Q->MinLevel));
                    })]
                +SScrollBox::Slot().Padding(0,8)[SNew(SBorder).BorderImage(&Style->SectionFrame).Padding(8)
                    [SNew(SACEPluginText).Tag(TEXT("AutoQuest.Status")).Font(FACEPluginStyle::NativeFont("Regular",14))
                    .AutoWrapText(true).ColorAndOpacity(QuestGold).Text_Lambda([this]
                    {
                        FString Label=State->Status;
                        if(!State->Running&&Host.IsValid()&&(Selected()||Series()))
                        {
                            const FString Block=Host->AutoQuestRestriction(State->Selected);
                            if(!Block.IsEmpty()&&Block!=Label)Label+=(Label.IsEmpty()?TEXT(""):TEXT("\n"))+Block;
                        }
                        if(Label.IsEmpty())Label=(Selected()||Series())?TEXT("Ready to start with UCM"):TEXT("No quest selected");
                        if(State->Running&&Host.IsValid())for(const auto& P:Host->Plugins)
                            if(P->Id==TEXT("ucm")&&!P->Status.IsEmpty()&&P->Status!=Label)Label+=TEXT("\n")+P->Status;
                        return FText::FromString(Label);
                    })]]
                +SScrollBox::Slot()[SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",12)).ColorAndOpacity(QuestMuted)
                    .AutoWrapText(true).Text_Lambda([this]
                    {
                        State->RefreshStones(FPlatformTime::Seconds());
                        return FText::FromString(State->StoneStatus);
                    })]
                +SScrollBox::Slot()[SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",12)).ColorAndOpacity(QuestMuted)
                    .AutoWrapText(true).Text_Lambda([this]
                    {
                        if(State->Checking(FPlatformTime::Seconds()))return FText::FromString(TEXT("Checking server quest timers..."));
                        return FText::FromString(State->Received?TEXT("Server timers loaded. NPCs verify eligibility."):
                            TEXT("Server timers unavailable. Using local rewards and NPC checks."));
                    })]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4)
                [SNew(SCheckBox).Style(&Style->Check).IsEnabled_Lambda([this]{return !State->Running;})
                .IsChecked_Lambda([this]{return State->AllowGems?ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
                .OnCheckStateChanged_Lambda([this](ECheckBoxState Value){State->AllowGems=Value==ECheckBoxState::Checked;})
                [SNew(SACEPluginText).Text(FText::FromString(TEXT("Use portal gems (may consume one)")))]]
            +SVerticalBox::Slot().AutoHeight().Padding(0,4)
                [SNew(SCheckBox).Style(&Style->Check).IsEnabled_Lambda([this]{return !State->Running;})
                .IsChecked_Lambda([this]{return State->AllowRescue?ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
                .OnCheckStateChanged_Lambda([this](ECheckBoxState Value){State->AllowRescue=Value==ECheckBoxState::Checked;})
                [SNew(SACEPluginText).Text(FText::FromString(TEXT("Try /ls if stuck with an unknown bind")))]]
            +SVerticalBox::Slot().AutoHeight()[SNew(SACEPluginButton).ButtonStyle(&Style->Button).ContentPadding(FMargin(8,5))
                .Tag(TEXT("AutoQuest.Complete")).HAlign(HAlign_Center)
                .IsEnabled_Lambda([this]{return Host.IsValid()&&(State->Running||((Selected()||Series())&&Host->AutoQuestRestriction(State->Selected).IsEmpty()));})
                .OnClicked_Lambda([this]
                {
                    if(Host.IsValid())
                    {
                        if(State->Running)Host->Stop(TEXT("autoquest"),TEXT("Quest stopped"));
                        else Host->BeginAutoQuest(State->Selected);
                    }
                    return FReply::Handled();
                })
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Bold",15))
                    .Text_Lambda([this]{return FText::FromString(State->ActionLabel());})]]
        ]];
    }
private:
    TWeakObjectPtr<UACEPluginSubsystem> Host;
    TSharedPtr<FACEAutoQuestState> State;
    TSharedPtr<FACEPluginStyle> Style;
    TSharedPtr<SComboButton> Picker,OfferPicker;
    TSharedPtr<SScrollBox> Rows,OfferRows;
    uint32 Attached=0;
    void LoadFetishes(bool Reopening=false)
    {
        const auto* Q=Selected();
        Attached=Q&&Q->PalenqualWeapon()?State->WeaponStock(Q->ProducedItem()).Attached:0;
        if(!State->Running&&(!Reopening||(State->SelectedFetishes&Attached)!=Attached))
            State->SelectedFetishes=Attached;
    }
    TSharedRef<SWidget> FetishPicker()
    {
        using namespace ACEAutoQuest;
        auto Choices=SNew(SVerticalBox).Visibility_Lambda([this]
            {return Selected()&&Selected()->PalenqualWeapon()?EVisibility::Visible:EVisibility::Collapsed;});
        Choices->AddSlot().AutoHeight().Padding(0,0,0,3)
            [SNew(SACEPluginText).ColorAndOpacity(FLinearColor(1.f,.76f,.25f)).Text_Lambda([this]
            {return FText::FromString(FString::Printf(TEXT("Tumerok fetishes   %d / 3"),FPlatformMath::CountBits(State->SelectedFetishes)));})];
        for(int32 I=0;I<Palenqual::Boons().Num();++I)
        {
            const uint32 Bit=1u<<I;
            Choices->AddSlot().AutoHeight().Padding(0,1)
                [SNew(SCheckBox).Style(&Style->Check)
                .Tag(FName(*FString::Printf(TEXT("AutoQuest.Fetish.%s"),Palenqual::Boons()[I].Name)))
                .IsEnabled_Lambda([this,Bit]{return !State->Running&&!(Attached&Bit)&&
                    ((State->SelectedFetishes&Bit)||FPlatformMath::CountBits(State->SelectedFetishes)<3);})
                .IsChecked_Lambda([this,Bit]{return (State->SelectedFetishes&Bit)?ECheckBoxState::Checked:ECheckBoxState::Unchecked;})
                .OnCheckStateChanged_Lambda([this,Bit](ECheckBoxState Value)
                {
                    if(State->Running||(Attached&Bit))return;
                    if(Value!=ECheckBoxState::Checked)State->SelectedFetishes&=~Bit;
                    else if(FPlatformMath::CountBits(State->SelectedFetishes)<3)State->SelectedFetishes|=Bit;
                    State->Status.Reset();
                })
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",13)).AutoWrapText(true)
                    .Text_Lambda([this,I,Bit]
                    {
                        const auto* Q=Selected();
                        if(!Q||!Q->PalenqualWeapon())return FText::GetEmpty();
                        const auto& B=Palenqual::Boons()[I];
                        const FString Detail=(Attached&Bit)?FString(TEXT("attached")):
                            FString::Printf(TEXT("%s %d+"),*FString(CollectionSite(B.Trade.Input)->Entrance).Replace(TEXT(" Portal"),TEXT("")),B.Level);
                        return FText::FromString(FString::Printf(TEXT("%s   •   %s   •   %s"),B.Name,B.Effect[Q->ProducedItem()-11238],*Detail));
                    })]];
        }
        return Choices;
    }
    const ACEAutoQuest::FQuest* Selected() const
    {
        const auto& All=ACEAutoQuest::Catalog();
        return All.IsValidIndex(State->Selected)?&All[State->Selected]:nullptr;
    }
    const ACEAutoQuest::FQuestSeries* Series() const {return ACEAutoQuest::SeriesFor(State->Selected);}
    FReply Select(int32 Index)
    {
        if(Host.IsValid()&&!State->Running&&Host->AutoQuestRestriction(Index,false).IsEmpty())
        {
            State->Selected=Index;
            LoadFetishes();
            State->SelectedOffer=Selected()&&Selected()->Offers.Num()>1?INDEX_NONE:0;
            State->Status.Empty();Picker->SetIsOpen(false);
        }
        return FReply::Handled();
    }
    FText OfferText(int32 Index) const
    {
        const auto* Q=Selected();
        if(!Q||!Q->Offers.IsValidIndex(Index))return FText::FromString(Q&&Q->FullSet?TEXT("Choose color and tier..."):TEXT("Choose turn-in..."));
        const auto& Choice=Q->Offers[Index];
        const FString Label=Q->HubCell?FString::Printf(TEXT("%s  (#%u)"),*Choice.Item,Choice.WCID):
            Choice.Item+TEXT("  →  ")+Choice.Label;
        return FText::FromString(Label);
    }
    void FilterOffers(const FText& Query)
    {
        if(!OfferRows)return;
        OfferRows->ClearChildren();
        TArray<FString> Terms;Query.ToString().ParseIntoArrayWS(Terms);
        const auto* Q=Selected();
        if(Q)for(int32 I=0;I<Q->Offers.Num();++I)
        {
            const FText Label=OfferText(I);
            if(Terms.ContainsByPredicate([&](const FString& Term){return !Label.ToString().Contains(Term);}))continue;
            OfferRows->AddSlot().Padding(0,2)[SNew(SACEPluginButton).ButtonStyle(&Style->Button).HAlign(HAlign_Left)
                .OnClicked_Lambda([this,I]
                {
                    if(!State->Running){State->SelectedOffer=I;State->Status.Reset();}
                    OfferPicker->SetIsOpen(false);
                    return FReply::Handled();
                })
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",13)).AutoWrapText(true).Text(Label)]];
        }
        if(!OfferRows->GetChildren()->Num())OfferRows->AddSlot()[SNew(SACEPluginText).Text(FText::FromString(TEXT("No matching turn-ins")))];
        OfferRows->ScrollToStart();
    }
    TSharedRef<SWidget> Offers()
    {
        TSharedPtr<SEditableTextBox> Search;
        auto Content=SNew(SBox).WidthOverride(390).HeightOverride(244)
            [SNew(SBorder).BorderImage(&Style->Background).Padding(6)[SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
                    [SAssignNew(Search,SACEPluginEditableTextBox).Tag(TEXT("AutoQuest.OfferSearch")).Style(&Style->Edit)
                    .HintText(FText::FromString(TEXT("Search items or rewards..."))).OnTextChanged(this,&SAutoQuestPanel::FilterOffers)]
                +SVerticalBox::Slot().FillHeight(1)[SAssignNew(OfferRows,SScrollBox)]]];
        FilterOffers(FText::GetEmpty());OfferPicker->SetMenuContentWidgetToFocus(Search);
        return Content;
    }
    void Filter(const FText& Query)
    {
        if(!Rows)return;
        Rows->ClearChildren();
        const auto& All=ACEAutoQuest::Catalog();
        TArray<FString> Terms;Query.ToString().ParseIntoArrayWS(Terms);
        const auto Groups=ACEAutoQuest::QuestSeries();
        for(int32 N=0;N<Groups.Num();++N)
        {
            const auto& Group=Groups[N];
            if(Terms.ContainsByPredicate([&](const FString& Term){return !Group.Name.Contains(Term)&&!Group.Description.Contains(Term);}))continue;
            const int32 I=ACEAutoQuest::SeriesSelection(N);
            Rows->AddSlot().Padding(0,2)[SNew(SACEPluginButton).ButtonStyle(&Style->Button).HAlign(HAlign_Left)
                .OnClicked(this,&SAutoQuestPanel::Select,I)
                .IsEnabled_Lambda([this,I]{return Host.IsValid()&&Host->AutoQuestRestriction(I,false).IsEmpty();})
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",13)).AutoWrapText(true)
                    .Text_Lambda([this,I]
                    {
                        const auto* Entry=ACEAutoQuest::SeriesFor(I);
                        if(!Entry)return FText::GetEmpty();
                        const FString Block=Host.IsValid()?Host->AutoQuestRestriction(I,false):TEXT("Unavailable");
                        FString Label=Entry->Name;
                        const auto Credit=State->SeriesProgress(*Entry);
                        if(Credit.Partial())Label+=FString::Printf(TEXT("  •  %d/%d complete"),Credit.Completed,Entry->Steps.Num());
                        if(!Block.IsEmpty())Label+=TEXT("  •  ")+Block;
                        return FText::FromString(Label);
                    })]];
        }
        TArray<int32> Order;
        for(int32 I=0;I<All.Num();++I)Order.Add(I);
        Order.Sort([&](int32 L,int32 R){return All[L].DisplayName()<All[R].DisplayName();});
        for(int32 I:Order)
        {
            const auto& Q=All[I];
            FString Search=Q.Name+TEXT(" ")+Q.DisplayName()+TEXT(" ")+Q.Guide+TEXT(" ")+Q.Contact+TEXT(" ")+Q.StartArea;
            if(Q.HubCell)Search+=TEXT(" Facility Hub Quests");
            if(Q.PalenqualWeapon())Search+=TEXT(" Tumerok fetishes Menhir Rubble Aun Ngationa Tonk Storm Siraluun Carenzi Timaru Olthoi Noble Hive");
            for(const auto& Visit:Q.Contacts)
            {
                Search+=FString(TEXT(" "))+Visit.Name;
                if(Visit.Input)Search+=TEXT(" ")+ACEAutoQuest::ComponentName(Visit.Input);
            }
            if(Q.SourceNPC)
            {
                const int32 Stage=Q.Preparation(0);
                if(All.IsValidIndex(Stage))Search+=TEXT(" ")+All[Stage].Name+TEXT(" ")+All[Stage].Contact;
            }
            for(const auto& Target:Q.Targets)Search+=TEXT(" ")+Target.Name;
            for(const auto& Choice:Q.Offers)
            {
                Search+=TEXT(" ")+Choice.Item+TEXT(" ")+Choice.Label+TEXT(" ")+LexToString(Choice.WCID);
                if(Choice.Result)Search+=TEXT(" ")+LexToString(Choice.Result);
                if(const auto* Site=ACEAutoQuest::CollectionSite(Choice.WCID))
                {
                    Search+=TEXT(" ");
                    Search+=Site->Entrance;
                }
            }
            if(Terms.ContainsByPredicate([&](const FString& Term){return !Search.Contains(Term);}))continue;
            Rows->AddSlot().Padding(0,2)[SNew(SACEPluginButton).ButtonStyle(&Style->Button).HAlign(HAlign_Left)
                .OnClicked(this,&SAutoQuestPanel::Select,I)
                .IsEnabled_Lambda([this,I]{return Host.IsValid()&&Host->AutoQuestRestriction(I,false).IsEmpty();})
                [SNew(SACEPluginText).Font(FACEPluginStyle::NativeFont("Regular",13)).AutoWrapText(true)
                    .Text_Lambda([this,I]
                    {
                        const auto& Entry=ACEAutoQuest::Catalog()[I];
                        const FString Block=Host.IsValid()?Host->AutoQuestRestriction(I,false):TEXT("Unavailable");
                        return FText::FromString(Entry.DisplayName()+TEXT("  •  ")+(Block.IsEmpty()?Entry.Contact:Block));
                    })]];
        }
        if(!Rows->GetChildren()->Num())Rows->AddSlot()[SNew(SACEPluginText).Text(FText::FromString(TEXT("No matching quests")))];
        Rows->ScrollToStart();
    }
    TSharedRef<SWidget> Menu()
    {
        TSharedPtr<SEditableTextBox> Search;
        auto Content=SNew(SBox).WidthOverride(390).HeightOverride(258)
            [SNew(SBorder).BorderImage(&Style->Background).Padding(8)[SNew(SVerticalBox)
                +SVerticalBox::Slot().AutoHeight().Padding(0,0,0,5)
                    [SAssignNew(Search,SACEPluginEditableTextBox).Tag(TEXT("AutoQuest.Search")).Style(&Style->Edit)
                    .HintText(FText::FromString(TEXT("Search quests, items, monsters or NPCs..."))).OnTextChanged(this,&SAutoQuestPanel::Filter)]
                +SVerticalBox::Slot().FillHeight(1)[SAssignNew(Rows,SScrollBox)]]];
        Filter(FText::GetEmpty());Picker->SetMenuContentWidgetToFocus(Search);
        return Content;
    }
};
}

TSharedRef<SWidget> UACEPluginSubsystem::MakeAutoQuestPanel()
{
    return SNew(SAutoQuestPanel).Host(this);
}

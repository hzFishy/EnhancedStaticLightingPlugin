// By hzFishy - 2026 - Do whatever you want with it.

#include "Core/ESLEditorEnhancedStaticLightingDashboard.h"
#include "SlateOptMacros.h"
#include "SNegativeActionButton.h"
#include "Core/ESLEditorEnhancedStaticLightingSubsystem.h"
#include "Core/ESLEditorUtils.h"
#include "Engine/Font.h"
#include "Engine/MapBuildDataRegistry.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Notifications/SNotificationList.h"


namespace ESL::Editor
{
	inline FName DashboardName_GlobalLevelTab = "ESLDashboard_GlobalLevelTab";
	inline FName DashboardName_InvalidateTab = "ESLDashboard_InvalidateTab";
}


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
SESLEditorEnhancedStaticLightingDashboard::SESLEditorEnhancedStaticLightingDashboard(): 
	StaticLightingSubsystem(nullptr)
{}

SESLEditorEnhancedStaticLightingDashboard::~SESLEditorEnhancedStaticLightingDashboard()
{
	StaticLightingSubsystem->OnLoadedWorldChangedDelegate.Remove(OnLoadedWorldChangedHandle);
	StaticLightingSubsystem->OnWorldUnloadDelegate.Remove(OnWorldUnloadHandle);
	StaticLightingSubsystem->OnInvalidatedDataDelegate.Remove(OnInvalidatedDataHandle);
	StaticLightingSubsystem->OnCPULightingBuildEndedDelegate.Remove(OnCPULightingBuildEndedHandle);
	StaticLightingSubsystem->OnGPULightingBuildEndedDelegate.Remove(OnGPULightingBuildEndedHandle);
	StaticLightingSubsystem = nullptr;
}

void SESLEditorEnhancedStaticLightingDashboard::Construct(const FArguments& InArgs, TSharedRef<SDockTab> InParentTab)
{
	StaticLightingSubsystem = GEditor->GetEditorSubsystem<UESLEditorEnhancedStaticLightingSubsystem>();
	
	OnLoadedWorldChangedHandle = StaticLightingSubsystem->OnLoadedWorldChangedDelegate.AddRaw(this, &ThisClass::OnLoadedWorldChanged);
	OnWorldUnloadHandle = StaticLightingSubsystem->OnWorldUnloadDelegate.AddRaw(this, &ThisClass::OnWorldUnload);
	OnInvalidatedDataHandle = StaticLightingSubsystem->OnInvalidatedDataDelegate.AddRaw(this, &ThisClass::OnInvalidatedLevelBakedData);
	OnCPULightingBuildEndedHandle = StaticLightingSubsystem->OnCPULightingBuildEndedDelegate.AddRaw(this, &ThisClass::OnCPULightingBuildEnded);
	OnGPULightingBuildEndedHandle = StaticLightingSubsystem->OnGPULightingBuildEndedDelegate.AddRaw(this, &ThisClass::OnGPULightingBuildEnded);
	
	// tab manager layout
	{
		TabManager = FGlobalTabmanager::Get()->NewTabManager(InParentTab);
		
		const auto& PersistLayout = [this] (const TSharedRef<FTabManager::FLayout>& Layout)
		{
			FLayoutSaveRestore::SaveToConfig(GEditorLayoutIni, Layout);
		};
		TabManager->SetOnPersistLayout(FTabManager::FOnPersistLayout::CreateLambda(PersistLayout));
		
		TabManagerLayout.Reset();
		TabManagerLayout = FTabManager::NewLayout("EnhancedStaticLightingDashboard_V0");
		
		InParentTab->SetOnTabClosed(SDockTab::FOnTabClosedCallback::CreateLambda([this] (TSharedRef<SDockTab> ClosedTab)
		{
			if (TabManager.IsValid())
			{
				TabManager->SavePersistentLayout();
				TabManager.Reset();
			}
		}));
		
		auto PrimaryArea = FTabManager::NewPrimaryArea();
		PrimaryArea->SetOrientation(Orient_Horizontal);
		TabManagerLayout->AddArea(PrimaryArea);
		
		auto Stack = FTabManager::NewStack();
		Stack->SetSizeCoefficient(1);
		Stack->SetHideTabWell(true);
		PrimaryArea->Split(Stack);
		
		// add global level tab
		TabManager->UnregisterTabSpawner(ESL::Editor::DashboardName_GlobalLevelTab);
		FTabSpawnerEntry& GlobalLevelTabEntry = TabManager->RegisterTabSpawner(
			ESL::Editor::DashboardName_GlobalLevelTab, 
			FOnSpawnTab::CreateRaw(this, &SESLEditorEnhancedStaticLightingDashboard::GenerateGlobalLevelTab)
		);
		GlobalLevelTabEntry.SetDisplayName(INVTEXT("Level Data"));
		GlobalLevelTabEntry.SetIcon(FSlateIcon(FAppStyle::Get().GetStyleSetName(), "LevelEditor.Tabs.WorldBrowser"));
		GlobalLevelTabEntry.SetCanSidebarTab(false);
		Stack->AddTab(ESL::Editor::DashboardName_GlobalLevelTab, ETabState::OpenedTab);
		
		// add invalidate tab
		TabManager->UnregisterTabSpawner(ESL::Editor::DashboardName_InvalidateTab);
		FTabSpawnerEntry& InvalidateTabEntry = TabManager->RegisterTabSpawner(
			ESL::Editor::DashboardName_InvalidateTab, 
			FOnSpawnTab::CreateRaw(this, &SESLEditorEnhancedStaticLightingDashboard::GenerateInvalidationTab)
		);
		InvalidateTabEntry.SetDisplayName(INVTEXT("Invalidation"));
		InvalidateTabEntry.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Delete"));
		InvalidateTabEntry.SetCanSidebarTab(false);
		Stack->AddTab(ESL::Editor::DashboardName_InvalidateTab, ETabState::OpenedTab);
		TabManagerLayout = FLayoutSaveRestore::LoadFromConfig(GEditorLayoutIni, TabManagerLayout.ToSharedRef());
	}
	
	ChildSlot
	[
		SNew(SVerticalBox)
			+SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(15))
				[
					SNew(STextBlock)
						.Text(INVTEXT("Enhanced Static Lighting Dashboard"))
						.Justification(ETextJustify::Center)
						.Font(FSlateFontInfo(GEditor->GetLargeFont(), 20))
				]
			+SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SImage)
						.DesiredSizeOverride(FVector2D(10, 3))
				]
			+SVerticalBox::Slot()
				.FillHeight(1)
				.Padding(FMargin(5))
				[
					TabManager->RestoreFrom(TabManagerLayout.ToSharedRef(), nullptr).ToSharedRef()
				]
	];
}

	
	/*----------------------------------------------------------------------------
		Widget Generation
	----------------------------------------------------------------------------*/
TSharedRef<SDockTab> SESLEditorEnhancedStaticLightingDashboard::GenerateGlobalLevelTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SDockTab> DockTab = SNew(SDockTab)
		.CanEverClose(false)
		.ContentPadding(FMargin(2))
		.TabRole(PanelTab)
		[
			SNew(SVerticalBox)
				+SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(WorldStatsTextBlock, STextBlock)
					]
				+SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(WorldLevelsTableRow, SListView<ULevel*>)
							.ListItemsSource(&LevelArrayCopy)
							.OnGenerateRow(this, &ThisClass::GenerateGlobalWorldStatsLevelItemRow)
					]
		];
	
	OnLoadedWorldChanged(GetWorld());
	RefreshLevelsList();
	
	return DockTab;
}

TSharedRef<SDockTab> SESLEditorEnhancedStaticLightingDashboard::GenerateInvalidationTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.CanEverClose(false)
		.ContentPadding(FMargin(2))
		.TabRole(PanelTab)
		.IconColor(FColor::Red)
		[
			SNew(SWrapBox)
				.Orientation(Orient_Horizontal)
				.HAlign(HAlign_Fill)
				.InnerSlotPadding(FVector2D(2, 2))
				.UseAllottedSize(true)
				+SWrapBox::Slot()
					.Padding(FMargin(5))
					.HAlign(HAlign_Left)
					[
						SNew(SNegativeActionButton)
							.Text(INVTEXT("Invalidate lighting for all levels"))
							.ActionButtonStyle(EActionButtonStyle::Error)
							.OnClicked_Lambda([this] ()
							{
								InvalidateAllLevelsLightingBakedData();
								return FReply::Handled();
							})
					]
				+SWrapBox::Slot()
					.Padding(FMargin(5))
					.HAlign(HAlign_Left)
					[
						SNew(SNegativeActionButton)
							.Text(INVTEXT("Invalidate lighting for visible levels"))
							.ActionButtonStyle(EActionButtonStyle::Error)
							.OnClicked_Lambda([this] ()
							{
								InvalidateAllVisibleLevelsLightingBakedData();
								return FReply::Handled();
							})
					]
				+SWrapBox::Slot()
					.Padding(FMargin(5))
					.HAlign(HAlign_Left)
					[
						SNew(SNegativeActionButton)
							.Text(INVTEXT("Invalidate lighting for selected levels"))
							.ActionButtonStyle(EActionButtonStyle::Error)
							.OnClicked_Lambda([this] ()
							{
								InvalidateSelectedLevelsLightingBakedData();
								return FReply::Handled();
							})
					]	
		];
}

TSharedRef<ITableRow> SESLEditorEnhancedStaticLightingDashboard::GenerateGlobalWorldStatsLevelItemRow(ULevel* LevelItem, const TSharedRef<STableViewBase>& OwnerTable)
{
	check(IsValid(LevelItem))
	
	FString FullString;
	const bool bHasData = StaticLightingSubsystem->DoesLevelHaveLightingBakedData(LevelItem);
	if (bHasData)
	{
		ELightingBuildQuality Quality = Quality_MAX;
		int32 NumMeshes = -1; 
		int32 NumClusters = -1;
		
		LevelItem->MapBuildData->GetLightmapResourceClusterStats(NumMeshes, NumClusters);
		Quality = LevelItem->MapBuildData->LevelLightingQuality;
		
		// TODO: detect if CPU or GPU build; if GPU no qualit level
		const FString QualityLevelString = Quality != ELightingBuildQuality::Quality_MAX ? StaticEnum<ELightingBuildQuality>()->GetDisplayNameTextByValue(static_cast<int32>(Quality)).ToString() : "GPU";
		
		FullString = FString::Printf(
			TEXT("%s (Quality: %s, NumMeshes: %i, NumClusters: %i)"), 
			*ESL::Editor::Utils::LevelToSting(LevelItem),
			*QualityLevelString,
			NumMeshes,
			NumClusters
		);
	}
	else
	{
		FullString = FString::Printf(
			TEXT("%s (No Data)"), 
			*ESL::Editor::Utils::LevelToSting(LevelItem)
		);
	}
	
	if (!LevelItem->IsPersistentLevel())
	{
		FullString = "   " + FullString;
	}
	
	return SNew(STableRow<ULevel*>, OwnerTable)
		.ShowWires(true)
		.Padding(FMargin(2))
		[
			SNew(SHorizontalBox)
				+SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(STextBlock)
							.Text(FText::FromString(FullString))
							.ColorAndOpacity(bHasData ? FColor::White : FColor::Red)
					]
		];
}

	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
void SESLEditorEnhancedStaticLightingDashboard::InvalidateAllLevelsLightingBakedData()
{
	if (!StaticLightingSubsystem->DoesAnyLevelHaveLightingBakedDataInCurrentWorld())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("There is no data to invalidate");
		return;
	}
	
	UWorld* World = GetWorld();
	FString AllLevelsString;
	int32 LevelsCount = World->GetNumLevels();
	
	for (int32 LevelIndex = 0; LevelIndex < LevelsCount; LevelIndex++)
	{
		ULevel* Level = World->GetLevel(LevelIndex);
		
		if (!IsValid(Level)) { continue; }
		
		const bool bLevelHasData = StaticLightingSubsystem->DoesLevelHaveLightingBakedData(Level);
		
		if (bLevelHasData)
		{
			AllLevelsString.Append("\n> ");
			AllLevelsString.Append(ESL::Editor::Utils::LevelToSting(Level));
			
			if (LevelIndex < LevelsCount - 1)
			{
				AllLevelsString.Append(", ");
			}
		}
	}
	
	// warn before confirming
	EAppReturnType::Type ResponseA = ESL::Editor::Utils::OpenDefaultWarningDialogWindow(
		FString::Printf(
			TEXT("You are about to clear the static lighting baked data for all levels:\n%s\n\nAre you sure?"),
			*AllLevelsString), 
		EAppMsgType::YesNo
	);
	
	if (ResponseA == EAppReturnType::Yes)
	{
		// ask if we should delete asset
		EAppReturnType::Type ResponseB = ESL::Editor::Utils::OpenDialogWindow(
			EAppMsgCategory::Warning, 
			EAppMsgType::YesNo, 
			"Do you want to delete the Map Build Data Registry assets associated with the invalidated levels?",
			"Warning"
		);
		
		StaticLightingSubsystem->InvalidateAllLevelsLightingBakedData(ResponseB == EAppReturnType::Yes);
	}
}

void SESLEditorEnhancedStaticLightingDashboard::InvalidateAllVisibleLevelsLightingBakedData()
{
	UWorld* World = GetWorld();
	
	FString VisibleLevelsString;
	int32 LevelsCount = World->GetNumLevels();
	ULevel* LightingScenario = World->GetActiveLightingScenario();
	
	bool bAnyHasData = false;
	
	for (int32 LevelIndex = 0; LevelIndex < LevelsCount; LevelIndex++)
	{
		ULevel* Level = World->GetLevel(LevelIndex);
		
		if (!IsValid(Level)) { continue; }
		
		const bool bLevelHasData = StaticLightingSubsystem->DoesLevelHaveLightingBakedData(Level);
		if (bLevelHasData && Level->bIsVisible && (!Level->bIsLightingScenario || Level == LightingScenario))
		{
			bAnyHasData |= bLevelHasData;
			
			VisibleLevelsString.Append("\n> ");
			VisibleLevelsString.Append(ESL::Editor::Utils::LevelToSting(Level));
			
			if (LevelIndex < LevelsCount - 1)
			{
				VisibleLevelsString.Append(", ");
			}
		}
	}
	
	if (VisibleLevelsString.IsEmpty())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No valid levels are visible");
	}
	else if (!bAnyHasData)
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("All valid visible levels have no data to invalidate");
	}
	else
	{
		// warn before confirming
		EAppReturnType::Type ResponseA = ESL::Editor::Utils::OpenDialogWindow(
			EAppMsgCategory::Warning, 
			EAppMsgType::YesNo, 
			FString::Printf(
				TEXT("You are about to clear the static lighting baked data for all currently visible levels:\n%s\n\nAre you sure?"),
				*VisibleLevelsString),
			"Warning"
		);
		
		if (ResponseA == EAppReturnType::Yes)
		{
			// ask if we should delete asset
			EAppReturnType::Type ResponseB = ESL::Editor::Utils::OpenDialogWindow(
				EAppMsgCategory::Warning, 
				EAppMsgType::YesNo, 
				"Do you want to delete the Map Build Data Registry assets associated with the invalidated levels?",
				"Warning"
			);
			
			StaticLightingSubsystem->InvalidateAllVisibleLevelsLightingBakedData(ResponseB == EAppReturnType::Yes);
		}
	}
}

void SESLEditorEnhancedStaticLightingDashboard::InvalidateSelectedLevelsLightingBakedData()
{
	UWorld* World = GetWorld();
	ULevel* LightingScenario = World->GetActiveLightingScenario();
	FString SelectedLevelsString;
	TArray<ULevel*> SelectedLevels;
	const TArray<TObjectPtr<ULevel>>& SelectedLevelsPtr = World->GetSelectedLevels();
	SelectedLevels.Reserve(SelectedLevelsPtr.Num());
	bool bAnyHasData = false;
	
	for (int32 i = 0; i < SelectedLevelsPtr.Num(); ++i)
	{
		ULevel* Level = SelectedLevelsPtr[i].Get();
		
		if (!IsValid(Level)) { continue; }
		
		const bool bLevelHasData = StaticLightingSubsystem->DoesLevelHaveLightingBakedData(Level);
		if (bLevelHasData && !Level->bIsLightingScenario || Level == LightingScenario)
		{
			SelectedLevels.Add(Level);
			
			bAnyHasData |= bLevelHasData;
			
			SelectedLevelsString.Append("\n> ");
			SelectedLevelsString.Append(ESL::Editor::Utils::LevelToSting(Level));
			
			if (i < SelectedLevelsPtr.Num() - 1)
			{
				SelectedLevelsString.Append(", ");
			}
		}
	}
	
	if (SelectedLevelsPtr.IsEmpty())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No valid selected levels");
	}
	else if (!bAnyHasData)
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("All valid selected levels have no data to invalidate");
	}
	else
	{
		// warn before confirming
		EAppReturnType::Type ResponseA = ESL::Editor::Utils::OpenDialogWindow(
			EAppMsgCategory::Warning, 
			EAppMsgType::YesNo, 
			FString::Printf(
				TEXT("You are about to clear the static lighting baked data for all currently selected levels:\n%s\n\nAre you sure?"), 
				*SelectedLevelsString),
			"Warning"
		);
		
		if (ResponseA == EAppReturnType::Yes)
		{
			// ask if we should delete asset
			EAppReturnType::Type ResponseB = ESL::Editor::Utils::OpenDialogWindow(
				EAppMsgCategory::Warning, 
				EAppMsgType::YesNo, 
				"Do you want to delete the Map Build Data Registry assets associated with the invalidated levels?",
				"Warning"
			);
			
			StaticLightingSubsystem->InvalidateSpecificLevelsLightingBakedData(SelectedLevels, ResponseB == EAppReturnType::Yes);
		}
	}
}

	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
void SESLEditorEnhancedStaticLightingDashboard::OnLoadedWorldChanged(UWorld* NewWorld)
{
	if (IsValid(NewWorld))
	{
		OnLevelsChangedHandle = NewWorld->OnLevelsChanged().AddRaw(this, &ThisClass::OnLevelsChanged);
		OnAllLevelsChangedHandle = NewWorld->OnAllLevelsChanged().AddRaw(this, &ThisClass::OnAllLevelsChanged);
		
		WorldLevelsTableRow->SetItemsSource(&LevelArrayCopy);
		
		RefreshWorldStats();
	}
}

void SESLEditorEnhancedStaticLightingDashboard::OnWorldUnload(UWorld* OldWorld)
{
	OldWorld->OnLevelsChanged().Remove(OnLevelsChangedHandle);
	OldWorld->OnAllLevelsChanged().Remove(OnAllLevelsChangedHandle);
	
	LevelArrayCopy.Empty();
	if (WorldLevelsTableRow.IsValid())
	{
		WorldLevelsTableRow->ClearItemsSource();
	}
	
	RefreshWorldStats();
}

void SESLEditorEnhancedStaticLightingDashboard::OnLevelsChanged()
{
	RefreshLevelsList();
}

void SESLEditorEnhancedStaticLightingDashboard::OnAllLevelsChanged()
{
	RefreshLevelsList();
}

void SESLEditorEnhancedStaticLightingDashboard::OnInvalidatedLevelBakedData()
{
	RefreshWorldStats();
}

void SESLEditorEnhancedStaticLightingDashboard::OnCPULightingBuildEnded()
{
	RefreshWorldStats();
}

void SESLEditorEnhancedStaticLightingDashboard::OnGPULightingBuildEnded()
{
	// invalidate CPU only baked data if GPU
	
	UWorld* World = GetWorld();
	
	FString LevelsString;
	
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); ++LevelIndex)
	{
		ULevel* Level = World->GetLevel(LevelIndex);
		
		// we assume that GPULM built lightning data for all visible levels
		if (IsValid(Level) && Level->bIsVisible)
		{
			UMapBuildDataRegistry* MapData = Level->MapBuildData.Get();
			if (IsValid(MapData))
			{
				if (MapData->LevelLightingQuality != ELightingBuildQuality::Quality_MAX)
				{
					MapData->LevelLightingQuality = ELightingBuildQuality::Quality_MAX;
					MapData->MarkPackageDirty();
					
					LevelsString.Append(ESL::Editor::Utils::LevelToSting(Level));
					
					if (LevelIndex < World->GetNumLevels() - 1)
					{
						LevelsString.Append(", ");
					}
				}
			}
		}
	}
	
	if (!LevelsString.IsEmpty())
	{
		// inform user
		NotifyUser(
			"GPU Lightmass used!", 
			FString::Printf(TEXT("Previously set LevelLightingQuality was invalidated since GPULM doesn't use it. Please save %s to take the changes into account."),
				*LevelsString),
				4
		);
	}
	
	RefreshWorldStats();
}

	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
UWorld* SESLEditorEnhancedStaticLightingDashboard::GetWorld() const
{
	return StaticLightingSubsystem->GetCurrentWorld();
}

void SESLEditorEnhancedStaticLightingDashboard::NotifyUser(const FString& NotificationTitle, const FString& NotificationMessage, float ExpireDuration)
{
	FNotificationInfo NotificationInfo(FText::FromString(NotificationTitle));
	NotificationInfo.bFireAndForget = true;
	NotificationInfo.ExpireDuration = ExpireDuration;
	NotificationInfo.FadeOutDuration = 2;
	NotificationInfo.Image = FAppStyle::GetBrush("Icons.Info");
	NotificationInfo.SubText = FText::FromString(NotificationMessage);
	
	FSlateNotificationManager::Get().AddNotification(NotificationInfo);
}

void SESLEditorEnhancedStaticLightingDashboard::RefreshLevelsList()
{
	LevelArrayCopy.Empty();
	LevelArrayCopy = GetWorld()->GetLevels();
	
	if (WorldLevelsTableRow.IsValid())
	{
		WorldLevelsTableRow->RebuildList();
	}
}

void SESLEditorEnhancedStaticLightingDashboard::RefreshWorldStats()
{
	UWorld* World = GetWorld();
	
	if (WorldStatsTextBlock.IsValid())
	{
		WorldStatsTextBlock->SetText(FText::FromString(FString::Printf(
			TEXT("World stats (%s)"), 
			*ESL::Editor::Utils::WorldPersistentLevelToString(World)
		)));
	}
	RefreshLevelsList();
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

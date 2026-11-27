// By hzFishy - 2026 - Do whatever you want with it.

#include "Core/ESLEditorEnhancedStaticLightingDashboard.h"
#include "SlateOptMacros.h"
#include "SNegativeActionButton.h"
#include "SPositiveActionButton.h"
#include "Core/ESLEditorEnhancedStaticLightingSubsystem.h"
#include "Core/ESLEditorUtils.h"
#include "Engine/Font.h"
#include "Engine/MapBuildDataRegistry.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Styling/SlateIconFinder.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/Notifications/SNotificationList.h"


namespace ESL::Editor
{
	inline FName DashboardDataTab = "ESLDashboard_DataTab";
	inline FName DashboardActionsTab = "ESLDashboard_ActionsTab";
	inline FName DashboardInvalidationTab = "ESLDashboard_InvalidationTab";
}


static TSharedPtr<FSlateBorderBrush> GESLOutlineBrush_Tab = MakeShared<FSlateBorderBrush>(NAME_None, FMargin(2.f), FLinearColor::Gray);
static TSharedPtr<FSlateBorderBrush> GESLOutlineBrush_ExpandableArea = MakeShared<FSlateBorderBrush>(NAME_None, FMargin(1.f), FLinearColor::Black);
static FSlateIcon QuestionHelpIcon = FSlateIconFinder::FindIcon("MainFrame.VisitSearchForAnswersPage");
	
	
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
	StaticLightingSubsystem->OnLightingBuildStartedDelegate.Remove(OnLightingBuildStartedHandle);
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
	OnLightingBuildStartedHandle = StaticLightingSubsystem->OnLightingBuildStartedDelegate.AddRaw(this, &ThisClass::OnLightingBuildStarted);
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
		TabManagerLayout = FTabManager::NewLayout("EnhancedStaticLightingDashboard_V4");
		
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
		
		// add data level tab
		TabManager->UnregisterTabSpawner(ESL::Editor::DashboardDataTab);
		FTabSpawnerEntry& DataTabEntry = TabManager->RegisterTabSpawner(
			ESL::Editor::DashboardDataTab, 
			FOnSpawnTab::CreateRaw(this, &SESLEditorEnhancedStaticLightingDashboard::GenerateDataTab)
		);
		DataTabEntry.SetDisplayName(INVTEXT("Data"));
		DataTabEntry.SetIcon(FSlateIcon(FAppStyle::Get().GetStyleSetName(), "LevelEditor.Tabs.WorldBrowser"));
		DataTabEntry.SetCanSidebarTab(false);
		Stack->AddTab(ESL::Editor::DashboardDataTab, ETabState::OpenedTab);
		
		// add actions tab
		TabManager->UnregisterTabSpawner(ESL::Editor::DashboardActionsTab);
		FTabSpawnerEntry& ActionsTabEntry = TabManager->RegisterTabSpawner(
			ESL::Editor::DashboardActionsTab, 
			FOnSpawnTab::CreateRaw(this, &SESLEditorEnhancedStaticLightingDashboard::GenerateActionsTab)
		);
		ActionsTabEntry.SetDisplayName(INVTEXT("Actions"));
		ActionsTabEntry.SetIcon(FSlateIcon(FAppStyle::Get().GetStyleSetName(), "LevelEditor.Tabs.Details"));
		ActionsTabEntry.SetCanSidebarTab(false);
		Stack->AddTab(ESL::Editor::DashboardActionsTab, ETabState::OpenedTab);
		
		// add invalidation tab
		TabManager->UnregisterTabSpawner(ESL::Editor::DashboardInvalidationTab);
		FTabSpawnerEntry& InvalidationTabEntry = TabManager->RegisterTabSpawner(
			ESL::Editor::DashboardInvalidationTab, 
			FOnSpawnTab::CreateRaw(this, &SESLEditorEnhancedStaticLightingDashboard::GenerateInvalidationTab)
		);
		InvalidationTabEntry.SetDisplayName(INVTEXT("Invalidation"));
		InvalidationTabEntry.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.Delete"));
		InvalidationTabEntry.SetCanSidebarTab(false);
		Stack->AddTab(ESL::Editor::DashboardInvalidationTab, ETabState::OpenedTab);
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
					SNew(SOverlay)
						+SOverlay::Slot()
							.ZOrder(10)
							.HAlign(HAlign_Center)
							.VAlign(VAlign_Center)
							[
								SAssignNew(LightBuildRunningTextBlock, STextBlock)
									.Visibility(EVisibility::Hidden)
									.Text(INVTEXT("Light build running..."))
							]
						+SOverlay::Slot()
							.ZOrder(5)
							.HAlign(HAlign_Fill)
							.VAlign(VAlign_Fill)
							[
								SAssignNew(LightBuildRunningImage, SImage)
									.Visibility(EVisibility::Hidden)
									.ColorAndOpacity(FColor(0, 0, 0, 160))
							]
						+SOverlay::Slot()
							.ZOrder(0)
							[
								TabManager->RestoreFrom(TabManagerLayout.ToSharedRef(), nullptr).ToSharedRef()
							]
				]
	];
}

	
	/*----------------------------------------------------------------------------
		Widget Generation
	----------------------------------------------------------------------------*/
TSharedRef<SDockTab> SESLEditorEnhancedStaticLightingDashboard::GenerateDataTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SDockTab> DockTab = SNew(SDockTab)
		.CanEverClose(false)
		.ContentPadding(FMargin(2))
		.TabRole(PanelTab)
		[
			SNew(SBorder)
				.BorderImage(GESLOutlineBrush_Tab.Get())
				[
					SNew(SVerticalBox)
						+SVerticalBox::Slot()
							.AutoHeight()
							.Padding(FMargin(5))
							[
								SAssignNew(WorldStatsTextBlock, STextBlock)
							]
						+SVerticalBox::Slot()
							.AutoHeight()
							.Padding(FMargin(5))
							[
								SNew(SBorder)
									.BorderImage(GESLOutlineBrush_ExpandableArea.Get())
									[
										SAssignNew(WorldLevelsList, SListView<ULevel*>)
											.ListItemsSource(&LevelArrayCopy)
											.OnGenerateRow(this, &ThisClass::GenerateGlobalWorldStatsLevelItemRow)
									]
							]
				]
		];
	
	OnLoadedWorldChanged(GetWorld());
	RefreshLevelsList(true);
	
	return DockTab;
}

TSharedRef<SDockTab> SESLEditorEnhancedStaticLightingDashboard::GenerateActionsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.CanEverClose(false)
		.ContentPadding(FMargin(2))
		.TabRole(PanelTab)
		[
			SNew(SBorder)
				.BorderImage(GESLOutlineBrush_Tab.Get())
				[
					SNew(SVerticalBox)
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Center)
							.AutoHeight()
							[
								SNew(STextBlock)
									.Text(INVTEXT("Debug Actions"))
									.ColorAndOpacity(FColor::Orange)
							]
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Center)
							.AutoHeight()
							[
								SNew(SSpacer)
									.Size(FVector2D(2, 10))
							]
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Center)
							.AutoHeight()
							[
								SNew(SWrapBox)
									.Orientation(Orient_Horizontal)
									.InnerSlotPadding(FVector2D(2, 2))
									.UseAllottedSize(true)
									.HAlign(HAlign_Center)
									+SWrapBox::Slot()
										.Padding(FMargin(5))
										.VAlign(VAlign_Center)
										[
											SNew(SVerticalBox)
												+SVerticalBox::Slot()
													.VAlign(VAlign_Center)
													.AutoHeight()
													[
														SNew(SActionButton)
															.Text(INVTEXT("Debug Draw Affecting Chain from selected lights"))
															.OnClicked_Lambda([this] ()
															{
																DebugDrawAffectingChain_FromSelectedLights();
																return FReply::Handled();
															})
													]
												+SVerticalBox::Slot()
													.HAlign(HAlign_Center)
													.AutoHeight()
													[
														SNew(SHorizontalBox)
															+SHorizontalBox::Slot()
																.AutoWidth()
																[
																	SAssignNew(DebugDrawAffectingChainFromSelectedLights_AppendDrawCheckBox, SCheckBox)
																		.IsChecked(ECheckBoxState::Unchecked)
																]
															+SHorizontalBox::Slot()
																.AutoWidth()
																[
																	SNew(STextBlock)
																		.Text(INVTEXT("Append Draw"))
																		.ToolTipText(INVTEXT("If false, we clear the latest draw before drawing again"))
																]
													]
										]
									+SWrapBox::Slot()
										.Padding(FMargin(5))
										.VAlign(VAlign_Center)
										[
											SNew(SVerticalBox)
												+SVerticalBox::Slot()
													.VAlign(VAlign_Center)
													.AutoHeight()
													[
														SNew(SActionButton)
															.Text(INVTEXT("Debug Draw Affecting Chain from selected primitives"))
															.OnClicked_Lambda([this] ()
															{
																DebugDrawAffectingChain_FromSelectedPrimitives();
																return FReply::Handled();
															})
													]
												+SVerticalBox::Slot()
													.HAlign(HAlign_Center)
													.AutoHeight()
													[
														SNew(SHorizontalBox)
															+SHorizontalBox::Slot()
																.AutoWidth()
																[
																	SAssignNew(DebugDrawAffectingChainFromSelectedPrimitives_AppendDrawCheckBox, SCheckBox)
																		.IsChecked(ECheckBoxState::Unchecked)
																]
															+SHorizontalBox::Slot()
																.AutoWidth()
																[
																	SNew(STextBlock)
																		.Text(INVTEXT("Append Draw"))
																		.ToolTipText(INVTEXT("If false, we clear the latest draw before drawing again"))
																]
													]
										]
									+SWrapBox::Slot()
										.Padding(FMargin(5))
										.HAlign(HAlign_Left)
										[
											SNew(SActionButton)
												.Text(INVTEXT("Clear Latest Debug Draw"))
												.OnClicked_Lambda([this] ()
												{
													ClearLatestDebugDraw();
													return FReply::Handled();
												})
												.IsEnabled_Lambda([this] ()
												{
													return StaticLightingSubsystem->IsLatestDebugDrawBatchIdValid();
												})
										]
							]
				]
		];
}

TSharedRef<SDockTab> SESLEditorEnhancedStaticLightingDashboard::GenerateInvalidationTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab)
		.CanEverClose(false)
		.ContentPadding(FMargin(2))
		.TabRole(PanelTab)
		.IconColor(FColor::Red)
		[
			SNew(SBorder)
				.BorderImage(GESLOutlineBrush_Tab.Get())
				.HAlign(HAlign_Fill)
				.VAlign(VAlign_Fill)
				[
					SNew(SVerticalBox)
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Center)
							.AutoHeight()
							[
								SNew(STextBlock)
									.Text(INVTEXT("Invalidation Actions"))
										.ColorAndOpacity(FColor::Red)
							]
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Center)
							.AutoHeight()
							[
								SNew(SSpacer)
									.Size(FVector2D(2, 10))
							]
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Fill)
							.AutoHeight()
							[
								SNew(SBorder)
									.BorderImage(GESLOutlineBrush_ExpandableArea.Get())
									[
										SNew(SExpandableArea)
											.InitiallyCollapsed(true)
											.AllowAnimatedTransition(true)
											.Padding(FMargin(5))
											.HeaderContent()
											[
												SNew(STextBlock)
													.Text(INVTEXT("Level"))
													.ColorAndOpacity(FColor::White)
													.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
											]
											.BodyContent()
											[
												SNew(SBorder)
													[
														SNew(SWrapBox)
															.Orientation(Orient_Horizontal)
															.InnerSlotPadding(FVector2D(2, 2))
															.UseAllottedSize(true)
															.HAlign(HAlign_Center)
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
													]
											]
									]
							]
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Fill)
							.AutoHeight()
							[
								SNew(SBorder)
									.BorderImage(GESLOutlineBrush_ExpandableArea.Get())
									[
										SNew(SExpandableArea)
											.InitiallyCollapsed(true)
											.AllowAnimatedTransition(true)
											.Padding(FMargin(5))
											.HeaderContent()
											[
												SNew(STextBlock)
													.Text(INVTEXT("Light/Primitive Components"))
													.ColorAndOpacity(FColor::White)
													.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
											]
											.BodyContent()
											[
												SNew(SBorder)
													[
														SNew(SWrapBox)
															.Orientation(Orient_Horizontal)
															.InnerSlotPadding(FVector2D(2, 2))
															.UseAllottedSize(true)
															.HAlign(HAlign_Center)
															+SWrapBox::Slot()
																.Padding(FMargin(5))
																.HAlign(HAlign_Left)
																[
																	SNew(SVerticalBox)
																		+SVerticalBox::Slot()
																			.VAlign(VAlign_Center)
																			.AutoHeight()
																			[
																				SNew(SNegativeActionButton)
																					.Text(INVTEXT("Invalidate affecting chain from selected lights"))
																					.ActionButtonStyle(EActionButtonStyle::Error)
																					.OnClicked_Lambda([this] ()
																					{
																						InvalidateAffectingChainFromSelectedLights();
																						return FReply::Handled();
																					})
																			]
																		+SVerticalBox::Slot()
																			.HAlign(HAlign_Center)
																			.AutoHeight()
																			[
																				SNew(SHorizontalBox)
																					+SHorizontalBox::Slot()
																						.AutoWidth()
																						[
																							SAssignNew(InvalidateAffectingChainFromSelectedLights_DebugDrawCheckBox, SCheckBox)
																								.IsChecked(ECheckBoxState::Unchecked)
																						]
																					+SHorizontalBox::Slot()
																						.AutoWidth()
																						[
																							SNew(STextBlock)
																								.Text(INVTEXT("Debug draw invalidated components"))
																						]
																			]
																]
															+SWrapBox::Slot()
																.Padding(FMargin(5))
																.HAlign(HAlign_Left)
																[
																	SNew(SVerticalBox)
																		+SVerticalBox::Slot()
																			.VAlign(VAlign_Center)
																			.AutoHeight()
																			[
																				SNew(SNegativeActionButton)
																					.Text(INVTEXT("Invalidate affecting chain from selected primitives"))
																					.ActionButtonStyle(EActionButtonStyle::Error)
																					.OnClicked_Lambda([this] ()
																					{
																						InvalidateAffectingChainFromSelectedPrimitives();
																						return FReply::Handled();
																					})
																			]
																		+SVerticalBox::Slot()
																			.HAlign(HAlign_Center)
																			.AutoHeight()
																			[
																				SNew(SHorizontalBox)
																					+SHorizontalBox::Slot()
																						.AutoWidth()
																						[
																							SAssignNew(InvalidateAffectingChainFromSelectedPrimitives_DebugDrawCheckBox, SCheckBox)
																								.IsChecked(ECheckBoxState::Unchecked)
																						]
																					+SHorizontalBox::Slot()
																						.AutoWidth()
																						[
																							SNew(STextBlock)
																								.Text(INVTEXT("Debug draw invalidated components"))
																						]
																			]
																]
															]
											]
									]
							]
						+SVerticalBox::Slot()
							.Padding(FMargin(5))
							.HAlign(HAlign_Center)
							.AutoHeight()
							[
								SNew(SActionButton)
									.Text(INVTEXT("Clear Latest Debug Draw"))
									.OnClicked_Lambda([this] ()
									{
										ClearLatestDebugDraw();
										return FReply::Handled();
									})
									.IsEnabled_Lambda([this] ()
									{
										return StaticLightingSubsystem->IsLatestDebugDrawBatchIdValid();
									})
							]
				]
		];
}

TSharedRef<ITableRow> SESLEditorEnhancedStaticLightingDashboard::GenerateGlobalWorldStatsLevelItemRow(ULevel* LevelItem, const TSharedRef<STableViewBase>& OwnerTable)
{
	check(IsValid(LevelItem))
	
	auto RootVerticalBoxWidget = SNew(SVerticalBox);
	
	// per level
	auto TableRowWidget = SNew(STableRow<ULevel*>, OwnerTable)
		.ShowWires(true)
		.Padding(FMargin(2))
		[
			GenerateWorldStatsEntry_Area(
				LevelItem,
				// header
				SNew(STextBlock)
					.ColorAndOpacity(FColor::White)
					.Font(LevelItem->IsPersistentLevel() ? FCoreStyle::GetDefaultFontStyle("Bold", 12) : FStyleDefaults::GetFontInfo())
					.Text(FText::FromString(ESL::Editor::Utils::LevelToSting(LevelItem))),
				// body
				SNew(SBorder)
					[
						SAssignNew(RootVerticalBoxWidget, SVerticalBox)
					])
		];
	
	const bool bHasData = StaticLightingSubsystem->DoesLevelHaveLightingBakedData(LevelItem);
	if (bHasData)
	{
		ELightingBuildQuality Quality = LevelItem->MapBuildData->LevelLightingQuality;
		const FString QualityLevelString = Quality != ELightingBuildQuality::Quality_MAX ? StaticEnum<ELightingBuildQuality>()->GetDisplayNameTextByValue(static_cast<int32>(Quality)).ToString() : "GPU";
		
		RootVerticalBoxWidget->AddSlot()
			.Padding(GenerateWorldStatsEntry_EntryPadding(1))
			.AutoHeight()
			[
				SNew(SVerticalBox)
					// Quality
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Quality Level: ",
								*QualityLevelString,
								Printf(TEXT("%s"), Quality != ELightingBuildQuality::Quality_MAX 
										? TEXT("Quality from CPU computation.") 
										: TEXT("GPU Lightmass has no quality level, the quality relies on the build parameters.")))
						]
					// MeshBuildData
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Meshes Data: ", 
								Printf(TEXT("%i"), ESL::Editor::Utils::GetMeshBuilDataNum(LevelItem->MapBuildData.Get())),
								"MeshBuildData entries count.")
						]
					// LevelPrecomputedLightVolumeBuildData
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Precomputed Light Volume Data: ",
								Printf(TEXT("%i"), ESL::Editor::Utils::GetLevelPrecomputedLightVolumeBuildDataNum(LevelItem->MapBuildData.Get())),
								"LevelPrecomputedLightVolumeBuildData entries count. \"Set of volume lighting samples belonging to one streaming level, which can be queried about the lighting at a given position\"")
						]
					// LevelPrecomputedVolumetricLightmapBuildData
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Precomputed Volumetric Lightmap Data: ",
								Printf(TEXT("%i"), ESL::Editor::Utils::GetLevelPrecomputedVolumetricLightmapBuildDataNum(LevelItem->MapBuildData.Get())),
								"LevelPrecomputedVolumetricLightmapBuildData entries count. \"Data for a Volumetric Lightmap, built during import from Lightmass.\"")
						]
					// LightBuildData
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Lights Data: ",
								Printf(TEXT("%i"), ESL::Editor::Utils::GetLightBuilDataNum(LevelItem->MapBuildData.Get())),
								"LightBuildData entries count.")
						]
					// ReflectionCaptureBuildData
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Reflection Captures Data: ",
								Printf(TEXT("%i"), ESL::Editor::Utils::GetReflectionCaptureBuildDataNum(LevelItem->MapBuildData.Get())),
								"ReflectionCaptureBuildData entries count.")
						]
					// SkyAtmosphereBuildData
					+SVerticalBox::Slot()
						.AutoHeight()
						[
							GenerateWorldStatsTextBlock(
								"Sky Atmosphere Data: ",
								Printf(TEXT("%i"), ESL::Editor::Utils::GetSkyAtmosphereBuildDataNum(LevelItem->MapBuildData.Get())),
								"SkyAtmosphereBuildData entries count.")
						]
			];
	}
	else
	{
		RootVerticalBoxWidget->AddSlot()
			.Padding(GenerateWorldStatsEntry_EntryPadding(1))
			.AutoHeight()
			[
				!IsValid(LevelItem->MapBuildData.Get())
					?
					GenerateWorldStatsTextBlockNoValueWithColor(
						"No Map Build Data Registry",
						FColor::Red,
						"No Map Build Data Registry asset was found this level")
					:
					GenerateWorldStatsTextBlockNoValueWithColor(
						"No data",
						FColor::Orange,
						"The Map Build Data Registry asset is empty and has no valid data to be used")
			];
	}
	
	return TableRowWidget;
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

void SESLEditorEnhancedStaticLightingDashboard::InvalidateAffectingChainFromSelectedLights()
{
	StaticLightingSubsystem->InvalidateAffectingChainFromSelectedLights(InvalidateAffectingChainFromSelectedLights_DebugDrawCheckBox->IsChecked());
}

void SESLEditorEnhancedStaticLightingDashboard::InvalidateAffectingChainFromSelectedPrimitives()
{
	StaticLightingSubsystem->InvalidateAffectingChainFromSelectedPrimitives(InvalidateAffectingChainFromSelectedPrimitives_DebugDrawCheckBox->IsChecked());
}

void SESLEditorEnhancedStaticLightingDashboard::DebugDrawAffectingChain_FromSelectedLights()
{
	StaticLightingSubsystem->DebugDrawAffectingChain_FromSelectedLights(DebugDrawAffectingChainFromSelectedLights_AppendDrawCheckBox->IsChecked());
}

void SESLEditorEnhancedStaticLightingDashboard::DebugDrawAffectingChain_FromSelectedPrimitives()
{
	StaticLightingSubsystem->DebugDrawAffectingChain_FromSelectedPrimitives(DebugDrawAffectingChainFromSelectedPrimitives_AppendDrawCheckBox->IsChecked());
}

void SESLEditorEnhancedStaticLightingDashboard::ClearLatestDebugDraw()
{
	StaticLightingSubsystem->ClearLatestDebugDraw();
}

	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
void SESLEditorEnhancedStaticLightingDashboard::OnLoadedWorldChanged(UWorld* NewWorld)
{
	OpenedLevelsStat.Empty();
	
	if (IsValid(NewWorld))
	{
		OnLevelsChangedHandle = NewWorld->OnLevelsChanged().AddRaw(this, &ThisClass::OnLevelsChanged);
		OnAllLevelsChangedHandle = NewWorld->OnAllLevelsChanged().AddRaw(this, &ThisClass::OnAllLevelsChanged);
		
		WorldLevelsList->SetItemsSource(&LevelArrayCopy);
		
		RefreshWorldStats(true);
	}
}

void SESLEditorEnhancedStaticLightingDashboard::OnWorldUnload(UWorld* OldWorld)
{
	OldWorld->OnLevelsChanged().Remove(OnLevelsChangedHandle);
	OldWorld->OnAllLevelsChanged().Remove(OnAllLevelsChangedHandle);
	
	LevelArrayCopy.Empty();
	if (WorldLevelsList.IsValid())
	{
		WorldLevelsList->ClearItemsSource();
	}
	
	RefreshWorldStats(true);
}

void SESLEditorEnhancedStaticLightingDashboard::OnLevelsChanged()
{
	RefreshLevelsList(false);
}

void SESLEditorEnhancedStaticLightingDashboard::OnAllLevelsChanged()
{
	RefreshLevelsList(false);
}

void SESLEditorEnhancedStaticLightingDashboard::OnInvalidatedLevelBakedData()
{
	RefreshWorldStats(true);
}

void SESLEditorEnhancedStaticLightingDashboard::OnLightingBuildStarted()
{
	LightBuildRunningTextBlock->SetVisibility(EVisibility::Visible);
	LightBuildRunningImage->SetVisibility(EVisibility::Visible);
}

void SESLEditorEnhancedStaticLightingDashboard::OnCPULightingBuildEnded()
{
	OnLightingBuildEnded();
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
	
	OnLightingBuildEnded();
}

void SESLEditorEnhancedStaticLightingDashboard::OnLightingBuildEnded()
{
	LightBuildRunningTextBlock->SetVisibility(EVisibility::Hidden);
	LightBuildRunningImage->SetVisibility(EVisibility::Hidden);
	
	RefreshWorldStats(true);
}

	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
UWorld* SESLEditorEnhancedStaticLightingDashboard::GetWorld() const
{
	check(IsValid(StaticLightingSubsystem))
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

void SESLEditorEnhancedStaticLightingDashboard::RefreshLevelsList(bool bForceUpdate)
{
	const TArray<ULevel*> OldLevels = LevelArrayCopy;
	LevelArrayCopy.Empty();
	
	if (UWorld* World = GetWorld())
	{
		LevelArrayCopy = World->GetLevels();
		
		if (bForceUpdate || LevelArrayCopy != OldLevels)
		{
			if (WorldLevelsList.IsValid())
			{
				WorldLevelsList->RebuildList();
			}
		}
	}
}

void SESLEditorEnhancedStaticLightingDashboard::RefreshWorldStats(bool bForceUpdate)
{
	if (UWorld* World = GetWorld())
	{
		if (WorldStatsTextBlock.IsValid())
		{
			WorldStatsTextBlock->SetText(FText::FromString(FString::Printf(
				TEXT("World stats (%s)"), 
				*ESL::Editor::Utils::WorldPersistentLevelToString(World)
			)));
		}
		RefreshLevelsList(bForceUpdate);
	}
}

TSharedRef<SExpandableArea> SESLEditorEnhancedStaticLightingDashboard::GenerateWorldStatsEntry_Area(const ULevel* InLevel, TSharedRef<SWidget> HeaderWidget, TSharedRef<SWidget> BodyWidget)
{
	return SNew(SExpandableArea)
		.InitiallyCollapsed(!OpenedLevelsStat.Contains(InLevel))
		.AllowAnimatedTransition(true)
		.Padding(FMargin(5))
		.OnAreaExpansionChanged_Lambda([this, InLevel] (bool InState)
		{
			if (InState)
			{
				OpenedLevelsStat.Add(InLevel);
			}
			else
			{
				OpenedLevelsStat.Remove(InLevel);
			}
		})
		.HeaderContent()
		[
			HeaderWidget
		]
		.BodyContent()
		[
			BodyWidget
		];
}

FMargin SESLEditorEnhancedStaticLightingDashboard::GenerateWorldStatsEntry_EntryPadding(int32 Depth)
{
	return FMargin(18 * Depth, 2, 2, 2);
}

TSharedRef<SWidget> SESLEditorEnhancedStaticLightingDashboard::GenerateWorldStatsTextBlock(const FString& TitleText, const FString& ValueText)
{
	return GenerateWorldStatsTextBlock(TitleText, ValueText, "");
}

TSharedRef<SWidget> SESLEditorEnhancedStaticLightingDashboard::GenerateWorldStatsTextBlock(const FString& TitleText, const FString& ValueText,const FString& TitleToolTipText)
{
	return GenerateWorldStatsTextBlockWithColor(TitleText, FColor::Yellow, ValueText, TitleToolTipText);
}

TSharedRef<SWidget> SESLEditorEnhancedStaticLightingDashboard::GenerateWorldStatsTextBlockNoValueWithColor(const FString& TitleText, FColor TitleColor, const FString& TitleToolTipText)
{
	return GenerateWorldStatsTextBlockWithColor(TitleText, FColor::Yellow, "", TitleToolTipText);
}

TSharedRef<SWidget> SESLEditorEnhancedStaticLightingDashboard::GenerateWorldStatsTextBlockWithColor(const FString& TitleText, FColor TitleColor, const FString& ValueText, const FString& TitleToolTipText)
{
	TSharedPtr<SImage> TooltipImageWidget;
	
	TSharedRef<SHorizontalBox> Wrapper = SNew(SHorizontalBox)
		+SHorizontalBox::Slot()
			.HAlign(HAlign_Left)
			.AutoWidth()
			[
				SNew(STextBlock)
					.Text(FText::FromString(TitleText))
					.ColorAndOpacity(TitleColor)
			]
		+SHorizontalBox::Slot()
			.HAlign(HAlign_Left)
			.AutoWidth()
			[
				SNew(STextBlock)
					.Text(FText::FromString(ValueText))
			]
		+SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SSpacer)
					.Size(FVector2D(10, 0))
			]
		+SHorizontalBox::Slot()
			.FillWidth(1)
			.HAlign(HAlign_Right)
			[
				SAssignNew(TooltipImageWidget, SImage)
					.Image(QuestionHelpIcon.GetIcon())
			];
	
	if (!TitleToolTipText.IsEmpty())
	{
		TooltipImageWidget->SetToolTipText(FText::FromString(TitleToolTipText));
	}
	
	return Wrapper;
}


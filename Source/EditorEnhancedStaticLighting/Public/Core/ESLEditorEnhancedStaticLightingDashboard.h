// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "Widgets/Docking/SDockTab.h"
class UESLEditorEnhancedStaticLightingSubsystem;


class EDITORENHANCEDSTATICLIGHTING_API SESLEditorEnhancedStaticLightingDashboard : public SWindow
{
	using ThisClass = SESLEditorEnhancedStaticLightingDashboard;
	
	
	/*----------------------------------------------------------------------------
		Properties
	----------------------------------------------------------------------------*/
protected:
	UESLEditorEnhancedStaticLightingSubsystem* StaticLightingSubsystem;
	FDelegateHandle OnLoadedWorldChangedHandle;
	FDelegateHandle OnWorldUnloadHandle;
	FDelegateHandle OnLevelsChangedHandle;
	FDelegateHandle OnAllLevelsChangedHandle;
	FDelegateHandle OnInvalidatedDataHandle;
	FDelegateHandle OnLightingBuildStartedHandle;
	FDelegateHandle OnCPULightingBuildEndedHandle;
	FDelegateHandle OnGPULightingBuildEndedHandle;
	
	TSharedPtr<FTabManager> TabManager;
	TSharedPtr<FTabManager::FLayout> TabManagerLayout;
	
	TSharedPtr<STextBlock> WorldStatsTextBlock;
	TSharedPtr<SListView<ULevel*>> WorldLevelsList;
	TSharedPtr<SCheckBox> DebugDrawAffectingChainFromSelectedLights_AppendDrawCheckBox;
	TSharedPtr<SCheckBox> DebugDrawAffectingChainFromSelectedPrimitives_AppendDrawCheckBox;
	TSharedPtr<SCheckBox> InvalidateAffectingChainFromSelectedLights_DebugDrawCheckBox;
	TSharedPtr<SCheckBox> InvalidateAffectingChainFromSelectedPrimitives_DebugDrawCheckBox;
	TSharedPtr<STextBlock> LightBuildRunningTextBlock;
	TSharedPtr<SImage> LightBuildRunningImage;
	
	TArray<ULevel*> LevelArrayCopy;
	TSet<TObjectKey<ULevel>> OpenedLevelsStat;
	
	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
public:
	SLATE_BEGIN_ARGS(SESLEditorEnhancedStaticLightingDashboard)
	{}
	SLATE_END_ARGS()
	
	SESLEditorEnhancedStaticLightingDashboard();

	virtual ~SESLEditorEnhancedStaticLightingDashboard() override;
	
	void Construct(const FArguments& InArgs, TSharedRef<SDockTab> InParentTab);
	
	
	/*----------------------------------------------------------------------------
		Widget Generation
	----------------------------------------------------------------------------*/
protected:
	TSharedRef<SDockTab> GenerateDataTab(const FSpawnTabArgs& Args);
	
	TSharedRef<SDockTab> GenerateActionsTab(const FSpawnTabArgs& Args);
	
	TSharedRef<SDockTab> GenerateInvalidationTab(const FSpawnTabArgs& Args);
	
	TSharedRef<ITableRow> GenerateGlobalWorldStatsLevelItemRow(ULevel* LevelItem, const TSharedRef<STableViewBase>& OwnerTable);
	
	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
protected:
	void InvalidateAllLevelsLightingBakedData();
	
	void InvalidateAllVisibleLevelsLightingBakedData();
	
	void InvalidateSelectedLevelsLightingBakedData();
	
	void InvalidateAffectingChainFromSelectedLights();
	
	void InvalidateAffectingChainFromSelectedPrimitives();
	
	
	void DebugDrawAffectingChain_FromSelectedLights();
	
	void DebugDrawAffectingChain_FromSelectedPrimitives();
	
	void ClearLatestDebugDraw();
	
	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
protected:
	void OnLoadedWorldChanged(UWorld* NewWorld);
	
	void OnWorldUnload(UWorld* OldWorld);
	
	void OnLevelsChanged();
	
	void OnAllLevelsChanged();
	
	void OnInvalidatedLevelBakedData();
	
	void OnLightingBuildStarted();
	
	void OnCPULightingBuildEnded();
	
	void OnGPULightingBuildEnded();
	
	void OnLightingBuildEnded();
	
	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
protected:
	UWorld* GetWorld() const;
	
	void NotifyUser(const FString& NotificationTitle, const FString& NotificationMessage, float ExpireDuration = 2);
	
	void RefreshLevelsList(bool bForceUpdate);
	
	void RefreshWorldStats(bool bForceUpdate);
	
	/** Utils function to generate a SExpandableArea for the world stats */
	TSharedRef<SExpandableArea> GenerateWorldStatsEntry_Area(const ULevel* InLevel, TSharedRef<SWidget> HeaderWidget, TSharedRef<SWidget> BodyWidget);
	
	FMargin GenerateWorldStatsEntry_EntryPadding(int32 Depth);
	
	TSharedRef<SWidget> GenerateWorldStatsTextBlock(const FString& TitleText, const FString& ValueText);
	
	TSharedRef<SWidget> GenerateWorldStatsTextBlock(const FString& TitleText, const FString& ValueText, const FString& TitleToolTipText);
	
	TSharedRef<SWidget> GenerateWorldStatsTextBlockNoValueWithColor(const FString& TitleText, FColor TitleColor, const FString& TitleToolTipText);
	
	TSharedRef<SWidget> GenerateWorldStatsTextBlockWithColor(const FString& TitleText, FColor TitleColor, const FString& ValueText, const FString& TitleToolTipText);
	
	template <typename... Types>
	FText PrintfToText(UE::Core::TCheckedFormatString<TCHAR, Types...> Fmt, Types... Args)
	{
		return FText::FromString(FString::Printf(Fmt, Args...));
	}
	
	template <typename... Types>
	FString Printf(UE::Core::TCheckedFormatString<TCHAR, Types...> Fmt, Types... Args)
	{
		return FString::Printf(Fmt, Args...);
	}
};

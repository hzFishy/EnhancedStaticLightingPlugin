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
	FDelegateHandle OnCPULightingBuildEndedHandle;
	FDelegateHandle OnGPULightingBuildEndedHandle;
	
	TSharedPtr<FTabManager> TabManager;
	TSharedPtr<FTabManager::FLayout> TabManagerLayout;
	
	TSharedPtr<STextBlock> WorldStatsTextBlock;
	TSharedPtr<SListView<ULevel*>> WorldLevelsTableRow;
	TSharedPtr<SCheckBox> DebugDrawAffectingChainFromSelectedLights_AppenDrawCheckBox;
	TSharedPtr<SCheckBox> DebugDrawAffectingChainFromSelectedPrimitives_AppenDrawCheckBox;
	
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
	TSharedRef<SDockTab> GenerateGlobalLevelTab(const FSpawnTabArgs& Args);
	
	TSharedRef<SDockTab> GenerateDetailsTab(const FSpawnTabArgs& Args);
	
	TSharedRef<SDockTab> GenerateInvalidationTab(const FSpawnTabArgs& Args);
	
	TSharedRef<ITableRow> GenerateGlobalWorldStatsLevelItemRow(ULevel* LevelItem, const TSharedRef<STableViewBase>& OwnerTable);
	
	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
protected:
	void InvalidateAllLevelsLightingBakedData();
	
	void InvalidateAllVisibleLevelsLightingBakedData();
	
	void InvalidateSelectedLevelsLightingBakedData();
	
	void DebugDrawAffectingChain_FromSelectedLights();
	
	void DebugDrawAffectingChain_FromSelectedPrimitives();
	
	void ClearLatestDebugDrawAffectingChain();
	
	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
protected:
	void OnLoadedWorldChanged(UWorld* NewWorld);
	
	void OnWorldUnload(UWorld* OldWorld);
	
	void OnLevelsChanged();
	
	void OnAllLevelsChanged();
	
	void OnInvalidatedLevelBakedData();
	
	void OnCPULightingBuildEnded();
	
	void OnGPULightingBuildEnded();
	
	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
protected:
	UWorld* GetWorld() const;
	
	void NotifyUser(const FString& NotificationTitle, const FString& NotificationMessage, float ExpireDuration = 2);
	
	void RefreshLevelsList();
	
	void RefreshWorldStats();

	/** Utils function to generate a SExpandableArea for the world stats */
	TSharedRef<SExpandableArea> GenerateGlobalWorldStatsEntry_Area(const ULevel* InLevel, TSharedRef<SWidget> HeaderWidget, TSharedRef<SWidget> BodyWidget);
	
	FMargin GenerateGlobalWorldStatsEntry_EntryPadding(int32 Depth);
	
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

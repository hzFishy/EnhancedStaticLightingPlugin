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
	FDelegateHandle OnLightingBuildEndedHandle;
	
	TSharedPtr<FTabManager> TabManager;
	TSharedPtr<FTabManager::FLayout> TabManagerLayout;
	
	TSharedPtr<STextBlock> WorldStatsTextBlock;
	TSharedPtr<SListView<ULevel*>> WorldLevelsTableRow;
	
	TArray<ULevel*> LevelArrayCopy;
	
	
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
	
	TSharedRef<SDockTab> GenerateInvalidationTab(const FSpawnTabArgs& Args);
	
	TSharedRef<ITableRow> GenerateGlobalWorldStatsLevelItemRow(ULevel* LevelItem, const TSharedRef<STableViewBase>& OwnerTable);
	
	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
protected:
	void InvalidateAllLevelsLightingBakedData();
	
	void InvalidateAllVisibleLevelsLightingBakedData();
	
	void InvalidateSelectedLevelsLightingBakedData();
	
	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
protected:
	void OnLoadedWorldChanged(UWorld* NewWorld);
	
	void OnWorldUnload(UWorld* OldWorld);
	
	void OnLevelsChanged();
	
	void OnAllLevelsChanged();
	
	void OnInvalidatedLevelBakedData();
	
	void OnLightingBuildEnded();
	
	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
protected:
	UWorld* GetWorld() const;
	
	EAppReturnType::Type OpenDefaultWarningDialogWindow(const FString& MsgText, EAppMsgType::Type MsgType = EAppMsgType::Ok, const FString& WindowTitle = "Warning");
	
	EAppReturnType::Type OpenDialogWindow(EAppMsgCategory MsgCategory, EAppMsgType::Type MsgType, const FString& MsgText, const FString& WindowTitle = "Info");
	
	void RefreshLevelsList();
	
	void RefreshWorldStats();
};

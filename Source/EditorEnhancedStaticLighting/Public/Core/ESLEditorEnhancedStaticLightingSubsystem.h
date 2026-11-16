// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "EditorSubsystem.h"
#include "ESLEditorEnhancedStaticLightingSubsystem.generated.h"
class SESLEditorEnhancedStaticLightingDashboard;


DECLARE_MULTICAST_DELEGATE_OneParam(FESLOnLoadedWorldChanged, 
	UWorld* /*World*/
);

DECLARE_MULTICAST_DELEGATE_OneParam(FESLOnWorldUnload, 
	UWorld* /*World*/
);

DECLARE_MULTICAST_DELEGATE(FESLOnInvalidatedData);
DECLARE_MULTICAST_DELEGATE(FESLOnLightingBuildEnded);


UCLASS(DisplayName="Editor Enhanced Static Lighting Subsystem")
class EDITORENHANCEDSTATICLIGHTING_API UESLEditorEnhancedStaticLightingSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()
	
	
	/*----------------------------------------------------------------------------
		Properties
	----------------------------------------------------------------------------*/
public:
	FESLOnLoadedWorldChanged OnLoadedWorldChangedDelegate;
	FESLOnWorldUnload OnWorldUnloadDelegate;
	FESLOnInvalidatedData OnInvalidatedDataDelegate;
	FESLOnLightingBuildEnded OnLightingBuildEndedDelegate;
	
protected:
	TWeakObjectPtr<UWorld> CurrentWorld;
	
	FDelegateHandle OnMapLoadHandle;
	FDelegateHandle OnMapOpenedHandle;
	FDelegateHandle OnActorSpawnedHandle;
	FDelegateHandle OnEndObjectMovementHandle;
	FDelegateHandle OnLightingBuildFailedHandle;
	FDelegateHandle OnLightingBuildSucceededHandle;
	
	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
public:
	UESLEditorEnhancedStaticLightingSubsystem();
	
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	
	virtual void Deinitialize() override;
	
	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
public:
	bool DoesLevelHaveLightingBakedData(const ULevel* Level);
	
	bool DoesAnyLevelHaveLightingBakedDataInCurrentWorld();
	
	void InvalidateAllLevelsLightingBakedData();
	
	void InvalidateAllVisibleLevelsLightingBakedData();
	
	void InvalidateSpecificLevelsLightingBakedData(const TArray<ULevel*>& Levels);
	
	UWorld* GetCurrentWorld() const;
	
protected:
	void GatherBuildDataResourcesToKeep(const ULevel* InLevel, ULevel* LightingScenario, TSet<FGuid>& BuildDataResourcesToKeep);

	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
protected:
	void OnMapLoad(const FString& String, FCanLoadMap& CanLoadMap);
	
	void OnMapOpened(const FString& Filename, bool bAsTemplate);
	
	void OnActorSpawned(AActor* Actor);
	
	void OnEndObjectMovement(UObject& Object);
	
	void OnLightingBuildFailed();
	
	void OnLightingBuildSucceeded();
};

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
	FESLOnLightingBuildEnded OnCPULightingBuildEndedDelegate;
	FESLOnLightingBuildEnded OnGPULightingBuildEndedDelegate;
	
protected:
	TWeakObjectPtr<UWorld> CurrentWorld;
	
	FDelegateHandle OnMapLoadHandle;
	FDelegateHandle OnMapOpenedHandle;
	FDelegateHandle OnActorSpawnedHandle;
	FDelegateHandle OnEndObjectMovementHandle;
	FDelegateHandle OnCPULightingBuildFailedHandle;
	FDelegateHandle OnCPULightingBuildSucceededHandle;
	FDelegateHandle OnGPULightingBuildEndedHandle;
	
	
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
	void InvalidateAllLevelsLightingBakedData(bool bDeleteRegistry);
	
	void InvalidateAllVisibleLevelsLightingBakedData(bool bDeleteRegistry);
	
	void InvalidateSpecificLevelsLightingBakedData(const TArray<ULevel*>& Levels, bool bDeleteRegistry);
	
	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
public:
	UWorld* GetCurrentWorld() const;
	
	bool DoesLevelHaveLightingBakedData(const ULevel* Level);
	
	bool DoesAnyLevelHaveLightingBakedDataInCurrentWorld();
	
	void GatherBuildDataResourcesToKeep(const ULevel* InLevel, ULevel* LightingScenario, TSet<FGuid>& BuildDataResourcesToKeep);

	bool DeleteMapBuildDataRegistryForLevel(ULevel* Level);
	
	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
protected:
	void OnMapLoad(const FString& String, FCanLoadMap& CanLoadMap);
	
	void OnMapOpened(const FString& Filename, bool bAsTemplate);
	
	void OnActorSpawned(AActor* Actor);
	
	void OnEndObjectMovement(UObject& Object);
	
	void OnCPULightingBuildFailed();
	
	void OnCPULightingBuildSucceeded();
	
	void OnGPULightingBuildEnded();
};

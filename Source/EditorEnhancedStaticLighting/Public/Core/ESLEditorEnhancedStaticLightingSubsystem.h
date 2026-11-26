// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "EditorSubsystem.h"
#include "ESLEditorEnhancedStaticLightingSubsystem.generated.h"
class UESLEditorEnhancedStaticLightingSettings;
class SESLEditorEnhancedStaticLightingDashboard;


namespace ESL::Editor
{
	struct FESLAffectingChainQuery_Input
	{
		TArray<ULevel*> ConsideredLevels;

		/** Components at the root of our query */
		TArray<USceneComponent*> RootSceneComponents;
		
		/** All primitive components in the considered levels with valid baked data, RootSceneComponents are not included */
		TSet<UPrimitiveComponent*> AllPrimitives;
		
		/** All light components in the considered levels with valid baked data, RootSceneComponents are not included */
		TSet<ULightComponent*> AllLights;
		
		bool IsValid() const
		{
			return !ConsideredLevels.IsEmpty() && !RootSceneComponents.IsEmpty();
		}
		
		bool HasAnyLevelLightingBakedData() const
		{
			return !AllPrimitives.IsEmpty() || !AllLights.IsEmpty();
		}
	};
	
	struct FESLAffectingChainQuery_Cache
	{
		TSet<UPrimitiveComponent*> ProcessedAffectedPrimitives;
		TSet<ULightComponent*> ProcessedAffectingLights;
	};
	
	struct FESLAffectingChainQuery_Output
	{
		
		/** 
		 * All previously baked primitive components affected by baked lights in the level, RootSceneComponents is included.
		 */
		TSet<UPrimitiveComponent*> AffectedPrimitives;
		
		/** 
		 * All previously baked light components affecting baked primitives in the level, RootSceneComponents is included.
		 * 
		 * Paired with the primitives they affect.
		 */
		TMap<ULightComponent*, TArray<UPrimitiveComponent*>> AffectingLights;
	};
	
	struct FESLAffectingChainQuery
	{
		FESLAffectingChainQuery_Input InputData;
		FESLAffectingChainQuery_Cache CacheData;
		FESLAffectingChainQuery_Output OutputData;
	};
}


DECLARE_MULTICAST_DELEGATE_OneParam(FESLOnLoadedWorldChanged, 
	UWorld* /*World*/
);

DECLARE_MULTICAST_DELEGATE_OneParam(FESLOnWorldUnload, 
	UWorld* /*World*/
);

DECLARE_MULTICAST_DELEGATE(FESLOnInvalidatedData);
DECLARE_MULTICAST_DELEGATE(FESLOnLightingBuildStarted);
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
	FESLOnLightingBuildEnded OnLightingBuildStartedDelegate;
	FESLOnLightingBuildEnded OnCPULightingBuildEndedDelegate;
	FESLOnLightingBuildEnded OnGPULightingBuildEndedDelegate;
	
protected:
	TWeakObjectPtr<UWorld> CurrentWorld;
	UPROPERTY() TObjectPtr<const UESLEditorEnhancedStaticLightingSettings> EditorEnhancedStaticLightingSettings;
	
	FDelegateHandle OnMapLoadHandle;
	FDelegateHandle OnMapOpenedHandle;
	FDelegateHandle OnActorSpawnedHandle;
	FDelegateHandle OnEndObjectMovementHandle;
	FDelegateHandle OnCPULightingBuildFailedHandle;
	FDelegateHandle OnCPULightingBuildSucceededHandle;
	FDelegateHandle OnCPULightingBuildStartedHandle;
	FDelegateHandle OnGPULightingBuildEndedHandle;
	
	uint32 LatestDebugDrawAffectingChainBatchId;
	
	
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

	void DebugDrawAffectingChain_FromSelectedLights(bool bAppendDraw);
	
	void DebugDrawAffectingChain_FromSelectedPrimitives(bool bAppendDraw);
	
	uint32 DebugDrawAffectingChain_FromLightComponents(const TArray<ULevel*>& Levels, const TArray<ULightComponent*>& LightComponents, bool bAppendDraw);
	
	uint32 DebugDrawAffectingChain_FromPrimitivesComponents(const TArray<ULevel*>& Levels, const TArray<UPrimitiveComponent*>& PrimitiveComponents, bool bAppendDraw);
	
	void ClearLatestDebugDrawAffectingChain();
	
	bool IsLatestDebugDrawAffectingChainValid() const;
	
protected:
	void RegisterActorColorations();
	
	void UnRegisterActorColorations();
	
	
	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
public:
	UWorld* GetCurrentWorld() const;
	
	bool DoesLevelHaveLightingBakedData(const ULevel* Level);
	
	bool DoesAnyLevelHaveLightingBakedDataInCurrentWorld();
	
	void GatherBuildDataResourcesToKeep(const ULevel* InLevel, ULevel* LightingScenario, TSet<FGuid>& BuildDataResourcesToKeep);
	
	bool DeleteMapBuildDataRegistryForLevel(ULevel* Level);
	
	/** 
	 * From a given light:
	 * - 0) clear its lighting baked data.
	 * - 1) clear all lighting baked data for any primitive affected by this light.
	 * - 2) repeat step 0, 1 and 2 for all lights affecting the cleared primitives.
	 * 
	 * We have to do this recursive pattern because baked lights on a mesh are merged so we cannot clear the baked texture for only 1 affecting light.
	 */
	// TODO: impl
	//void ClearLightDataAdvanced_FromLightComponent(ULightComponentBase* LightComponent, TSet<FGuid>& BuildDataResourcesToKeep) const;
	
	/** 
	 * From a given primitive:
	 * - 0) clear its lighting baked data.
	 * - 1) clear all lighting baked data for any lights affecting this primitive.
	 * - 2) repeat step 0, 1 and 2 for all primitives affected by the cleared lights.
	 * 
	 * We have to do this recursive pattern because baked lights on a mesh are merged so we cannot clear the baked texture for only 1 affecting light.
	 */
	// TODO: impl
	//void ClearLightDataAdvanced_FromPrimitiveComponent(UPrimitiveComponent* PrimitiveComponent, TSet<FGuid>& BuildDataResourcesToKeep) const;
	
	
	void GetBakedLightDataChain_FromLightComponents(const TArray<ULightComponent*>& SourceLightComponents, ESL::Editor::FESLAffectingChainQuery& AffectingChainQuery) const;
	
	void GetBakedLightDataChain_FromPrimitiveComponent(TArray<UPrimitiveComponent*> SourcePrimitiveComponents, ESL::Editor::FESLAffectingChainQuery& AffectingChainQuery) const;
	
	template <std::derived_from<USceneComponent> ComponentType>
	void PrepareQueryBakedLightDataChain(const TArray<ULevel*>& Levels, const TArray<ComponentType*>& RootComponents, ESL::Editor::FESLAffectingChainQuery& AffectingChainQuery) const;
	
	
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
	
	void OnCPULightingBuildStarted();
};

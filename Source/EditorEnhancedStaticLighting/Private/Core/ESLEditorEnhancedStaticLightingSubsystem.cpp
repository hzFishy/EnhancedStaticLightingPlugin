// By hzFishy - 2026 - Do whatever you want with it.


#include "Core//ESLEditorEnhancedStaticLightingSubsystem.h"
#include "WorkspaceMenuStructure.h"
#include "WorkspaceMenuStructureModule.h"
#include "Components/LightComponent.h"
#include "Components/ReflectionCaptureComponent.h"
#include "Core/ESLEditorEnhancedStaticLightingDashboard.h"
#include "Engine/MapBuildDataRegistry.h"


	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
UESLEditorEnhancedStaticLightingSubsystem::UESLEditorEnhancedStaticLightingSubsystem()
{}

void UESLEditorEnhancedStaticLightingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	
	// listen for level loads
	OnMapLoadHandle = FEditorDelegates::OnMapLoad.AddUObject(this, &ThisClass::OnMapLoad);
	OnMapOpenedHandle = FEditorDelegates::OnMapOpened.AddUObject(this, &ThisClass::OnMapOpened);
	
	// listen for mesh invalidation
	// listen for light invalidation
	OnEndObjectMovementHandle = GEditor->OnEndObjectMovement().AddUObject(this, &ThisClass::OnEndObjectMovement);
	
	OnLightingBuildFailedHandle = FEditorDelegates::OnLightingBuildFailed.AddUObject(this, &ThisClass::OnLightingBuildFailed);
	OnLightingBuildSucceededHandle = FEditorDelegates::OnLightingBuildSucceeded.AddUObject(this, &ThisClass::OnLightingBuildSucceeded);
}

void UESLEditorEnhancedStaticLightingSubsystem::Deinitialize()
{
	Super::Deinitialize();
	
	CurrentWorld.Reset();
	
	FEditorDelegates::OnMapLoad.Remove(OnMapLoadHandle);
	FEditorDelegates::OnMapOpened.Remove(OnMapOpenedHandle);
	
	if (auto* World = GetValid(CurrentWorld.Get()))
	{
		World->RemoveOnActorSpawnedHandler(OnActorSpawnedHandle);
	}
	
	GEditor->OnEndObjectMovement().Remove(OnEndObjectMovementHandle);
	
	FEditorDelegates::OnLightingBuildFailed.Remove(OnLightingBuildFailedHandle);
	FEditorDelegates::OnLightingBuildSucceeded.Remove(OnLightingBuildSucceededHandle);
}

	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
bool UESLEditorEnhancedStaticLightingSubsystem::DoesLevelHaveLightingBakedData(const ULevel* Level)
{
	check(IsValid(Level))
	return IsValid(Level->MapBuildData.Get()) && Level->MapBuildData->IsLightingValid(CurrentWorld->GetFeatureLevel());
}

bool UESLEditorEnhancedStaticLightingSubsystem::DoesAnyLevelHaveLightingBakedDataInCurrentWorld()
{
	UWorld* World = CurrentWorld.Get();
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); ++LevelIndex)
	{
		auto* Level = World->GetLevel(LevelIndex);
		if (IsValid(Level))
		{
			if (IsValid(Level->MapBuildData.Get()) && Level->MapBuildData->IsLightingValid(CurrentWorld->GetFeatureLevel()))
			{
				return true;
			}
		}
	}
	
	return false;
}

void UESLEditorEnhancedStaticLightingSubsystem::InvalidateAllLevelsLightingBakedData()
{
	UWorld* World = CurrentWorld.Get();
	
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); ++LevelIndex)
	{
		auto* Level = World->GetLevel(LevelIndex);
		if (IsValid(Level))
		{
			// Invalidate static lighting for normal levels and all lighting scenarios
			Level->ReleaseRenderingResources();

			if (Level->MapBuildData)
			{
				Level->MapBuildData->InvalidateStaticLighting(World, true, nullptr);
			}
		}
	}
	
	OnInvalidatedDataDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::InvalidateAllVisibleLevelsLightingBakedData()
{
	UWorld* World = CurrentWorld.Get();
	ULevel* LightingScenario = World->GetActiveLightingScenario();
	TSet<FGuid> BuildDataResourcesToKeep;
	
	// fill BuildDataResourcesToKeep
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); LevelIndex++)
	{
		ULevel* Level = World->GetLevel(LevelIndex);
		
		if (IsValid(Level))
		{
			// Do not touch invisible, normal levels
			if (!Level->bIsVisible && !Level->bIsLightingScenario)
			{
				GatherBuildDataResourcesToKeep(Level, LightingScenario, BuildDataResourcesToKeep);
			}
		}
	}
	
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); ++LevelIndex)
	{
		auto* Level = World->GetLevel(LevelIndex);
		if (IsValid(Level))
		{
			// Invalidate static lighting for normal visible levels, and the current lighting scenario
			// Since the current lighting scenario can contain build data for invisible normal levels, use BuildDataResourcesToKeep
			if (Level->bIsVisible && (!Level->bIsLightingScenario || Level == LightingScenario))
			{
				Level->ReleaseRenderingResources();

				if (Level->MapBuildData)
				{
					Level->MapBuildData->InvalidateStaticLighting(World, true, &BuildDataResourcesToKeep);
				}
			}
		}
	}
	
	OnInvalidatedDataDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::InvalidateSpecificLevelsLightingBakedData(const TArray<ULevel*>& Levels)
{
	UWorld* World = CurrentWorld.Get();
	ULevel* LightingScenario = World->GetActiveLightingScenario();
	TSet<FGuid> BuildDataResourcesToKeep;
	
	// fill BuildDataResourcesToKeep
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); LevelIndex++)
	{
		ULevel* Level = World->GetLevel(LevelIndex);
		
		if (IsValid(Level))
		{
			if (!Levels.Contains(Level))
			{
				GatherBuildDataResourcesToKeep(Level, LightingScenario, BuildDataResourcesToKeep);
			}
		}
	}
	
	for (int32 LevelIndex = 0; LevelIndex < World->GetNumLevels(); ++LevelIndex)
	{
		auto* Level = World->GetLevel(LevelIndex);
		if (IsValid(Level))
		{
			if (Levels.Contains(Level) && (!Level->bIsLightingScenario || Level == LightingScenario))
			{
				Level->ReleaseRenderingResources();

				if (Level->MapBuildData)
				{
					Level->MapBuildData->InvalidateStaticLighting(World, true, &BuildDataResourcesToKeep);
				}
			}
		}
	}
	
	OnInvalidatedDataDelegate.Broadcast();
}

UWorld* UESLEditorEnhancedStaticLightingSubsystem::GetCurrentWorld() const
{
	return CurrentWorld.Get();
}

void UESLEditorEnhancedStaticLightingSubsystem::GatherBuildDataResourcesToKeep(const ULevel* InLevel, ULevel* LightingScenario, TSet<FGuid>& BuildDataResourcesToKeep)
{
	// This is only required is using a lighting scenario, otherwise the build data is saved within the level itself and follows it's inclusion in the lighting build.
	if (InLevel && LightingScenario)
	{
		BuildDataResourcesToKeep.Add(InLevel->LevelBuildDataId);

		for (const AActor* Actor : InLevel->Actors)
		{
			if (!Actor) // Skip null actors
			{
				continue;
			}

			for (const UActorComponent* Component : Actor->GetComponents())
			{
				if (!Component) // Skip null components
				{
					continue;
				}

				const UPrimitiveComponent* PrimitiveComponent = Cast<UPrimitiveComponent>(Component);
				if (PrimitiveComponent)
				{
					PrimitiveComponent->AddMapBuildDataGUIDs(BuildDataResourcesToKeep);
					continue;
				}

				const ULightComponent* LightComponent = Cast<ULightComponent>(Component);
				if (LightComponent)
				{
					BuildDataResourcesToKeep.Add(LightComponent->LightGuid);
					continue;
				}

				const UReflectionCaptureComponent* ReflectionCaptureComponent = Cast<UReflectionCaptureComponent>(Component);
				if (ReflectionCaptureComponent)
				{
					BuildDataResourcesToKeep.Add(ReflectionCaptureComponent->MapBuildDataId);
					continue;
				}
			}
		}
	}
}

	
	/*----------------------------------------------------------------------------
		Callbacks
	----------------------------------------------------------------------------*/
void UESLEditorEnhancedStaticLightingSubsystem::OnMapLoad(const FString& String, FCanLoadMap& CanLoadMap)
{
	// unregister delegates from the current loaded world
	
	UWorld* World = GWorld->GetWorld();
	
	if (IsValid(World))
	{
		World->RemoveOnActorSpawnedHandler(OnActorSpawnedHandle);
		OnWorldUnloadDelegate.Broadcast(World);
	}
}

void UESLEditorEnhancedStaticLightingSubsystem::OnMapOpened(const FString& Filename, bool bAsTemplate)
{
	if (bAsTemplate) { return; }
	
	UWorld* World = GWorld->GetWorld();
	
	if (IsValid(World))
	{
		CurrentWorld = World;
		OnActorSpawnedHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &ThisClass::OnActorSpawned));
		OnLoadedWorldChangedDelegate.Broadcast(World);
	}
}

void UESLEditorEnhancedStaticLightingSubsystem::OnActorSpawned(AActor* Actor)
{
	// check what we are spawning
	// if we spawn a static mesh we should check if any sttaic lights is overlapping it
	// if its a light we need to check if ny mesh can be affected
}

void UESLEditorEnhancedStaticLightingSubsystem::OnEndObjectMovement(UObject& Object)
{
	if (GWorld->IsGameWorld()) { return; }
	
	if (auto* StaticMeshComponent = Cast<UStaticMeshComponent>(&Object))
	{
		if (StaticMeshComponent->GetVisibleFlag() && StaticMeshComponent->HasStaticLighting())
		{
			//StaticMeshComponent->InvalidateLightingCache();
		}
	}
	else if (auto* LightComponent = Cast<ULightComponent>(&Object))
	{
		if (LightComponent->bAffectsWorld && LightComponent->HasStaticLighting())
		{
			//LightComponent->InvalidateLightingCache();
		}
	}
}

void UESLEditorEnhancedStaticLightingSubsystem::OnLightingBuildFailed()
{
	OnLightingBuildEndedDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::OnLightingBuildSucceeded()
{
	OnLightingBuildEndedDelegate.Broadcast();
}

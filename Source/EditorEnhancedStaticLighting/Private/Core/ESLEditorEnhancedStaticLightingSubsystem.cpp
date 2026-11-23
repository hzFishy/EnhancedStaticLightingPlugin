// By hzFishy - 2026 - Do whatever you want with it.


#include "Core//ESLEditorEnhancedStaticLightingSubsystem.h"

#include "ComponentRecreateRenderStateContext.h"
#include "GPULightmassSettings.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/LightComponent.h"
#include "Components/ReflectionCaptureComponent.h"
#include "Core/ESLEditorUtils.h"
#include "Engine/MapBuildDataRegistry.h"
#include "Rendering/StaticLightingSystemInterface.h"
#include "Subsystems/EditorAssetSubsystem.h"

	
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
	
	OnEndObjectMovementHandle = GEditor->OnEndObjectMovement().AddUObject(this, &ThisClass::OnEndObjectMovement);
	
	OnCPULightingBuildFailedHandle = FEditorDelegates::OnLightingBuildFailed.AddUObject(this, &ThisClass::OnCPULightingBuildFailed);
	OnCPULightingBuildSucceededHandle = FEditorDelegates::OnLightingBuildSucceeded.AddUObject(this, &ThisClass::OnCPULightingBuildSucceeded);
	
	// listen for mesh invalidation and light invalidation
	FStaticLightingSystemInterface::OnPrimitiveComponentUnregistered.AddLambda([this] (UPrimitiveComponent* PrimitiveComponent)
	{
		if (!GetWorld()->ContainsActor(PrimitiveComponent->GetOwner())) { return; }
		UE_LOGFMT(LogTemp, Warning, "Unregister prim: {0}", PrimitiveComponent->GetOwner()->GetActorLabel());
	});
	FStaticLightingSystemInterface::OnPrimitiveComponentRegistered.AddLambda([this] (UPrimitiveComponent* PrimitiveComponent)
	{
		if (!GetWorld()->ContainsActor(PrimitiveComponent->GetOwner())) { return; }
		UE_LOGFMT(LogTemp, Warning, "Register prim: {0}", PrimitiveComponent->GetOwner()->GetActorLabel());
	});
	FStaticLightingSystemInterface::OnLightComponentRegistered.AddLambda([this] (ULightComponentBase* LightComponentBase)
	{
		if (!GetWorld()->ContainsActor(LightComponentBase->GetOwner())) { return; }
		UE_LOGFMT(LogTemp, Warning, "Register light: {0}", LightComponentBase->GetOwner()->GetActorLabel());
	});
	FStaticLightingSystemInterface::OnLightComponentUnregistered.AddLambda([this] (ULightComponentBase* LightComponentBase)
	{
		if (!GetWorld()->ContainsActor(LightComponentBase->GetOwner())) { return; }
		UE_LOGFMT(LogTemp, Warning, "Unregister light: {0}", LightComponentBase->GetOwner()->GetActorLabel());
	});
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
	
	FEditorDelegates::OnLightingBuildFailed.Remove(OnCPULightingBuildFailedHandle);
	FEditorDelegates::OnLightingBuildSucceeded.Remove(OnCPULightingBuildSucceededHandle);
}

	
	/*----------------------------------------------------------------------------
		Core
	----------------------------------------------------------------------------*/
void UESLEditorEnhancedStaticLightingSubsystem::InvalidateAllLevelsLightingBakedData(bool bDeleteRegistry)
{
	FGlobalComponentRecreateRenderStateContext RecreateContext;
	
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
				Level->MapBuildData->InvalidateStaticLighting(World, false, nullptr);
				
				if (bDeleteRegistry)
				{
					if (DeleteMapBuildDataRegistryForLevel(Level))
					{
						Level->MapBuildData = nullptr;
					}
				}
			}
		}
	}
	
	OnInvalidatedDataDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::InvalidateAllVisibleLevelsLightingBakedData(bool bDeleteRegistry)
{
	FGlobalComponentRecreateRenderStateContext RecreateContext;
	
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
					Level->MapBuildData->InvalidateStaticLighting(World, false, &BuildDataResourcesToKeep);
					
					if (bDeleteRegistry)
					{
						// we shouldnt delete the asset if there was any kept resources
						if (ESL::Editor::Utils::GetMeshBuilDataNum(Level->MapBuildData.Get()) > 0 || ESL::Editor::Utils::GetLightBuilDataNum(Level->MapBuildData.Get()) > 0)
						{
							// ask if we should still delete asset
							EAppReturnType::Type Response = ESL::Editor::Utils::OpenDialogWindow(
								EAppMsgCategory::Warning, 
								EAppMsgType::YesNo, 
								FString::Printf(TEXT("The Map Build Data Registry (%s) you are trying to delete still contains data after invalidation.\n\nAre you sure you want to delete it?"),
									*Level->MapBuildData->GetName()),
								"Warning"
							);
							
							if (Response == EAppReturnType::No)
							{
								continue;
							}
						}
						
						if (DeleteMapBuildDataRegistryForLevel(Level))
						{
							Level->MapBuildData = nullptr;
						}
					}
				}
			}
		}
	}
	
	OnInvalidatedDataDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::InvalidateSpecificLevelsLightingBakedData(const TArray<ULevel*>& Levels, bool bDeleteRegistry)
{
	FGlobalComponentRecreateRenderStateContext RecreateContext;
	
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
					Level->MapBuildData->InvalidateStaticLighting(World, false, &BuildDataResourcesToKeep);
					
					if (bDeleteRegistry)
					{
						// we shouldnt delete the asset if there was any kept resources
						if (ESL::Editor::Utils::GetMeshBuilDataNum(Level->MapBuildData.Get()) > 0 || ESL::Editor::Utils::GetLightBuilDataNum(Level->MapBuildData.Get()) > 0)
						{
							// ask if we should still delete asset
							EAppReturnType::Type Response = ESL::Editor::Utils::OpenDialogWindow(
								EAppMsgCategory::Warning, 
								EAppMsgType::YesNo, 
								FString::Printf(TEXT("The Map Build Data Registry (%s) you are trying to delete still contains data after invalidation.\n\nAre you sure you want to delete it?"),
									*Level->MapBuildData->GetName()),
								"Warning"
							);
							
							if (Response == EAppReturnType::No)
							{
								continue;
							}
						}
						
						if (DeleteMapBuildDataRegistryForLevel(Level))
						{
							Level->MapBuildData = nullptr;
						}
					}
				}
			}
		}
	}
	
	OnInvalidatedDataDelegate.Broadcast();
}

	
	/*----------------------------------------------------------------------------
		Utils
	----------------------------------------------------------------------------*/
UWorld* UESLEditorEnhancedStaticLightingSubsystem::GetCurrentWorld() const
{
	return CurrentWorld.Get();
}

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

bool UESLEditorEnhancedStaticLightingSubsystem::DeleteMapBuildDataRegistryForLevel(ULevel* Level)
{
	check(IsValid(Level) && IsValid(Level->MapBuildData.Get()))
	
	const FString AssetPath = Level->MapBuildData->GetPathName();
	
	IAssetRegistry& AssetRegistry = FModuleManager::GetModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	FAssetData AssetData = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(AssetPath));
	
	UEditorAssetSubsystem* EditorAssetSubsystem = GEditor->GetEditorSubsystem<UEditorAssetSubsystem>();
	
	if (AssetData.IsAssetLoaded())
	{
		if (EditorAssetSubsystem->DeleteLoadedAsset(AssetData.GetAsset()))
		{
			return true;
		}
	}
	else
	{
		if (EditorAssetSubsystem->DeleteAsset(AssetPath))
		{
			return true;
		}
	}
	
	return false;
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
		World->GetSubsystem<UGPULightmassSubsystem>()->OnLightBuildEnded().Remove(OnGPULightingBuildEndedHandle);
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
		OnGPULightingBuildEndedHandle = World->GetSubsystem<UGPULightmassSubsystem>()->OnLightBuildEnded().AddUObject(this, &ThisClass::OnGPULightingBuildEnded);
		OnLoadedWorldChangedDelegate.Broadcast(World);
	}
}

void UESLEditorEnhancedStaticLightingSubsystem::OnActorSpawned(AActor* Actor)
{
	// check what we are spawning
	// if we spawn a static mesh we should check if any static lights is overlapping it
	// if its a light we need to check if ny mesh can be affected
}

void UESLEditorEnhancedStaticLightingSubsystem::OnEndObjectMovement(UObject& Object)
{
	UWorld* World = GetCurrentWorld();
	if (World->IsGameWorld()) { return; }
	
	AActor* Actor = Cast<AActor>(&Object);
	if (!IsValid(Actor)) { return; }
	
	if (!World->ContainsActor(Actor)) { return; }
	
	TInlineComponentArray<USceneComponent*> SceneComponents;
	Actor->GetComponents<USceneComponent>(SceneComponents);
	if (SceneComponents.IsEmpty()) { return; }
	
	for (USceneComponent* PrimitiveComponent : SceneComponents)
	{
		if (auto* StaticMeshComponent = Cast<UStaticMeshComponent>(PrimitiveComponent))
		{
			if (StaticMeshComponent->IsVisible() && StaticMeshComponent->HasStaticLighting())
			{
				// TODO: proper clear
				StaticMeshComponent->InvalidateLightingCacheDetailed(true, true);
			}
		}
		else if (auto* LightComponent = Cast<ULightComponent>(PrimitiveComponent))
		{
			if (LightComponent->bAffectsWorld && LightComponent->IsVisible() && LightComponent->HasStaticLighting())
			{
				// TODO: proper clear
				LightComponent->InvalidateLightingCacheDetailed(true, true);
			}
		}
	}
}

void UESLEditorEnhancedStaticLightingSubsystem::OnCPULightingBuildFailed()
{
	OnCPULightingBuildEndedDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::OnCPULightingBuildSucceeded()
{
	OnCPULightingBuildEndedDelegate.Broadcast();
}

void UESLEditorEnhancedStaticLightingSubsystem::OnGPULightingBuildEnded()
{
	OnGPULightingBuildEndedDelegate.Broadcast();
}

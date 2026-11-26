// By hzFishy - 2026 - Do whatever you want with it.


#include "Core/ESLEditorEnhancedStaticLightingSubsystem.h"
#include "ComponentRecreateRenderStateContext.h"
#include "GPULightmassSettings.h"
#include "Selection.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/LightComponent.h"
#include "Components/ReflectionCaptureComponent.h"
#include "Core/ESLEditorEnhancedStaticLightingSettings.h"
#include "Core/ESLEditorUtils.h"
#include "Engine/MapBuildDataRegistry.h"
#include "Rendering/StaticLightingSystemInterface.h"
#include "Subsystems/EditorAssetSubsystem.h"
#include "ThirdParty/FUDraw.h"
#include "GameFramework/ActorPrimitiveColorHandler.h"
	

namespace ESL::Editor
{
	inline FName ActorColoration_ShowBakedOnlyStaticOnly = "ShowBakedOnlyStaticOnly";
}

	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
UESLEditorEnhancedStaticLightingSubsystem::UESLEditorEnhancedStaticLightingSubsystem():
	LatestDebugDrawAffectingChainBatchId(0)
{}

void UESLEditorEnhancedStaticLightingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	
	EditorEnhancedStaticLightingSettings = GetDefault<UESLEditorEnhancedStaticLightingSettings>();
	
	// listen for level loads
	OnMapLoadHandle = FEditorDelegates::OnMapLoad.AddUObject(this, &ThisClass::OnMapLoad);
	OnMapOpenedHandle = FEditorDelegates::OnMapOpened.AddUObject(this, &ThisClass::OnMapOpened);
	
	OnEndObjectMovementHandle = GEditor->OnEndObjectMovement().AddUObject(this, &ThisClass::OnEndObjectMovement);
	
	OnCPULightingBuildFailedHandle = FEditorDelegates::OnLightingBuildFailed.AddUObject(this, &ThisClass::OnCPULightingBuildFailed);
	OnCPULightingBuildSucceededHandle = FEditorDelegates::OnLightingBuildSucceeded.AddUObject(this, &ThisClass::OnCPULightingBuildSucceeded);
	OnCPULightingBuildStartedHandle = FEditorDelegates::OnLightingBuildStarted.AddUObject(this, &ThisClass::OnCPULightingBuildStarted);
	
	RegisterActorColorations();
	
	// TODO: fix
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
	FEditorDelegates::OnLightingBuildStarted.Remove(OnCPULightingBuildStartedHandle);
	
	UnRegisterActorColorations();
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

void UESLEditorEnhancedStaticLightingSubsystem::DebugDrawAffectingChain_FromSelectedLights(bool bAppendDraw)
{
	TArray<AActor*> SelectedActors;
	GEditor->GetSelectedActors()->GetSelectedObjects(SelectedActors);
	
	TArray<UActorComponent*> SelectedComponents;
	GEditor->GetSelectedComponents()->GetSelectedObjects(SelectedComponents);
	
	if (SelectedActors.IsEmpty() && SelectedComponents.IsEmpty())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No actors with lights or light components are currently selected", EAppMsgType::Ok);
		return;
	}
	
	TArray<ULevel*> ConsideredLevels;
	
	TArray<ULightComponent*> LightComponentFounds;
	LightComponentFounds.Reserve(SelectedActors.Num() + SelectedComponents.Num());
	
	TArray<AActor*> ExcludedSelectedActors;
	ExcludedSelectedActors.Reserve(LightComponentFounds.Num() / 2);
	
	for (auto* SelectedComponent : SelectedComponents)
	{
		if (auto* LightComponent = Cast<ULightComponent>(SelectedComponent))
		{
			LightComponentFounds.AddUnique(LightComponent);
			ConsideredLevels.AddUnique(LightComponent->GetOwner()->GetLevel());
			ExcludedSelectedActors.AddUnique(SelectedComponent->GetOwner());
		}
	}
	
	// ignore selected actor if a component was expecitly selected from it in the editor
	for (auto* SelectedActor : SelectedActors)
	{
		if (ExcludedSelectedActors.Contains(SelectedActor)) { continue; }
		
		TArray<ULightComponent*> ActorLightComponents;
		SelectedActor->GetComponents(ActorLightComponents);
		
		for (ULightComponent* LightComponent : ActorLightComponents)
		{
			LightComponentFounds.AddUnique(LightComponent);
			ConsideredLevels.AddUnique(SelectedActor->GetLevel());
		}
	}
	
	if (LightComponentFounds.IsEmpty())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No actors with lights or light components are currently selected", EAppMsgType::Ok);
		return;
	}
	
	if (!bAppendDraw)
	{
		ClearLatestDebugDrawAffectingChain();
	}
	LatestDebugDrawAffectingChainBatchId = DebugDrawAffectingChain_FromLightComponents(ConsideredLevels, LightComponentFounds, bAppendDraw);
}

void UESLEditorEnhancedStaticLightingSubsystem::DebugDrawAffectingChain_FromSelectedPrimitives(bool bAppendDraw)
{
	TArray<AActor*> SelectedActors;
	GEditor->GetSelectedActors()->GetSelectedObjects(SelectedActors);
	
	TArray<UActorComponent*> SelectedComponents;
	GEditor->GetSelectedComponents()->GetSelectedObjects(SelectedComponents);
	
	if (SelectedActors.IsEmpty() && SelectedComponents.IsEmpty())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No actors with primitives or primitive components are currently selected", EAppMsgType::Ok);
		return;
	}
	
	TArray<ULevel*> ConsideredLevels;
	
	TArray<UPrimitiveComponent*> PrimitiveComponentsFound;
	PrimitiveComponentsFound.Reserve(SelectedActors.Num() + SelectedComponents.Num());

	TArray<AActor*> ExcludedSelectedActors;
	ExcludedSelectedActors.Reserve(PrimitiveComponentsFound.Num() / 2);
	
	for (auto* SelectedComponent : SelectedComponents)
	{
		if (auto* PrimitiveComponent = Cast<UPrimitiveComponent>(SelectedComponent))
		{
			PrimitiveComponentsFound.AddUnique(PrimitiveComponent);
			ConsideredLevels.AddUnique(PrimitiveComponent->GetOwner()->GetLevel());
			ExcludedSelectedActors.AddUnique(SelectedComponent->GetOwner());
		}
	}
	
	for (auto* SelectedActor : SelectedActors)
	{
		if (ExcludedSelectedActors.Contains(SelectedActor)) { continue; }
		
		TArray<UPrimitiveComponent*> ActorPrimitiveComponents;
		SelectedActor->GetComponents(ActorPrimitiveComponents);
		
		for (UPrimitiveComponent* PrimitiveComponent : ActorPrimitiveComponents)
		{
			PrimitiveComponentsFound.AddUnique(PrimitiveComponent);
			ConsideredLevels.AddUnique(SelectedActor->GetLevel());
		}
	}
	
	
	if (PrimitiveComponentsFound.IsEmpty())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No actors with primitives or primitive components are currently selected", EAppMsgType::Ok);
		return;
	}
	
	if (!bAppendDraw)
	{
		ClearLatestDebugDrawAffectingChain();
	}
	LatestDebugDrawAffectingChainBatchId = DebugDrawAffectingChain_FromPrimitivesComponents(ConsideredLevels, PrimitiveComponentsFound, bAppendDraw);
}

uint32 UESLEditorEnhancedStaticLightingSubsystem::DebugDrawAffectingChain_FromLightComponents(const TArray<ULevel*>& Levels, const TArray<ULightComponent*>& LightComponents, bool bAppendDraw)
{
	ESL::Editor::FESLAffectingChainQuery ChainQuery;
	PrepareQueryBakedLightDataChain(Levels, LightComponents, ChainQuery);
	
	if (!ChainQuery.InputData.IsValid())
	{
		if (ChainQuery.InputData.RootSceneComponents.IsEmpty())
		{
			ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No selected components have baked light data", EAppMsgType::Ok);
		}
		
		return 0;
	}
	
	if (!ChainQuery.InputData.HasAnyLevelLightingBakedData())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No selected components have baked light data", EAppMsgType::Ok);
		return 0;
	}
	
	GetBakedLightDataChain_FromLightComponents(LightComponents, ChainQuery);
	
	uint32 NewBatchID = FMath::RandRange(1, TNumericLimits<uint32>::Max());
	
	for (auto* AffectedPrimitive : ChainQuery.OutputData.AffectedPrimitives)
	{
		ESL::Editor::Utils::DetailedPrimitiveComponentDebugDraw(
			AffectedPrimitive, 
			EditorEnhancedStaticLightingSettings->DetailedPrimitiveComponentDebugDrawPointColor, 
			EditorEnhancedStaticLightingSettings->DetailedPrimitiveComponentDebugDrawLineColor, 
			-1, EditorEnhancedStaticLightingSettings->DetailedPrimitiveComponentDebugDrawThickness, 0 , NewBatchID
		);
	}
	
	for (auto& [AffectingLight, AffectedPrimitives] : ChainQuery.OutputData.AffectingLights)
	{
		ESL::Editor::Utils::DetailedLightComponentDebugDraw(
			AffectingLight, 
			EditorEnhancedStaticLightingSettings->DetailedLightComponentDebugDrawColor, 
			-1, EditorEnhancedStaticLightingSettings->DetailedLightComponentDebugDrawThickness, 0, NewBatchID
		);
	}
	
	return NewBatchID;
}

uint32 UESLEditorEnhancedStaticLightingSubsystem::DebugDrawAffectingChain_FromPrimitivesComponents(const TArray<ULevel*>& Levels, const TArray<UPrimitiveComponent*>& PrimitiveComponents, bool bAppendDraw)
{
	ESL::Editor::FESLAffectingChainQuery ChainQuery;
	PrepareQueryBakedLightDataChain(Levels, PrimitiveComponents, ChainQuery);
	
	if (!ChainQuery.InputData.IsValid())
	{
		if (ChainQuery.InputData.RootSceneComponents.IsEmpty())
		{
			ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No selected components have baked light data", EAppMsgType::Ok);
		}
		
		return 0;
	}
	
	if (!ChainQuery.InputData.HasAnyLevelLightingBakedData())
	{
		ESL::Editor::Utils::OpenDefaultWarningDialogWindow("No selected components have baked light data", EAppMsgType::Ok);
		return 0;
	}
	
	GetBakedLightDataChain_FromPrimitiveComponent(PrimitiveComponents, ChainQuery);
	
	uint32 NewBatchID = bAppendDraw ? LatestDebugDrawAffectingChainBatchId : FMath::RandRange(1, TNumericLimits<uint32>::Max());
	
	for (auto* AffectedPrimitive : ChainQuery.OutputData.AffectedPrimitives)
	{
		ESL::Editor::Utils::DetailedPrimitiveComponentDebugDraw(AffectedPrimitive, FColor::Green, FColor::Cyan, -1, 2, 0 , NewBatchID);
	}
	
	for (auto& [AffectingLight, AffectedPrimitives] : ChainQuery.OutputData.AffectingLights)
	{
		ESL::Editor::Utils::DetailedLightComponentDebugDraw(AffectingLight, FColor::Magenta, -1, 1, 0, NewBatchID);
	}
	
	return NewBatchID;
}

void UESLEditorEnhancedStaticLightingSubsystem::ClearLatestDebugDrawAffectingChain()
{
	if (LatestDebugDrawAffectingChainBatchId == 0)
	{
		return;
	}
	
	FU::Draw::ClearDrawDebugGroup(GetCurrentWorld(), LatestDebugDrawAffectingChainBatchId);
	LatestDebugDrawAffectingChainBatchId = 0;
}

bool UESLEditorEnhancedStaticLightingSubsystem::IsLatestDebugDrawAffectingChainValid() const
{
	return LatestDebugDrawAffectingChainBatchId != 0;
}

void UESLEditorEnhancedStaticLightingSubsystem::RegisterActorColorations()
{
#if ENABLE_ACTOR_PRIMITIVE_COLOR_HANDLER
	FActorPrimitiveColorHandler::Get().RegisterPrimitiveColorHandler(
		ESL::Editor::ActorColoration_ShowBakedOnlyStaticOnly,
		INVTEXT("ESL: Show Only Baked Static Primitives"),
		[this] (const UPrimitiveComponent* InPrimitiveComponent) -> FLinearColor 
		{
			FLinearColor OutColor = FLinearColor::Gray;
			
			if (InPrimitiveComponent->IsPrecomputedLightingValid())
			{
				OutColor = FLinearColor::Blue;
			}
			else
			{
				OutColor = FLinearColor::Red;
			}
			
			return OutColor + ESL::Editor::Utils::GetColorVariation();
		},
		[] () {},
		INVTEXT("Colorize primitives to show their baked lighting status. Blue = Baked, Red = Unbaked.")
	);
#endif
}

void UESLEditorEnhancedStaticLightingSubsystem::UnRegisterActorColorations()
{
#if ENABLE_ACTOR_PRIMITIVE_COLOR_HANDLER
	FActorPrimitiveColorHandler::Get().UnregisterPrimitiveColorHandler(ESL::Editor::ActorColoration_ShowBakedOnlyStaticOnly);
#endif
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
			if (IsValid(Level->MapBuildData.Get()) && Level->MapBuildData->IsLightingValid(World->GetFeatureLevel()))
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
			// Skip invalid actors
			if (!IsValid(Actor))
			{
				continue;
			}
			
			for (const UActorComponent* Component : Actor->GetComponents())
			{
				// Skip invalid components
				if (!IsValid(Component))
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

void UESLEditorEnhancedStaticLightingSubsystem::GetBakedLightDataChain_FromLightComponents(const TArray<ULightComponent*>& SourceLightComponents, ESL::Editor::FESLAffectingChainQuery& AffectingChainQuery) const
{
	// process source lights
	for (auto* LightComponent : SourceLightComponents)
	{
		// mark this light as processed
		AffectingChainQuery.CacheData.ProcessedAffectingLights.Emplace(LightComponent);
		
		// mark this light as affecting other primitives
		AffectingChainQuery.OutputData.AffectingLights.Add(LightComponent);
	}
	
	// get any primitive affected by the lights
	// iterate all considered primitives in the level but exclude already processed primitives
	TSet<UPrimitiveComponent*> ConsideredPrimitives = AffectingChainQuery.InputData.AllPrimitives.Difference(AffectingChainQuery.CacheData.ProcessedAffectedPrimitives);
	
	if (ConsideredPrimitives.IsEmpty())
	{
		return;
	}
	
	TArray<UPrimitiveComponent*> AffectedPrimitives;
	for (UPrimitiveComponent* PrimitiveComponent : ConsideredPrimitives)
	{
		for (auto* LightComponent : SourceLightComponents)
		{
			if (LightComponent->AffectsBounds(PrimitiveComponent->Bounds))
			{
				// mark this primitive as processed
				AffectingChainQuery.CacheData.ProcessedAffectedPrimitives.Emplace(PrimitiveComponent);
				// mark this primitive as affected by other lights
				AffectingChainQuery.OutputData.AffectedPrimitives.Emplace(PrimitiveComponent);
				
				// add the primitive to the list of affected prims per lights
				auto& PairedPrimitives = AffectingChainQuery.OutputData.AffectingLights.FindOrAdd(LightComponent);
				PairedPrimitives.AddUnique(PrimitiveComponent);
				
				AffectedPrimitives.Emplace(PrimitiveComponent);
			}
		}
	}
	
	// iterate all unprocessed lights and see if there is anyone that affects the found primitives
	TArray<ULightComponent*> NestedAffectingLightComponents;
	NestedAffectingLightComponents.Reserve(AffectingChainQuery.InputData.AllLights.Num() / 4);
	
	TSet<ULightComponent*> NestedConsideredLights = AffectingChainQuery.InputData.AllLights.Difference(AffectingChainQuery.CacheData.ProcessedAffectingLights);
	
	if (NestedConsideredLights.IsEmpty())
	{
		return;
	}
	
	for (ULightComponent* NestedConsideredLight : NestedConsideredLights)
	{
		for (auto* AffectedPrimitive : AffectedPrimitives)
		{
			if (NestedConsideredLight->AffectsBounds(AffectedPrimitive->Bounds))
			{
				NestedAffectingLightComponents.Emplace(NestedConsideredLight);
			}
		}
	}
	
	if (!NestedAffectingLightComponents.IsEmpty())
	{
		GetBakedLightDataChain_FromLightComponents(NestedAffectingLightComponents, AffectingChainQuery);
	}
}

void UESLEditorEnhancedStaticLightingSubsystem::GetBakedLightDataChain_FromPrimitiveComponent(TArray<UPrimitiveComponent*> SourcePrimitiveComponents, ESL::Editor::FESLAffectingChainQuery& AffectingChainQuery) const
{
	// process source primitives
	for (auto* PrimitiveComponent : SourcePrimitiveComponents)
	{
		// mark this primitive as processed
		AffectingChainQuery.CacheData.ProcessedAffectedPrimitives.Emplace(PrimitiveComponent);
		
		// mark this primitive as affected by other lights
		AffectingChainQuery.OutputData.AffectedPrimitives.Add(PrimitiveComponent);
	}
	
	// get all lights affecting the primitives
	// iterate all considered primitives in the level but exclude already processed primitives
	TSet<ULightComponent*> ConsideredLights = AffectingChainQuery.InputData.AllLights.Difference(AffectingChainQuery.CacheData.ProcessedAffectingLights);
	
	if (ConsideredLights.IsEmpty())
	{
		return;
	}
	
	TArray<ULightComponent*> AffectingLights;
	for (ULightComponent* LightComponent : ConsideredLights)
	{
		for (auto* PrimitiveComponent : SourcePrimitiveComponents)
		{
			if (LightComponent->AffectsBounds(PrimitiveComponent->Bounds))
			{
				// mark this light as processed
				AffectingChainQuery.CacheData.ProcessedAffectingLights.Emplace(LightComponent);
				// mark this light as affecting other primitives
				// add the primitive to the list of affected prims per lights
				auto& PairedPrimitives = AffectingChainQuery.OutputData.AffectingLights.FindOrAdd(LightComponent);
				PairedPrimitives.AddUnique(PrimitiveComponent);
				
				AffectingLights.Emplace(LightComponent);
			}
		}
	}
	
	// iterate all unprocessed primitives and see if there is anyone that is affected the found affecting lights
	TArray<UPrimitiveComponent*> NestedAffectedPrimitives;
	NestedAffectedPrimitives.Reserve(AffectingChainQuery.InputData.AllPrimitives.Num() / 4);
	
	TSet<UPrimitiveComponent*> NestedConsideredPrimitives = AffectingChainQuery.InputData.AllPrimitives.Difference(AffectingChainQuery.CacheData.ProcessedAffectedPrimitives);
	
	if (NestedConsideredPrimitives.IsEmpty())
	{
		return;
	}
	
	for (UPrimitiveComponent* NestedConsideredPrimitive : NestedConsideredPrimitives)
	{
		for (auto* AffectingLight : AffectingLights)
		{
			if (AffectingLight->AffectsBounds(NestedConsideredPrimitive->Bounds))
			{
				NestedAffectedPrimitives.Emplace(NestedConsideredPrimitive);
			}
		}
	}
	
	if (!NestedAffectedPrimitives.IsEmpty())
	{
		GetBakedLightDataChain_FromPrimitiveComponent(NestedAffectedPrimitives, AffectingChainQuery);
	}
}

template <std::derived_from<USceneComponent> ComponentType>
void UESLEditorEnhancedStaticLightingSubsystem::PrepareQueryBakedLightDataChain(const TArray<ULevel*>& Levels, const TArray<ComponentType*>& RootComponents, ESL::Editor::FESLAffectingChainQuery& AffectingChainQuery) const
{
	AffectingChainQuery.InputData.ConsideredLevels = Levels;

	AffectingChainQuery.InputData.RootSceneComponents.Reserve(RootComponents.Num());
	for (auto* Component : RootComponents)
	{
		if (Component->IsPrecomputedLightingValid())
		{
			AffectingChainQuery.InputData.RootSceneComponents.Add(Component);
		}
	}
	
	if (AffectingChainQuery.InputData.RootSceneComponents.IsEmpty())
	{
		return;
	}
	
	AffectingChainQuery.InputData.AllPrimitives.Reserve(50);
	for (auto It = TObjectIterator<UPrimitiveComponent>(EObjectFlags::RF_ClassDefaultObject | EObjectFlags::RF_ArchetypeObject | RF_MirroredGarbage); It; ++It)
	{
		UPrimitiveComponent* PrimitiveComponent = *It;
		check(IsValid(PrimitiveComponent))
		
		if (!PrimitiveComponent->IsRegistered())
		{
			continue;
		}
		
		if (AffectingChainQuery.InputData.RootSceneComponents.Contains(PrimitiveComponent))
		{
			continue;
		}
		
		AActor* Actor = PrimitiveComponent->GetOwner();
		
		// ignore invalid actors
		if (!IsValid(Actor))
		{
			continue;
		}
		
		// filter using the given levels
		if (!Levels.Contains(Actor->GetLevel()))
		{
			continue;
		}
		
		// we only consider baked primitives
		if (!PrimitiveComponent->IsPrecomputedLightingValid())
		{
			continue;
		}
		
		// TODO: add option to ignore hidden actors/component
		
		AffectingChainQuery.InputData.AllPrimitives.Emplace(PrimitiveComponent);
	}
	
	AffectingChainQuery.InputData.AllLights.Reserve(50);
	for (auto It = TObjectIterator<ULightComponent>(EObjectFlags::RF_ClassDefaultObject | EObjectFlags::RF_ArchetypeObject | RF_MirroredGarbage); It; ++It)
	{
		ULightComponent* LightComponent = *It;
		check(IsValid(LightComponent))
		check(LightComponent->IsRegistered())
		
		if (AffectingChainQuery.InputData.RootSceneComponents.Contains(LightComponent))
		{
			continue;
		}
		
		AActor* Actor = LightComponent->GetOwner();
		
		// ignore invalid actors
		if (!IsValid(Actor))
		{
			continue;
		}
		
		// filter using the given levels
		if (!Levels.Contains(Actor->GetLevel()))
		{
			continue;
		}
		
		// we only consider baked lights
		if (!LightComponent->IsPrecomputedLightingValid())
		{
			continue;
		}
		
		// TODO: add option to ignore hidden actors/component
		
		AffectingChainQuery.InputData.AllLights.Emplace(LightComponent);
	}
	
	// reserve some minimal memory, beware that all found primitives and lights will not be considered when we will iterate the affect chain.
	AffectingChainQuery.CacheData.ProcessedAffectedPrimitives.Reserve(20 + AffectingChainQuery.InputData.AllPrimitives.Num() / 2);
	AffectingChainQuery.CacheData.ProcessedAffectingLights.Reserve(20 + AffectingChainQuery.InputData.AllLights.Num() / 2);
	AffectingChainQuery.OutputData.AffectedPrimitives.Reserve(20 + AffectingChainQuery.InputData.AllPrimitives.Num() / 2);
	AffectingChainQuery.OutputData.AffectingLights.Reserve(20 + AffectingChainQuery.InputData.AllLights.Num() / 2);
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
	
	//TODO: impl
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
				//StaticMeshComponent->InvalidateLightingCacheDetailed(true, true);
			}
		}
		else if (auto* LightComponent = Cast<ULightComponent>(PrimitiveComponent))
		{
			if (LightComponent->bAffectsWorld && LightComponent->IsVisible() && LightComponent->HasStaticLighting())
			{
				// TODO: proper clear
				//LightComponent->InvalidateLightingCacheDetailed(true, true);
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

void UESLEditorEnhancedStaticLightingSubsystem::OnCPULightingBuildStarted()
{
	OnLightingBuildStartedDelegate.Broadcast();
}

// By hzFishy - 2026 - Do whatever you want with it.


#include "Core/ESLEditorUtils.h"

#include "INodeAndChannelMappings.h"
#include "Components/LineBatchComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/MapBuildDataRegistry.h"
#include "ThirdParty/BMPrivateAccess.h"

using FMeshBuildDataType = TMap<FGuid, FMeshMapBuildData>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, MeshBuildData, FMeshBuildDataType);

using FLevelPrecomputedLightVolumeBuildDataType = TMap<FGuid, FPrecomputedLightVolumeData*>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, LevelPrecomputedLightVolumeBuildData, FLevelPrecomputedLightVolumeBuildDataType);

using FLevelPrecomputedVolumetricLightmapBuildDataType = TMap<FGuid, FPrecomputedVolumetricLightmapData*>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, LevelPrecomputedVolumetricLightmapBuildData, FLevelPrecomputedVolumetricLightmapBuildDataType);

using FLightComponentBuildDataType = TMap<FGuid, FLightComponentMapBuildData>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, LightBuildData, FLightComponentBuildDataType);

using FReflectionCaptureBuildDataType = TMap<FGuid, FReflectionCaptureMapBuildData>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, ReflectionCaptureBuildData, FReflectionCaptureBuildDataType);

using FSkyAtmosphereBuildDataType = TMap<FGuid, FSkyAtmosphereMapBuildData>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, SkyAtmosphereBuildData, FSkyAtmosphereBuildDataType);


namespace ESL::Editor::Utils
{
	FString WorldPersistentLevelToString(const UWorld* World)
	{
		return LevelToSting(World->PersistentLevel.Get());
	}
	
	FString LevelToSting(const ULevel* Level)
	{
		return FPackageName::GetShortName(Level->GetPackage()->GetName());
	}
	
	EAppReturnType::Type OpenDefaultWarningDialogWindow(const FString& MsgText, EAppMsgType::Type MsgType, const FString& WindowTitle)
	{
		return OpenDialogWindow(EAppMsgCategory::Warning, MsgType, MsgText, WindowTitle);
	}
	
	EAppReturnType::Type OpenDialogWindow(EAppMsgCategory MsgCategory, EAppMsgType::Type MsgType, const FString& MsgText, const FString& WindowTitle)
	{
		return FMessageDialog::Open(MsgCategory, MsgType, FText::FromString(MsgText), FText::FromString(WindowTitle));
	}
	
	int32 GetMeshBuilDataNum(UMapBuildDataRegistry* MapBuildDataRegistry)
	{
		const FMeshBuildDataType& Data = UMapBuildDataRegistry_Private::Get_MeshBuildData(*MapBuildDataRegistry);
		return Data.Num();
	}
	
	int32 GetLightBuilDataNum(UMapBuildDataRegistry* MapBuildDataRegistry)
	{
		const FLightComponentBuildDataType& Data = UMapBuildDataRegistry_Private::Get_LightBuildData(*MapBuildDataRegistry);
		return Data.Num();
	}

	int32 GetLevelPrecomputedLightVolumeBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry)
	{
		const FLevelPrecomputedLightVolumeBuildDataType& Data = UMapBuildDataRegistry_Private::Get_LevelPrecomputedLightVolumeBuildData(*MapBuildDataRegistry);
		return Data.Num();
	}

	int32 GetLevelPrecomputedVolumetricLightmapBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry)
	{
		const FLevelPrecomputedVolumetricLightmapBuildDataType& Data = UMapBuildDataRegistry_Private::Get_LevelPrecomputedVolumetricLightmapBuildData(*MapBuildDataRegistry);
		return Data.Num();
	}

	int32 GetReflectionCaptureBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry)
	{
		const FReflectionCaptureBuildDataType& Data = UMapBuildDataRegistry_Private::Get_ReflectionCaptureBuildData(*MapBuildDataRegistry);
		return Data.Num();
	}

	int32 GetSkyAtmosphereBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry)
	{
		const FSkyAtmosphereBuildDataType& Data = UMapBuildDataRegistry_Private::Get_SkyAtmosphereBuildData(*MapBuildDataRegistry);
		return Data.Num();
	}
	
	ULineBatchComponent* GetDebugLineBatcher_Internal( const UWorld* InWorld, bool bPersistentLines, float LifeTime, bool bDepthIsForeground )
	{
		if (InWorld)
		{
			if (bPersistentLines || LifeTime > 0.f)
			{
				return bDepthIsForeground ? InWorld->GetLineBatcher(UWorld::ELineBatcherType::ForegroundPersistent) : InWorld->GetLineBatcher(UWorld::ELineBatcherType::WorldPersistent);
			}
			else
			{
				return bDepthIsForeground ? InWorld->GetLineBatcher(UWorld::ELineBatcherType::Foreground) : InWorld->GetLineBatcher(UWorld::ELineBatcherType::World);
			}
		}

		return nullptr;
	}
	
	float GetDebugLineLifeTime_Internal(ULineBatchComponent* LineBatcher, float LifeTime, bool bPersistent)
	{
		return bPersistent ? -1.0f : ((LifeTime > 0.f) ? LifeTime : LineBatcher->DefaultLifeTime);
	}
	
	void DrawDebugLine_Internal(const UWorld* InWorld, FVector const& LineStart, FVector const& LineEnd, FColor const& Color, bool bPersistentLines, float LifeTime, uint8 DepthPriority, float Thickness, uint32 BatchId)
	{
		// this means foreground lines can't be persistent 
		if (ULineBatchComponent* const LineBatcher = GetDebugLineBatcher_Internal(InWorld, bPersistentLines, LifeTime, (DepthPriority == SDPG_Foreground)))
		{
			float const LineLifeTime = GetDebugLineLifeTime_Internal(LineBatcher, LifeTime, bPersistentLines);
			LineBatcher->DrawLine(LineStart, LineEnd, Color, DepthPriority, Thickness, LineLifeTime, BatchId);
		}
	}
	
	void DrawCircle_Internal(const UWorld* InWorld, const FVector& Base, const FVector& X, const FVector& Y, const FColor& Color, float Radius, int32 NumSides, bool bPersistentLines, float LifeTime, uint8 DepthPriority, float Thickness, uint32 BatchId)
	{
		const float	AngleDelta = 2.0f * UE_PI / NumSides;
		FVector	LastVertex = Base + X * Radius;

		for(int32 SideIndex = 0;SideIndex < NumSides;SideIndex++)
		{
			const FVector Vertex = Base + (X * FMath::Cos(AngleDelta * (SideIndex + 1)) + Y * FMath::Sin(AngleDelta * (SideIndex + 1))) * Radius;
			DrawDebugLine_Internal(InWorld, LastVertex, Vertex, Color, bPersistentLines, LifeTime, DepthPriority, Thickness, BatchId);
			LastVertex = Vertex;
		}
	}
	
	void DrawHalfCircle_Internal(const UWorld* InWorld, const FVector& Base, const FVector& X, const FVector& Y, const FColor& Color, double Radius, int32 NumSides, bool bPersistentLines, float LifeTime, float Thickness, float DepthBias, uint32 BatchId)
	{
		const float	AngleDelta = (float)UE_PI / ((float)NumSides);
		FVector	LastVertex = Base + X * Radius;

		for(int32 SideIndex = 0; SideIndex < NumSides; SideIndex++)
		{
			const FVector	Vertex = Base + (X * FMath::Cos(AngleDelta * (SideIndex + 1)) + Y * FMath::Sin(AngleDelta * (SideIndex + 1))) * Radius;
			DrawDebugLine_Internal(InWorld, LastVertex, Vertex, Color, bPersistentLines, LifeTime, DepthBias, Thickness, BatchId);
			LastVertex = Vertex;
		}
	}
	
	void DetaildLightComponentDebugDraw(ULightComponentBase* LightComponent, FColor Color, float Time, float Thickness, uint8 DepthPriority, uint32 BatchId)
	{
		const UWorld* World = LightComponent->GetWorld();
		FTransform Transform = LightComponent->GetComponentTransform();
		Transform.RemoveScaling();
		const bool bPersistentLines = Time == -1;	
		
		if (auto* PointLightComponent = Cast<UPointLightComponent>(LightComponent))
		{
			// partial copy from PointLightComponentVisualizer.cpp
			
			// Draw light radius
			{
				const float Radius = PointLightComponent->AttenuationRadius;
				int32 NumSides =  FMath::Clamp<int32>(Radius/4.f, 16, 64);
				
				DrawCircle_Internal(
					World, 
					Transform.GetLocation(), Transform.GetScaledAxis(EAxis::X), Transform.GetScaledAxis(EAxis::Y), 
					Color, Radius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId
				);
				
				DrawCircle_Internal(
					World, 
					Transform.GetLocation(), Transform.GetScaledAxis(EAxis::X), Transform.GetScaledAxis(EAxis::Z), 
					Color, Radius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId
				);
				
				DrawCircle_Internal(
					World, 
					Transform.GetLocation(), Transform.GetScaledAxis(EAxis::Y), Transform.GetScaledAxis(EAxis::Z), 
					Color, Radius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId
				);
			}
			
			// Draw point light source shape
			{
				const double Radius = PointLightComponent->SourceRadius;
				double HalfHeight = 0.5f * PointLightComponent->SourceLength + PointLightComponent->SourceRadius;
				const int32 NumSides = 25;
				
				const FVector Base = Transform.GetTranslation();
				const FVector X = Transform.GetScaledAxis(EAxis::X);
				const FVector Y = Transform.GetScaledAxis(EAxis::Y);
				const FVector Z = Transform.GetScaledAxis(EAxis::Z);
				
				const FVector Origin = Base;
				const FVector XAxis = X.GetSafeNormal();
				const FVector YAxis = Y.GetSafeNormal();
				const FVector ZAxis = Z.GetSafeNormal();
				
				// because we are drawing a capsule we have to have room for the "domed caps"
				const double XScale = X.Size();
				const double YScale = Y.Size();
				const double ZScale = Z.Size();
				double CapsuleRadius = Radius * FMath::Max(XScale,YScale);
				HalfHeight *= ZScale;
				CapsuleRadius = FMath::Clamp(CapsuleRadius, 0.f, HalfHeight);	//cap radius based on total height
				HalfHeight -= CapsuleRadius;
				HalfHeight = FMath::Max( 0.0f, HalfHeight );
				
				// Draw top and bottom circles
				const FVector TopEnd = Origin + (HalfHeight * ZAxis);
				const FVector BottomEnd = Origin - (HalfHeight * ZAxis);
				
				DrawCircle_Internal(World, TopEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId);
				DrawCircle_Internal(World, BottomEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId);
				
				// Draw domed caps
				DrawHalfCircle_Internal(World, TopEnd, YAxis, ZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawHalfCircle_Internal(World, TopEnd, XAxis, ZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				
				const FVector NegZAxis = -ZAxis;
				
				DrawHalfCircle_Internal(World, BottomEnd, YAxis, NegZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawHalfCircle_Internal(World, BottomEnd, XAxis, NegZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				
				// we set NumSides to 4 as it makes a nicer looking capsule as we only draw 2 HalfCircles above
				const int32 NumCylinderLines = 4;
				
				// Draw lines for the cylinder portion 
				const float	AngleDelta = 2.0f * UE_PI / NumCylinderLines;
				FVector	LastVertex = Base + XAxis * CapsuleRadius;
				
				for( int32 SideIndex = 0; SideIndex < NumCylinderLines; SideIndex++ )
				{
					const FVector Vertex = Base + (XAxis * FMath::Cos(AngleDelta * (SideIndex + 1)) + YAxis * FMath::Sin(AngleDelta * (SideIndex + 1))) * CapsuleRadius;
					
					DrawDebugLine_Internal(World, LastVertex - ZAxis * HalfHeight, LastVertex + ZAxis * HalfHeight, Color, bPersistentLines, Time, DepthPriority, Thickness, BatchId);
					
					LastVertex = Vertex;
				}
			}
		}
		else if (auto* SpotLightComponent = Cast<USpotLightComponent>(LightComponent))
		{
			// partial copy from SpotLightComponentVisualizer.cpp
			
			// Draw point light source shape
			{
				const double Radius = PointLightComponent->SourceRadius;
				double HalfHeight = 0.5f * PointLightComponent->SourceLength + PointLightComponent->SourceRadius;
				const int32 NumSides = 25;
				
				const FVector Base = Transform.GetTranslation();
				const FVector X = Transform.GetScaledAxis(EAxis::X);
				const FVector Y = Transform.GetScaledAxis(EAxis::Y);
				const FVector Z = Transform.GetScaledAxis(EAxis::Z);
				
				const FVector Origin = Base;
				const FVector XAxis = X.GetSafeNormal();
				const FVector YAxis = Y.GetSafeNormal();
				const FVector ZAxis = Z.GetSafeNormal();
				
				// because we are drawing a capsule we have to have room for the "domed caps"
				const double XScale = X.Size();
				const double YScale = Y.Size();
				const double ZScale = Z.Size();
				double CapsuleRadius = Radius * FMath::Max(XScale,YScale);
				HalfHeight *= ZScale;
				CapsuleRadius = FMath::Clamp(CapsuleRadius, 0.f, HalfHeight);	//cap radius based on total height
				HalfHeight -= CapsuleRadius;
				HalfHeight = FMath::Max( 0.0f, HalfHeight );
				
				// Draw top and bottom circles
				const FVector TopEnd = Origin + (HalfHeight * ZAxis);
				const FVector BottomEnd = Origin - (HalfHeight * ZAxis);
				
				DrawCircle_Internal(World, TopEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId);
				DrawCircle_Internal(World, BottomEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, DepthPriority, Thickness, BatchId);
				
				// Draw domed caps
				DrawHalfCircle_Internal(World, TopEnd, YAxis, ZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawHalfCircle_Internal(World, TopEnd, XAxis, ZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				
				const FVector NegZAxis = -ZAxis;
				
				DrawHalfCircle_Internal(World, BottomEnd, YAxis, NegZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawHalfCircle_Internal(World, BottomEnd, XAxis, NegZAxis, Color, CapsuleRadius, NumSides / 2, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				
				// we set NumSides to 4 as it makes a nicer looking capsule as we only draw 2 HalfCircles above
				const int32 NumCylinderLines = 4;
				
				// Draw lines for the cylinder portion 
				const float	AngleDelta = 2.0f * UE_PI / NumCylinderLines;
				FVector	LastVertex = Base + XAxis * CapsuleRadius;
				
				for( int32 SideIndex = 0; SideIndex < NumCylinderLines; SideIndex++ )
				{
					const FVector Vertex = Base + (XAxis * FMath::Cos(AngleDelta * (SideIndex + 1)) + YAxis * FMath::Sin(AngleDelta * (SideIndex + 1))) * CapsuleRadius;
					
					DrawDebugLine_Internal(World, LastVertex - ZAxis * HalfHeight, LastVertex + ZAxis * HalfHeight, Color, bPersistentLines, Time, DepthPriority, Thickness, BatchId);
					
					LastVertex = Vertex;
				}
			}
			
			// Draw outer light cone
			{
				const double ConeLength = SpotLightComponent->AttenuationRadius;
				const double ConeAngle = SpotLightComponent->OuterConeAngle; 
				int32 ConeSides = 32; 
				const int32 ArcFrequency = 8;
				const int32 CapSegments = 10;
				// The cap only works if there are an even number of verts generated so add another if needed 
				if ((ConeSides & 0x1) != 0)
				{
					++ConeSides;
				}
				
				TArray<FVector> Verts;
				DrawWireCone(PDI, Verts, Transform, ConeLength, ConeAngle, ConeSides, Color, DepthPriority, 0);

				// Draw arcs
				int32 ArcCount = (int32)(Verts.Num() / 2);
				for ( int32 i = 0; i < ArcCount; i += ArcFrequency )
				{
					const FVector X = Transform.GetUnitAxis( EAxis::X );
					FVector Y = Verts[i] - Verts[ArcCount + i]; Y.Normalize();

					DrawArc(PDI, Transform.GetTranslation(), X, Y, -ConeAngle, ConeAngle, ConeLength, CapSegments, Color, DepthPriority);
				}
			}
			
			// Draw inner light cone (if non zero)
			if(SpotLightComponent->InnerConeAngle > KINDA_SMALL_NUMBER)
			{
				DrawWireSphereCappedCone(PDI, Transform, SpotLightComp->AttenuationRadius, SpotLightComp->InnerConeAngle, 32, 8, 10, FColor(150, 200, 255), SDPG_World);
			}
		}
	}
}

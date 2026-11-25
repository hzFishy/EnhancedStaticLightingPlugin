// By hzFishy - 2026 - Do whatever you want with it.


#include "Core/ESLEditorUtils.h"
#include "LandscapeComponent.h"
#include "LandscapeDataAccess.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LineBatchComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/RectLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/MapBuildDataRegistry.h"
#include "Math/UnitConversion.h"
#include "ThirdParty/BMPrivateAccess.h"
#include "ThirdParty/FUDraw.h"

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
	
	void DrawDebugLine_Internal(const UWorld* InWorld, FVector const& LineStart, FVector const& LineEnd, FColor Color, bool bPersistentLines, float LifeTime, float Thickness, uint8 DepthPriority, uint32 BatchId)
	{
		// this means foreground lines can't be persistent 
		if (ULineBatchComponent* const LineBatcher = GetDebugLineBatcher_Internal(InWorld, bPersistentLines, LifeTime, (DepthPriority == SDPG_Foreground)))
		{
			float const LineLifeTime = GetDebugLineLifeTime_Internal(LineBatcher, LifeTime, bPersistentLines);
			LineBatcher->DrawLine(LineStart, LineEnd, Color, DepthPriority, Thickness, LineLifeTime, BatchId);
		}
	}
	
	void DrawCircle_Internal(const UWorld* InWorld, const FVector& Base, const FVector& X, const FVector& Y, FColor Color, float Radius, int32 NumSides, bool bPersistentLines, float LifeTime, float Thickness, uint8 DepthPriority, uint32 BatchId)
	{
		const float	AngleDelta = 2.0f * UE_PI / NumSides;
		FVector	LastVertex = Base + X * Radius;

		for(int32 SideIndex = 0;SideIndex < NumSides;SideIndex++)
		{
			const FVector Vertex = Base + (X * FMath::Cos(AngleDelta * (SideIndex + 1)) + Y * FMath::Sin(AngleDelta * (SideIndex + 1))) * Radius;
			DrawDebugLine_Internal(InWorld, LastVertex, Vertex, Color, bPersistentLines, LifeTime, Thickness, DepthPriority, BatchId);
			LastVertex = Vertex;
		}
	}
	
	void DrawHalfCircle_Internal(const UWorld* InWorld, const FVector& Base, const FVector& X, const FVector& Y, FColor Color, double Radius, int32 NumSides, bool bPersistentLines, float LifeTime, float Thickness, float DepthBias, uint32 BatchId)
	{
		const float	AngleDelta = (float)UE_PI / ((float)NumSides);
		FVector	LastVertex = Base + X * Radius;

		for(int32 SideIndex = 0; SideIndex < NumSides; SideIndex++)
		{
			const FVector	Vertex = Base + (X * FMath::Cos(AngleDelta * (SideIndex + 1)) + Y * FMath::Sin(AngleDelta * (SideIndex + 1))) * Radius;
			DrawDebugLine_Internal(InWorld, LastVertex, Vertex, Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
			LastVertex = Vertex;
		}
	}
	
	void DrawArc_Internal(const UWorld* InWorld, const FVector Base, const FVector X, const FVector Y, const float MinAngle, const float MaxAngle, const double Radius, const int32 Sections, FColor Color, bool bPersistentLines, float LifeTime, float Thickness, float DepthBias, uint32 BatchId)
	{
		float AngleStep = (MaxAngle - MinAngle)/((float)(Sections));
		float CurrentAngle = MinAngle;

		FVector LastVertex = Base + Radius * ( FMath::Cos(CurrentAngle * (UE_PI/180.0f)) * X + FMath::Sin(CurrentAngle * (UE_PI/180.0f)) * Y );
		CurrentAngle += AngleStep;

		for(int32 i=0; i<Sections; i++)
		{
			FVector ThisVertex = Base + Radius * ( FMath::Cos(CurrentAngle * (UE_PI/180.0f)) * X + FMath::Sin(CurrentAngle * (UE_PI/180.0f)) * Y );
			DrawDebugLine_Internal(InWorld, LastVertex, ThisVertex, Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
			LastVertex = ThisVertex;
			CurrentAngle += AngleStep;
		}
	}
	
	void DrawWireCone_Internal(const UWorld* InWorld, TArray<FVector>& Verts, const FTransform& Transform, double ConeLength, double ConeAngle, int32 ConeSides, FColor Color, bool bPersistentLines, float LifeTime, float Thickness, float DepthBias, uint32 BatchId)
	{
		static const float TwoPI = 2.0f * UE_PI;
		static const float ToRads = UE_PI / 180.0f;
		static const float MaxAngle = 89.0f * ToRads + 0.001f;
		const float ClampedConeAngle = FMath::Clamp(ConeAngle * ToRads, 0.001f, MaxAngle);
		const float SinClampedConeAngle = FMath::Sin( ClampedConeAngle );
		const float CosClampedConeAngle = FMath::Cos( ClampedConeAngle );
		const FVector ConeDirection(1,0,0);
		const FVector ConeUpVector(0,1,0);
		const FVector ConeLeftVector(0,0,1);
		
		Verts.AddUninitialized( ConeSides );
		
		for ( int32 i = 0 ; i < Verts.Num() ; ++i )
		{
			const float Theta = static_cast<float>( (TwoPI * i) / Verts.Num() );
			Verts[i] = (ConeDirection * (ConeLength * CosClampedConeAngle)) +
				((SinClampedConeAngle * ConeLength * FMath::Cos( Theta )) * ConeUpVector) +
				((SinClampedConeAngle * ConeLength * FMath::Sin( Theta )) * ConeLeftVector);
		}
		
		// Transform to world space.
		for ( int32 i = 0 ; i < Verts.Num() ; ++i )
		{
			Verts[i] = Transform.TransformPosition( Verts[i] );
		}
		
		// Draw spokes.
		for ( int32 i = 0 ; i < Verts.Num(); ++i )
		{
			DrawDebugLine_Internal(InWorld, Transform.GetLocation(), Verts[i], Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
		}
		
		// Draw rim.
		for ( int32 i = 0 ; i < Verts.Num()-1 ; ++i )
		{
			DrawDebugLine_Internal(InWorld, Verts[i], Verts[i + 1], Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
		}
		DrawDebugLine_Internal(InWorld, Verts[Verts.Num() - 1], Verts[0], Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
	}
	
	void DrawWireSphereCappedCone_Internal(const UWorld* InWorld, const FTransform& Transform, double ConeLength, double ConeAngle, int32 ConeSides, int32 ArcFrequency, int32 CapSegments, FColor Color, bool bPersistentLines, float LifeTime, float Thickness, float DepthBias, uint32 BatchId)
	{
		// The cap only works if there are an even number of verts generated so add another if needed 
		if ((ConeSides & 0x1) != 0)
		{
			++ConeSides;
		}
		
		TArray<FVector> Verts;
		DrawWireCone_Internal(InWorld, Verts, Transform, ConeLength, ConeAngle, ConeSides, Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
		
		// Draw arcs
		int32 ArcCount = (int32)(Verts.Num() / 2);
		for ( int32 i = 0; i < ArcCount; i += ArcFrequency )
		{
			const FVector X = Transform.GetUnitAxis( EAxis::X );
			FVector Y = Verts[i] - Verts[ArcCount + i]; Y.Normalize();
			
			DrawArc_Internal(InWorld, Transform.GetTranslation(), X, Y, -ConeAngle, ConeAngle, ConeLength, CapSegments, Color, bPersistentLines, LifeTime, Thickness, DepthBias, BatchId);
		}
	}
	
	void DetailedLightComponentDebugDraw(ULightComponentBase* LightComponent, FColor Color, float Time, float Thickness, uint8 DepthPriority, uint32 BatchId)
	{
		const UWorld* World = LightComponent->GetWorld();
		FTransform Transform = LightComponent->GetComponentTransform();
		Transform.RemoveScaling();
		const bool bPersistentLines = Time == -1;	
		
		if (auto* SpotLightComponent = Cast<USpotLightComponent>(LightComponent))
		{
			// partial copy from SpotLightComponentVisualizer.cpp
			
			// Draw point light source shape
			{
				const double Radius = SpotLightComponent->SourceRadius;
				double HalfHeight = 0.5f * SpotLightComponent->SourceLength + SpotLightComponent->SourceRadius;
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
				
				DrawCircle_Internal(World, TopEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawCircle_Internal(World, BottomEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				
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
					
					DrawDebugLine_Internal(World, LastVertex - ZAxis * HalfHeight, LastVertex + ZAxis * HalfHeight, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
					
					LastVertex = Vertex;
				}
			}
			
			// Draw outer light cone
			DrawWireSphereCappedCone_Internal(World, Transform, SpotLightComponent->AttenuationRadius, SpotLightComponent->OuterConeAngle, 32, 8, 10, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
			// Draw inner light cone (if non zero)
			if(SpotLightComponent->InnerConeAngle > KINDA_SMALL_NUMBER)
			{
				DrawWireSphereCappedCone_Internal(World, Transform, SpotLightComponent->AttenuationRadius, SpotLightComponent->InnerConeAngle, 32, 8, 10, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
			}
		}
		else if (auto* RectLightComponent = Cast<URectLightComponent>(LightComponent))
		{
			// partial copy of RectLightComponentVisualizer.cpp
			
			// Draw light radius
			{
				const float Radius = RectLightComponent->AttenuationRadius;
				
				// Guess a good number of sides
				int32 NumSides =  FMath::Clamp<int32>(Radius/4.f, 16, 64);
				DrawCircle_Internal(World, Transform.GetLocation(), Transform.GetScaledAxis(EAxis::X), Transform.GetScaledAxis(EAxis::Y), Color, Radius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawCircle_Internal(World, Transform.GetLocation(), Transform.GetScaledAxis(EAxis::X), Transform.GetScaledAxis(EAxis::Z), Color, Radius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawCircle_Internal(World, Transform.GetLocation(), Transform.GetScaledAxis(EAxis::Y), Transform.GetScaledAxis(EAxis::Z), Color, Radius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
			}
			
			FBox Box(
				FVector( 0.0f, -0.5f * RectLightComponent->SourceWidth, -0.5f * RectLightComponent->SourceHeight ),
				FVector( 0.0f,  0.5f * RectLightComponent->SourceWidth,  0.5f * RectLightComponent->SourceHeight )
			);
			
			auto DrawBarnRect = [&](const FVector& P0, const FVector& P1, const FVector& P2, const FVector& P3, FColor InColor)
			{
				FVector TP0 = Transform.TransformPosition(P0);
				FVector TP1 = Transform.TransformPosition(P1);
				FVector TP2 = Transform.TransformPosition(P2);
				FVector TP3 = Transform.TransformPosition(P3);
				DrawDebugLine_Internal(World, TP0, TP1, InColor, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawDebugLine_Internal(World, TP1, TP2, InColor, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawDebugLine_Internal(World, TP2, TP3, InColor, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawDebugLine_Internal(World, TP3, TP0, InColor, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
			};
			
			const float BarnMaxAngle = GetRectLightBarnDoorMaxAngle();
			const float AngleRad	= FMath::DegreesToRadians(FMath::Clamp(RectLightComponent->BarnDoorAngle, 0.f, BarnMaxAngle));
			const float BarnDepth	= FMath::Cos(AngleRad) * RectLightComponent->BarnDoorLength;
			const float BarnExtent	= FMath::Sin(AngleRad) * RectLightComponent->BarnDoorLength;
			
			FVector Corners[8];
			
			// +SourceWidth
			{
				FVector P0(0.0f,		+0.5f * RectLightComponent->SourceWidth,					-0.5f * RectLightComponent->SourceHeight);
				FVector P1(0.0f,		+0.5f * RectLightComponent->SourceWidth,					+0.5f * RectLightComponent->SourceHeight);
				FVector P2(BarnDepth, 	+0.5f * RectLightComponent->SourceWidth + BarnExtent,	+0.5f * RectLightComponent->SourceHeight + BarnExtent);
				FVector P3(BarnDepth, 	+0.5f * RectLightComponent->SourceWidth + BarnExtent,	-0.5f * RectLightComponent->SourceHeight - BarnExtent);
				Corners[0] =  P3;
				Corners[1] =  P2;
				
				DrawBarnRect(P0, P1, P2, P3, Color);
			}
			// +SourceHeight
			{
				FVector P0(0.0f,		-0.5f * RectLightComponent->SourceWidth,	+0.5f * RectLightComponent->SourceHeight);
				FVector P1(0.0f,		+0.5f * RectLightComponent->SourceWidth,	+0.5f * RectLightComponent->SourceHeight);
				FVector P2(BarnDepth,	+0.5f * RectLightComponent->SourceWidth + BarnExtent,	+0.5f * RectLightComponent->SourceHeight + BarnExtent);
				FVector P3(BarnDepth,	-0.5f * RectLightComponent->SourceWidth - BarnExtent,	+0.5f * RectLightComponent->SourceHeight + BarnExtent);
				Corners[2] =  P2;
				Corners[3] =  P3;
				
				DrawBarnRect(P0, P1, P2, P3, Color);
			}
			// -SourceWidth
			{
				FVector P0(0.0f,		-0.5f * RectLightComponent->SourceWidth,					-0.5f * RectLightComponent->SourceHeight);
				FVector P1(0.0f,		-0.5f * RectLightComponent->SourceWidth,					+0.5f * RectLightComponent->SourceHeight);
				FVector P2(BarnDepth,	-0.5f * RectLightComponent->SourceWidth - BarnExtent,	+0.5f * RectLightComponent->SourceHeight + BarnExtent);
				FVector P3(BarnDepth,	-0.5f * RectLightComponent->SourceWidth - BarnExtent,	-0.5f * RectLightComponent->SourceHeight - BarnExtent);
				Corners[4] =  P2;
				Corners[5] =  P3;
				
				DrawBarnRect(P0, P1, P2, P3, Color);
			}
			// -SourceHeight
			{
				FVector P0(0.0f,		-0.5f * RectLightComponent->SourceWidth,	-0.5f * RectLightComponent->SourceHeight);
				FVector P1(0.0f,		+0.5f * RectLightComponent->SourceWidth,	-0.5f * RectLightComponent->SourceHeight);
				FVector P2(BarnDepth,	+0.5f * RectLightComponent->SourceWidth + BarnExtent,	-0.5f * RectLightComponent->SourceHeight - BarnExtent);
				FVector P3(BarnDepth,	-0.5f * RectLightComponent->SourceWidth - BarnExtent,	-0.5f * RectLightComponent->SourceHeight - BarnExtent);
				Corners[6] =  P3;
				Corners[7] =  P2;
				
				DrawBarnRect(P0, P1, P2, P3, Color);
			}
			
			{
				const auto Matrix = Transform.ToMatrixNoScale();
				
				FVector B[ 2 ];
				B[ 0 ] = Box.Min;
				B[ 1 ] = Box.Max;

				for( int i = 0; i < 2; i++ )
				{
					for( int j = 0; j < 2; j++ )
					{
						FVector P, Q;

						P.X = B[ i ].X; Q.X = B[ i ].X;
						P.Y = B[ j ].Y; Q.Y = B[ j ].Y;
						P.Z = B[ 0 ].Z; Q.Z = B[ 1 ].Z;
						P = Matrix.TransformPosition( P ); Q = Matrix.TransformPosition( Q );
						DrawDebugLine_Internal(World, P, Q, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
						
						P.Y = B[ i ].Y; Q.Y = B[ i ].Y;
						P.Z = B[ j ].Z; Q.Z = B[ j ].Z;
						P.X = B[ 0 ].X; Q.X = B[ 1 ].X;
						P = Matrix.TransformPosition( P ); Q = Matrix.TransformPosition( Q );
						DrawDebugLine_Internal(World, P, Q, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
						
						P.Z = B[ i ].Z; Q.Z = B[ i ].Z;
						P.X = B[ j ].X; Q.X = B[ j ].X;
						P.Y = B[ 0 ].Y; Q.Y = B[ 1 ].Y;
						P = Matrix.TransformPosition( P ); Q = Matrix.TransformPosition( Q );
						DrawDebugLine_Internal(World, P, Q, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
					}
				}
			}
			
			// since GVisualizeCullingBarnDoors isnt accessible we get it from this
			IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(TEXT("r.RectLight.VisualizeCullingBarnDoors"));
			int32 GVisualizeCullingBarnDoors_Internal = 0;
			if (Variable)
			{
				GVisualizeCullingBarnDoors_Internal = Variable->GetInt();
			}
			
			if(GVisualizeCullingBarnDoors_Internal != 0)
			{
				const FColor CullingRectColor(255, 0, 0, 255);
				
				{
					float HorizontalBarnExtent;
					float HorizontalBarnDepth;
					CalculateRectLightCullingBarnExtentAndDepth(RectLightComponent->SourceWidth, RectLightComponent->BarnDoorLength, AngleRad, RectLightComponent->AttenuationRadius, HorizontalBarnExtent, HorizontalBarnDepth);
					
					TStaticArray<FVector, 8> HorizontalCorners;
					CalculateRectLightBarnCorners(RectLightComponent->SourceWidth, RectLightComponent->SourceHeight, HorizontalBarnExtent, HorizontalBarnDepth, HorizontalCorners);
					
					DrawBarnRect(HorizontalCorners[0], HorizontalCorners[2], HorizontalCorners[3], HorizontalCorners[1], CullingRectColor);
					DrawBarnRect(HorizontalCorners[4], HorizontalCorners[6], HorizontalCorners[7], HorizontalCorners[5], CullingRectColor);
				}
				
				{
					float VerticalBarnExtent;
					float VerticalBarnDepth;
					CalculateRectLightCullingBarnExtentAndDepth(RectLightComponent->SourceHeight, RectLightComponent->BarnDoorLength, AngleRad, RectLightComponent->AttenuationRadius, VerticalBarnExtent, VerticalBarnDepth);
					
					TStaticArray<FVector, 8> VerticalCorners;
					CalculateRectLightBarnCorners(RectLightComponent->SourceWidth, RectLightComponent->SourceHeight, VerticalBarnExtent, VerticalBarnDepth, VerticalCorners);
					
					DrawBarnRect(VerticalCorners[0], VerticalCorners[4], VerticalCorners[6], VerticalCorners[2], CullingRectColor);
					DrawBarnRect(VerticalCorners[5], VerticalCorners[7], VerticalCorners[3], VerticalCorners[1], CullingRectColor);
				}
			}
		}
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
					Color, Radius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId
				);
				
				DrawCircle_Internal(
					World, 
					Transform.GetLocation(), Transform.GetScaledAxis(EAxis::X), Transform.GetScaledAxis(EAxis::Z), 
					Color, Radius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId
				);
				
				DrawCircle_Internal(
					World, 
					Transform.GetLocation(), Transform.GetScaledAxis(EAxis::Y), Transform.GetScaledAxis(EAxis::Z), 
					Color, Radius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId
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
				
				DrawCircle_Internal(World, TopEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				DrawCircle_Internal(World, BottomEnd, XAxis, YAxis, Color, CapsuleRadius, NumSides, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
				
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
					
					DrawDebugLine_Internal(World, LastVertex - ZAxis * HalfHeight, LastVertex + ZAxis * HalfHeight, Color, bPersistentLines, Time, Thickness, DepthPriority, BatchId);
					
					LastVertex = Vertex;
				}
			}
		}
	}
	
	struct FESLMeshEdges
    {
	    /** In local space */
	    TArray<FVector> Verts;
		
	    /** In unique edges */
	    TArray<TPair<int32,int32>> Edges;
    };
	
	void BuildEdgesForMesh(const UStaticMesh* Mesh, int32 LODIndex, FESLMeshEdges& MeshEdges)
    {
        if (!IsValid(Mesh) || !Mesh->GetRenderData())
        {
	        return;
        };
		
        LODIndex = FMath::Clamp(LODIndex, 0, Mesh->GetRenderData()->LODResources.Num() - 1);
		
        const FStaticMeshLODResources& LOD = Mesh->GetRenderData()->LODResources[LODIndex];
        const FPositionVertexBuffer& Pos = LOD.VertexBuffers.PositionVertexBuffer;
        const FIndexArrayView Idx = LOD.IndexBuffer.GetArrayView();
    	
        MeshEdges.Verts.Reserve(Pos.GetNumVertices());
        for (uint32 i = 0; i < Pos.GetNumVertices(); ++i)
        {
	        MeshEdges.Verts.Add(FVector(Pos.VertexPosition(i)));
        }
    	
        TSet<uint64> Seen;
        auto AddEdge = [&] (uint32 A, uint32 B)
        {
            const uint64 Key = (uint64)FMath::Min(A, B) << 32 | FMath::Max(A, B);
            if (!Seen.Contains(Key))
            {
	            Seen.Add(Key); MeshEdges.Edges.Add({ (int32)A, (int32)B});
            }
        };
        for (int32 i = 0; i + 2 < Idx.Num(); i += 3)
        {
            AddEdge(Idx[i], Idx[i + 1]);
            AddEdge(Idx[i + 1], Idx[i + 2]);
            AddEdge(Idx[i + 2], Idx[i]);
        }
    }
	
    void DrawWithTransforms(const UWorld* InWorld, const FESLMeshEdges& MeshEdges, const TArray<FTransform>& Transforms, bool bDrawPoints, bool bDrawLines, FColor PointColor, FColor LineColor, float Time, float LineThickness, uint8 DepthPriority, uint32 BatchId)
    {
        for (const FTransform& Transform : Transforms)
        {
            if (bDrawLines)
            {
	            for (const auto& Edge : MeshEdges.Edges)
	            {
	            	FU::Draw::DrawDebugLine(InWorld, Transform.TransformPosition(MeshEdges.Verts[Edge.Key]), Transform.TransformPosition(MeshEdges.Verts[Edge.Value]), LineColor, Time, LineThickness, DepthPriority, BatchId);
	            }
            }
        	
            if (bDrawPoints)
            {
	            for (const FVector& Vertex : MeshEdges.Verts)
	            {
	            	FU::Draw::DrawDebugPoint(InWorld, Transform.TransformPosition(Vertex), 6.f, PointColor, Time, DepthPriority, BatchId);
	            }
            }
        }
    }
	
	void DrawLandscapeComponent(const UWorld* InWorld, ULandscapeComponent* LandscapeComponent, int32 Step, bool bDrawPoints, bool bDrawLines, FColor PointColor, FColor LineColor, float Time, float LineThickness, uint8 DepthPriority, uint32 BatchId)
	{
		FLandscapeComponentDataInterface Data(LandscapeComponent, /*MipLevel*/ 0);
		const int32 NumQuads = LandscapeComponent->ComponentSizeQuads;
		Step = FMath::Max(1, Step);
		
		for (int32 y = 0; y <= NumQuads; y += Step)
		{
			for (int32 x = 0; x <= NumQuads; x += Step)
			{
				const FVector PointLocation = Data.GetWorldVertex(x, y);
				
				if (bDrawPoints)
				{
					FU::Draw::DrawDebugPoint(InWorld, PointLocation, 6.f, PointColor, Time, DepthPriority, BatchId);
				}
				
				if (bDrawLines)
				{
					if (x + Step <= NumQuads)
					{
						FU::Draw::DrawDebugLine(InWorld, PointLocation, Data.GetWorldVertex(x + Step, y), LineColor, Time, LineThickness, DepthPriority, BatchId);
					}
					
					if (y + Step <= NumQuads)
					{
						FU::Draw::DrawDebugLine(InWorld, PointLocation, Data.GetWorldVertex(x, y + Step), LineColor, Time, LineThickness, DepthPriority, BatchId);
					}
				}
			}
		}
	}
	
	void DetailedPrimitiveComponentDebugDraw(UPrimitiveComponent* PrimitiveComponent, FColor PointColor, FColor LineColor, float Time, float Thickness, uint8 DepthPriority, uint32 BatchId)
	{
		const UWorld* World = PrimitiveComponent->GetWorld();
		
		if (ULandscapeComponent* LandscapeComponent = Cast<ULandscapeComponent>(PrimitiveComponent))
		{
			DrawLandscapeComponent(World, LandscapeComponent, 4, true, true, PointColor, LineColor, Time, Thickness, DepthPriority, BatchId);
			return;
		}
		
		if (UStaticMeshComponent* StaticMeshComponent = Cast<UStaticMeshComponent>(PrimitiveComponent))
		{
			FESLMeshEdges ComputedMeshEdges;
			BuildEdgesForMesh(StaticMeshComponent->GetStaticMesh().Get(), 0, ComputedMeshEdges);
			
			TArray<FTransform> Transforms;
			if (UInstancedStaticMeshComponent* ISM = Cast<UInstancedStaticMeshComponent>(StaticMeshComponent))
			{
				FTransform Transform;
				for (int32 i = 0; i < ISM->GetInstanceCount(); ++i)
				{
					if (ISM->GetInstanceTransform(i, Transform,true))
					{
						Transforms.Add(Transform);
					}
				}
			}
			else
			{
				Transforms.Add(StaticMeshComponent->GetComponentTransform());
			}
			
			DrawWithTransforms(World, ComputedMeshEdges, Transforms, true, true, PointColor, LineColor, Time, Thickness, DepthPriority, BatchId);
		}
	}

	FLinearColor GetColorVariation()
	{
		const float Variation = FMath::FRand() * 0.2 - 0.1;
		return FLinearColor(Variation, Variation, Variation);
	}
}

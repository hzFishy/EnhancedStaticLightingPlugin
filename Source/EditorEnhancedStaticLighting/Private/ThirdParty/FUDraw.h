// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "DebugRenderSceneProxy.h"
class UWidget;
class UFUDrawComponent;
class UCapsuleComponent;


namespace FU::Draw
{
	struct FFURectangle
	{
		FFURectangle();
		FFURectangle(FVector InCorner1, FVector InCorner2, FVector InCorner3, FVector InCorner4);
		
		FVector Corner1;
		FVector Corner2;
		FVector Corner3;
		FVector Corner4;
	};
	
	struct FFUPolygon
	{
		FFUPolygon();
		FFUPolygon(const TArray<FVector>& InOrderedCorners);
		
		TArray<FVector> OrderedCorners;
	};
	
	ULineBatchComponent* GetDebugLineBatcher(const UWorld* InWorld, float LifeTime, bool bDepthIsForeground);
	
	/** Be sure to make your BatchID unique across all line batches type */
	void ClearDrawDebugGroup(const UWorld* World, uint32 BatchID);
	
	/** Use advanced debug primitive scene proxy */
	namespace Advanced
	{
		UFUDrawComponent* GetProxyComponent(const UWorld* World);
		
		void ClearForId(const UWorld* World, uint32 Id);
		
		void ClearAll(const UWorld* World);
		
		void DrawDebugText(const UWorld* World, const FVector& Location, const FString& Text,
		FColor Color, float Time, float InTextSize = 1, uint8 DepthPriority = 0, uint32 Id = 0);
		void DrawDebugTextFrame(const UWorld* World, const FVector& Location, const FString& Text,
			FColor Color, float InTextSize = 1, uint8 DepthPriority = 0, uint32 Id = 0);
		
		void DrawDebugSolidLine(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation,
		FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 Id = 0);
		void DrawDebugSolidLineFrame(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation,
			FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 Id = 0);
		
		void DrawDebugSphere(const UWorld* World, const FVector& Location, float Radius, FColor Color, 
			float Time, float Thickness = 2, FDebugRenderSceneProxy::EDrawType InDrawTypeOverride = FDebugRenderSceneProxy::EDrawType::WireMesh, 
			uint8 DepthPriority = 0, uint32 Id = 0);
		void DrawDebugSphereFrame(const UWorld* World, const FVector& Location, float Radius, FColor Color, 
			float Thickness = 2, FDebugRenderSceneProxy::EDrawType InDrawTypeOverride = FDebugRenderSceneProxy::EDrawType::WireMesh, 
			uint8 DepthPriority = 0, uint32 Id = 0);
		
		void DrawDebugDirectionalArrow(const UWorld* World, const FVector& StartLocation,
			const FVector& EndLocation, FColor Color, float Time, float ArrowSize = 2, float Thickness = 2, 
			uint8 DepthPriority = 0, uint8 Id = 0);
		void DrawDebugDirectionalArrowFrame(const UWorld* World, const FVector& StartLocation,
			const FVector& EndLocation, FColor Color, float ArrowSize = 2, float Thickness = 2, uint8 DepthPriority = 0, uint8 Id = 0);
	}
	
	void DrawDebugSphere(const UWorld* World, const FVector& Location, float Radius, FColor Color,
		float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugSphereFrame(const UWorld* World, const FVector& Location, float Radius, FColor Color,
		float Thickness = 2, uint8 DepthPriority = 0);
	
	
	void DrawDebugCircle(const UWorld* World, const FVector& Location, float Radius, const FColor& Color, 
		float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0, bool bDrawAxis = false, 
		FVector YAxis = FVector(0,1,0), FVector ZAxis = FVector(1,0,0));
	void DrawDebugCircleFrame(const UWorld* World, const FVector& Location, float Radius, const FColor& Color,
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0, bool bDrawAxis = false, 
		FVector YAxis = FVector(0,1,0), FVector ZAxis = FVector(1,0,0));
	
	
	void DrawDebugBox(const UWorld* World, const FVector& Location, const FVector& Extent,
		const FQuat& Rotation, FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugBoxFrame(const UWorld* World, const FVector& Location, const FVector& Extent,
		const FQuat& Rotation, FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	void DrawDebugBox(const UWorld* World, const FVector& Location, float HalfSize,
		const FQuat& Rotation, FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugBoxFrame(const UWorld* World, const FVector& Location, float HalfSize,
		const FQuat& Rotation, FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);

	
	void DrawDebugLine(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation,
		FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugLineFrame(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation,
		FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	
	void DrawDebugLineWithMiddleText(const UWorld* World, float Time, const FVector& LineStartLocation,
		const FVector& LineEndLocation, FColor LineColor, const FString& Text, FColor TextColor,
		float LineThickness = 2, float FontScale = 2, uint8 LineDepthPriority = 0);
	void DrawDebugLineWithMiddleTextFrame(const UWorld* World, const FVector& LineStartLocation,
		const FVector& LineEndLocation, FColor LineColor, const FString& Text, FColor TextColor,
		float LineThickness = 2, float FontScale = 2, uint8 LineDepthPriority = 0);

	
	void DrawDebugString(const UWorld* World, const FVector& Location, const FString& Text,
		FColor Color, float Time, float FontScale = 2);
	void DrawDebugStringFrame(const UWorld* World, const FVector& Location, const FString& Text,
		FColor Color, float FontScale = 2);

	
	void DrawDebugDirectionalArrow(const UWorld* World, const FVector& StartLocation,
		const FVector& ScaledDirection, FColor Color, float Time,
		float ArrowSize = 2, float Thickness = 2, uint8 DepthPriority = 0);
	void DrawDebugDirectionalArrowFrame(const UWorld* World, const FVector& StartLocation,
		const FVector& ScaledDirection, FColor Color,
		float ArrowSize = 2, float Thickness = 2, uint8 DepthPriority = 0);

	void DrawDebugDirectionalArrowWithMiddleText(const UWorld* World, const FVector& StartLocation,
		const FVector& ScaledDirection, FColor LineColor, const FString& Text, FColor TextColor, float Time,
		float ArrowSize = 2, float Thickness = 2, float FontScale = 2, uint8 DepthPriority = 0);
	void DrawDebugDirectionalArrowWithMiddleTextFrame(const UWorld* World, const FVector& StartLocation,
		const FVector& ScaledDirection, FColor LineColor, const FString& Text, FColor TextColor,
		float ArrowSize = 2, float Thickness = 2, float FontScale = 2, uint8 DepthPriority = 0);

	
	/* For more control and precision see FFUOrientedBox */
	void DrawDebugActorBounds(const UWorld* World, const AActor* Actor, bool bOnlyCollidingComponents,
		FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0);
	void DrawDebugActorBoundsFrame(const UWorld* World, const AActor* Actor, bool bOnlyCollidingComponents,
		FColor Color, float Thickness = 2, uint8 DepthPriority = 0);

	
	void DrawDebugCapsule(const UWorld* World, const FVector& Location, const FQuat& Rotation,
		float Radius, float HalfHeight, FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugCapsuleFrame(const UWorld* World, const FVector& Location, const FQuat& Rotation,
		float Radius, float HalfHeight, FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	void DrawDebugCapsule(const UWorld* World, const UCapsuleComponent* CapsuleComponent,
		FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugCapsuleFrame(const UWorld* World, const UCapsuleComponent* CapsuleComponent,
		FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);

	
	void DrawDebugBodyInstance(const UWorld* World, const FBodyInstance& BodyInstance, FColor Color,
		float Time, float Thickness = 2, uint8 DepthPriority = 0);
	void DrawDebugBodyInstanceFrame(const UWorld* World, const FBodyInstance& BodyInstance, FColor Color,
		float Thickness = 2, uint8 DepthPriority = 0);

	
	void DrawDebugPlane(const UWorld* World, const FVector& Location,
		const FVector2D& Extents, FColor Color, float Time, uint8 DepthPriority = 0, bool bDrawNormal = false,
		FColor NormalColor = FColor::White, float NormalArrowSize = 8,  uint32 BatchID = 0);
	void DrawDebugPlaneFrame(const UWorld* World, const FVector& Location,
		const FVector2D& Extents, FColor Color, uint8 DepthPriority = 0, bool bDrawNormal = false,
		FColor NormalColor = FColor::White, float NormalArrowSize = 8,  uint32 BatchID = 0);
	
	void DrawDebugPlane(const UWorld* World, const FVector& Location,
		float Extents, FColor Color, float Time, uint8 DepthPriority = 0, bool bDrawNormal = false,
		FColor NormalColor = FColor::White, float NormalArrowSize = 8,  uint32 BatchID = 0);
	void DrawDebugPlaneFrame(const UWorld* World, const FVector& Location,
		float Extents, FColor Color, uint8 DepthPriority = 0, bool bDrawNormal = false,
		FColor NormalColor = FColor::White, float NormalArrowSize = 8,  uint32 BatchID = 0);


	void DrawDebugPoint(const UWorld* World, const FVector& Position, float Size, FColor Color,
		float Time, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugPointFrame(const UWorld* World, const FVector& Position, float Size, FColor Color,
		uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	
	/**
	 * Fine in most cases, for very precise draw see FFUOrientedBox.
	 * This is different then DrawDebugCollisionShape because we aren't using a precise FCollisionShape.
	 */
	void DrawDebugPrimitiveComponent(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent,
		FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0);
	void DrawDebugPrimitiveComponentFrame(const UWorld* World, const UPrimitiveComponent* PrimitiveComponent,
		FColor Color, float Thickness = 2, uint8 DepthPriority = 0);

	
	void DrawDebugCollisionShape(const UWorld* World, const FVector& Location, const FQuat& Rotation,
		const FCollisionShape& Shape, FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0);
	void DrawDebugCollisionShapeFrame(const UWorld* World, const FVector& Location, const FQuat& Rotation,
		const FCollisionShape& Shape, FColor Color, float Thickness = 2, uint8 DepthPriority = 0);

	
	/* For each primitive component draw an oriented box */
	void DrawDebugOrientedActorPrimitiveComponents(const UWorld* World, const AActor* Actor,
		FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, TArray<UClass*>* IgnoredClasses = nullptr);
	void DrawDebugOrientedActorPrimitiveComponentsFrame(const UWorld* World, const AActor* Actor,
		FColor Color, float Thickness = 2, uint8 DepthPriority = 0, TArray<UClass*>* IgnoredClasses = nullptr);
	
	
	void DrawDebugRectangle(const UWorld* World, const FFURectangle& Rectangle, FColor Color, float Time, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugRectangleFrame(const UWorld* World, const FFURectangle& Rectangle, FColor Color, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	void DrawDebugRectangles(const UWorld* World, const TArray<FFURectangle>& Rectangles, FColor Color, float Time, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugRectanglesFrame(const UWorld* World, const TArray<FFURectangle>& Rectangles, FColor Color, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	void DrawDebugPolygon(const UWorld* World, const FFUPolygon& Polygon, FColor Color, float Time, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugPolygonFrame(const UWorld* World, const FFUPolygon& Polygon, FColor Color, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	void DrawDebugPolygons(const UWorld* World, const TArray<FFUPolygon>& Polygons, FColor Color, float Time, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugPolygonsFrame(const UWorld* World, const TArray<FFUPolygon>& Polygons, FColor Color, 
		float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	
	void DrawDebugSweptSphere(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation, 
		float Radius, FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
	void DrawDebugSweptSphereFrame(const UWorld* World, const FVector& StartLocation, const FVector& EndLocation, 
		float Radius, FColor Color, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchID = 0);
}

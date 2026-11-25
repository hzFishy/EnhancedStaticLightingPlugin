// By hzFishy - 2026 - Do whatever you want with it.

#pragma once


namespace ESL::Editor::Utils
{
	FString WorldPersistentLevelToString(const UWorld* World);
	
	FString LevelToSting(const ULevel* Level);
	
	
	EAppReturnType::Type OpenDefaultWarningDialogWindow(const FString& MsgText, EAppMsgType::Type MsgType = EAppMsgType::Ok, const FString& WindowTitle = "Warning");
	
	EAppReturnType::Type OpenDialogWindow(EAppMsgCategory MsgCategory, EAppMsgType::Type MsgType, const FString& MsgText, const FString& WindowTitle = "Info");
	
	
	int32 GetMeshBuilDataNum(UMapBuildDataRegistry* MapBuildDataRegistry);
	
	int32 GetLightBuilDataNum(UMapBuildDataRegistry* MapBuildDataRegistry);
	
	int32 GetLevelPrecomputedLightVolumeBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry);
	
	int32 GetLevelPrecomputedVolumetricLightmapBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry);
	
	int32 GetReflectionCaptureBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry);
	
	int32 GetSkyAtmosphereBuildDataNum(UMapBuildDataRegistry* MapBuildDataRegistry);
	
	
	void DetailedLightComponentDebugDraw(ULightComponentBase* LightComponent, FColor Color, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchId = 0);
	
	void DetailedPrimitiveComponentDebugDraw(UPrimitiveComponent* PrimitiveComponent, FColor PointColor, FColor LineColor, float Time, float Thickness = 2, uint8 DepthPriority = 0, uint32 BatchId = 0);
	
	
	FLinearColor GetColorVariation();

}

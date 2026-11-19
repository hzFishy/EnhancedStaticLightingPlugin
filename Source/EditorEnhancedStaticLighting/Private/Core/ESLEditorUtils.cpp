// By hzFishy - 2026 - Do whatever you want with it.


#include "Core/ESLEditorUtils.h"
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
}

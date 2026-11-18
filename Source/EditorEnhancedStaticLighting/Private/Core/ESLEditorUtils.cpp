// By hzFishy - 2026 - Do whatever you want with it.


#include "Core/ESLEditorUtils.h"
#include "Engine/MapBuildDataRegistry.h"
#include "ThirdParty/BMPrivateAccess.h"

using FMeshBuildDataType = TMap<FGuid, FMeshMapBuildData>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, MeshBuildData, FMeshBuildDataType);

using FLightComponentBuildDataType = TMap<FGuid, FLightComponentMapBuildData>;
DEFINE_PRIVATE_MEMBER_ACCESSOR(UMapBuildDataRegistry, LightBuildData, FLightComponentBuildDataType);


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
}

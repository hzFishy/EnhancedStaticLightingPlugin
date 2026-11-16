// By hzFishy - 2026 - Do whatever you want with it.


#include "Core/ESLEditorUtils.h"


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
}

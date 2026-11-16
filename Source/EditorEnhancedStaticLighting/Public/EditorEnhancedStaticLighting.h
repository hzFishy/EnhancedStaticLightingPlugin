// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "Modules/ModuleManager.h"

class FEditorEnhancedStaticLightingModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
    
protected:
    void RegisterTabSpawner();
    
    TSharedRef<FExtender> OnExtendLevelEditorBuildMenu(const TSharedRef<FUICommandList> CommandList);
    
    void CreateBuildMenu(FMenuBuilder& Builder);
    
    TSharedRef<SDockTab> SpawnDashboardTab(const FSpawnTabArgs& Args);
};

// By hzFishy - 2026 - Do whatever you want with it.

#include "EditorEnhancedStaticLighting.h"
#include "LevelEditor.h"
#include "Core/ESLEditorEnhancedStaticLightingDashboard.h"

#define LOCTEXT_NAMESPACE "FEditorEnhancedStaticLightingModule"

namespace ESL::Editor
{
	inline FName DashboardName = "ESLDashboard";
}


void FEditorEnhancedStaticLightingModule::StartupModule()
{
	FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
	LevelEditorModule.OnTabManagerChanged().AddRaw(this, &FEditorEnhancedStaticLightingModule::RegisterTabSpawner);
	auto BuildMenuExtender = FLevelEditorModule::FLevelEditorMenuExtender::CreateRaw(this, &FEditorEnhancedStaticLightingModule::OnExtendLevelEditorBuildMenu);
	LevelEditorModule.GetAllLevelEditorToolbarBuildMenuExtenders().Add(BuildMenuExtender);
	
	UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Build");
	FToolMenuSection& Section = Menu->FindOrAddSection("LevelEditorLighting");
	
	FUIAction OpenTabAction(
	FExecuteAction::CreateLambda([]()
		{
			FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
			TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();
			LevelEditorTabManager->TryInvokeTab(ESL::Editor::DashboardName);
		}), 
		FCanExecuteAction(),
		FGetActionCheckState::CreateLambda([] ()
		{
			FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
			TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();
			return LevelEditorTabManager->FindExistingLiveTab(ESL::Editor::DashboardName).IsValid() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
		})
	);
	
	Section.AddMenuEntry(
		NAME_None, 
		INVTEXT("Enhanced Static Lighting Dashboard"),
		INVTEXT("Open the Enhanced Static Lighting Dashboard"), 
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Level.LightingScenarioIcon16x"), 
		OpenTabAction,
		EUserInterfaceActionType::Button
	);

}

void FEditorEnhancedStaticLightingModule::ShutdownModule()
{
    
}

void FEditorEnhancedStaticLightingModule::RegisterTabSpawner()
{
	FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
	TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();

	FTabSpawnerEntry& SpawnerEntry = LevelEditorTabManager->RegisterTabSpawner(
		ESL::Editor::DashboardName, 
		FOnSpawnTab::CreateRaw(this, &FEditorEnhancedStaticLightingModule::SpawnDashboardTab)
	);
	SpawnerEntry.SetDisplayName(INVTEXT("Enhanced Static Lighting Dashboard"));
	SpawnerEntry.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "Level.LightingScenarioIcon16x"));
	SpawnerEntry.SetMenuType(ETabSpawnerMenuType::Hidden);
}

TSharedRef<FExtender> FEditorEnhancedStaticLightingModule::OnExtendLevelEditorBuildMenu(const TSharedRef<FUICommandList> CommandList)
{
	TSharedRef<FExtender> Extender(new FExtender());

	Extender->AddMenuExtension("LevelEditorLighting", EExtensionHook::First, nullptr,
		FMenuExtensionDelegate::CreateRaw(this, &FEditorEnhancedStaticLightingModule::CreateBuildMenu));
	
	return Extender;
}

void FEditorEnhancedStaticLightingModule::CreateBuildMenu(FMenuBuilder& Builder)
{
	FUIAction OpenTabAction(
		FExecuteAction::CreateLambda([] ()
		{
			FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
			TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();
			LevelEditorTabManager->TryInvokeTab(ESL::Editor::DashboardName);
		}),
		FCanExecuteAction(),
		FGetActionCheckState::CreateLambda([] ()
		{
			FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
			TSharedPtr<FTabManager> LevelEditorTabManager = LevelEditorModule.GetLevelEditorTabManager();
			return LevelEditorTabManager->FindExistingLiveTab(ESL::Editor::DashboardName).IsValid() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
		})
	);
	
	Builder.AddMenuEntry(
		INVTEXT("Enhanced Static Lighting Dashboard"),
		INVTEXT("Open the Enhanced Static Lighting Dashboard"), 
		FSlateIcon(FAppStyle::GetAppStyleSetName(), "Level.LightingScenarioIcon16x"), 
		OpenTabAction,
		NAME_None, EUserInterfaceActionType::Button
	);
}

TSharedRef<SDockTab> FEditorEnhancedStaticLightingModule::SpawnDashboardTab(const FSpawnTabArgs& Args)
{
	TSharedRef<SDockTab> DashboardNomadTab = SNew(SDockTab)
		.Label(INVTEXT("Enhanced Static Lighting Dashboard"))
		.TabRole(NomadTab);
	
	TSharedRef<SESLEditorEnhancedStaticLightingDashboard> DahsboardWidget = SNew(SESLEditorEnhancedStaticLightingDashboard, DashboardNomadTab);
	DashboardNomadTab->SetContent(DahsboardWidget);
	
	return DashboardNomadTab;
}

#undef LOCTEXT_NAMESPACE
    
IMPLEMENT_MODULE(FEditorEnhancedStaticLightingModule, EditorEnhancedStaticLighting)
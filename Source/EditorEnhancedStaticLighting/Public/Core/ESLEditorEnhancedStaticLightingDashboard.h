// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "Widgets/Docking/SDockTab.h"
class UESLEditorEnhancedStaticLightingSubsystem;


class EDITORENHANCEDSTATICLIGHTING_API SESLEditorEnhancedStaticLightingDashboard : public SDockTab
{
	
	/*----------------------------------------------------------------------------
		Properties
	----------------------------------------------------------------------------*/
protected:
	UESLEditorEnhancedStaticLightingSubsystem* StaticLightingSubsystem;
	
	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
public:
	SLATE_BEGIN_ARGS(SESLEditorEnhancedStaticLightingDashboard)
	{}
	SLATE_END_ARGS()
	
	SESLEditorEnhancedStaticLightingDashboard();
	
	void Construct(const FArguments& InArgs);
	
protected:
	UWorld* GetWorld() const;
};

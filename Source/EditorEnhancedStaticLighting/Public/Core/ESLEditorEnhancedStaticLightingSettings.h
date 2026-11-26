// By hzFishy - 2026 - Do whatever you want with it.

#pragma once

#include "Engine/DeveloperSettings.h"
#include "ESLEditorEnhancedStaticLightingSettings.generated.h"


UCLASS(Config=EditorPerProjectUserSettings, DefaultConfig, DisplayName="Editor Enhanced Static Lighting Settings")
class EDITORENHANCEDSTATICLIGHTING_API UESLEditorEnhancedStaticLightingSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UESLEditorEnhancedStaticLightingSettings();
	
	
	UPROPERTY(Config, EditAnywhere, Category="EnhancedStaticLighting|DebugDraw|Light")
	FColor DetailedLightComponentDebugDrawColor;
	
	UPROPERTY(Config, EditAnywhere, Category="EnhancedStaticLighting|DebugDraw|Light")
	float DetailedLightComponentDebugDrawThickness;
	
	UPROPERTY(Config, EditAnywhere, Category="EnhancedStaticLighting|DebugDraw|Primitive")
	FColor DetailedPrimitiveComponentDebugDrawPointColor;
	
	UPROPERTY(Config, EditAnywhere, Category="EnhancedStaticLighting|DebugDraw|Primitive")
	FColor DetailedPrimitiveComponentDebugDrawLineColor;
	
	UPROPERTY(Config, EditAnywhere, Category="EnhancedStaticLighting|DebugDraw|Primitive")
	float DetailedPrimitiveComponentDebugDrawThickness;
	
	
	virtual FName GetCategoryName() const override { return "Plugins"; };
};

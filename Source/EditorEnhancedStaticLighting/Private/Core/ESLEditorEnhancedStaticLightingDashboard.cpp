// By hzFishy - 2026 - Do whatever you want with it.

#include "Core/ESLEditorEnhancedStaticLightingDashboard.h"
#include "SlateOptMacros.h"
#include "SNegativeActionButton.h"
#include "Core/ESLEditorEnhancedStaticLightingSubsystem.h"
#include "Engine/Font.h"
#include "Widgets/Layout/SWrapBox.h"


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION

	
	/*----------------------------------------------------------------------------
		Defaults
	----------------------------------------------------------------------------*/
SESLEditorEnhancedStaticLightingDashboard::SESLEditorEnhancedStaticLightingDashboard(): 
	StaticLightingSubsystem(nullptr)
{}

void SESLEditorEnhancedStaticLightingDashboard::Construct(const FArguments& InArgs)
{
	StaticLightingSubsystem = GEditor->GetEditorSubsystem<UESLEditorEnhancedStaticLightingSubsystem>();
	
	ChildSlot
	[
		SNew(SVerticalBox)
			+SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(15))
				[
					SNew(STextBlock)
						.Text(INVTEXT("Enhanced Static Lighting Dashboard"))
						.Justification(ETextJustify::Center)
						.Font(FSlateFontInfo(GEditor->GetLargeFont(), 20))
				]
			+SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SWrapBox)
						.Orientation(Orient_Horizontal)
						.HAlign(HAlign_Fill)
						.InnerSlotPadding(FVector2D(5, 5))
						.UseAllottedSize(true)
						+SWrapBox::Slot()
						.Padding(FMargin(5))
						[
							SNew(SNegativeActionButton)
								.Text(INVTEXT("Invalidate all levels static lighting baked data"))
								.ActionButtonStyle(EActionButtonStyle::Error)
								.OnClicked_Lambda([this] ()
								{
									// warn before confirming
									EAppReturnType::Type Response = FMessageDialog::Open(
										EAppMsgCategory::Warning, 
										EAppMsgType::OkCancel, 
										INVTEXT("You are about to clear the static lighting baked data for all levels.\nAre you sure?"), 
										INVTEXT("Warning")
									);
									
									if (Response == EAppReturnType::Ok)
									{
										StaticLightingSubsystem->InvalidateAllLevelsLightingBakedData();
									}
									return FReply::Handled();
								})
						]
						+SWrapBox::Slot()
						.Padding(FMargin(5))
						[
							SNew(SNegativeActionButton)
								.Text(INVTEXT("Invalidate all visible levels static lighting baked data"))
								.ActionButtonStyle(EActionButtonStyle::Error)
								.OnClicked_Lambda([this] ()
								{
									FString VisibleLevelsString;
									for (int32 LevelIndex = 0; LevelIndex < GetWorld()->GetNumLevels(); LevelIndex++)
									{
										ULevel* Level = GetWorld()->GetLevel(LevelIndex);
										
										if (Level->bIsVisible)
										{
											FString FullName = FPackageName::GetShortName(Level->GetPackage()->GetName());
											VisibleLevelsString.Append(FullName);
										
											if (LevelIndex < GetWorld()->GetNumLevels() - 1)
											{
												VisibleLevelsString.Append(", ");
											}
										}
									}
									
									if (VisibleLevelsString.IsEmpty())
									{
										EAppReturnType::Type Response = FMessageDialog::Open(
											EAppMsgCategory::Warning, 
											EAppMsgType::Ok, 
											INVTEXT("No levels are visible"), 
											INVTEXT("Warning")
										);
									}
									else
									{
										// warn before confirming
										EAppReturnType::Type Response = FMessageDialog::Open(
											EAppMsgCategory::Warning, 
											EAppMsgType::OkCancel, 
											FText::FromString(FString::Printf(
												TEXT("You are about to clear the static lighting baked data for all currently visible levels (%s).\nAre you sure?"),
												*VisibleLevelsString)),
											INVTEXT("Warning")
										);
										
										if (Response == EAppReturnType::Ok)
										{
											StaticLightingSubsystem->InvalidateAllVisibleLevelsLightingBakedData();
										}
									}
									
									return FReply::Handled();
								})
						]
						+SWrapBox::Slot()
						.Padding(FMargin(5))
						[
							SNew(SNegativeActionButton)
								.Text(INVTEXT("Clear selected level(s) static lighting baked data"))
								.ActionButtonStyle(EActionButtonStyle::Error)
								.OnClicked_Lambda([this] ()
								{
									FString SelectedLevelsString;
									TArray<ULevel*> SelectedLevels;
									const TArray<TObjectPtr<ULevel>>& SelectedLevelsPtr = GetWorld()->GetSelectedLevels();
									
									if (SelectedLevelsPtr.IsEmpty())
									{
										EAppReturnType::Type Response = FMessageDialog::Open(
											EAppMsgCategory::Warning, 
											EAppMsgType::Ok, 
											INVTEXT("No selected levels"), 
											INVTEXT("Warning")
										);
									}
									else
									{
										SelectedLevels.Reserve(SelectedLevelsPtr.Num());
										for (int32 i = 0; i < SelectedLevelsPtr.Num(); ++i)
										{
											SelectedLevels.Add(SelectedLevelsPtr[i].Get());
											
											FString FullName = FPackageName::GetShortName(SelectedLevelsPtr[i]->GetPackage()->GetName());
											SelectedLevelsString.Append(FullName);
										
											if (i < SelectedLevelsPtr.Num() - 1)
											{
												SelectedLevelsString.Append(", ");
											}
										}
									
										// warn before confirming
										EAppReturnType::Type Response = FMessageDialog::Open(
											EAppMsgCategory::Warning, 
											EAppMsgType::OkCancel, 
											FText::FromString(FString::Printf(
												TEXT("You are about to clear the static lighting baked data for all currently selected levels (%s).\nAre you sure?"), 
												*SelectedLevelsString)), 
											INVTEXT("Warning")
										);
										
										if (Response == EAppReturnType::Ok)
										{
											StaticLightingSubsystem->InvalidateSpecificLevelsLightingBakedData(SelectedLevels);
										}
									}
										
									return FReply::Handled();
								})
						]
				]
	]; 
}

UWorld* SESLEditorEnhancedStaticLightingDashboard::GetWorld() const
{
	return StaticLightingSubsystem->GetCurrentWorld();
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

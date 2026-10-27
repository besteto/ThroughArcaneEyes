// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeMenuWidget.h"
#include "UI/TaeButton.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Input/CommonUIActionRouterBase.h"
#include "Kismet/KismetSystemLibrary.h"

bool UTaeMenuWidget::Initialize()
{
	if (!WidgetTree && !HasAnyFlags(RF_ClassDefaultObject))
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
		BuildLayout();
	}
	return Super::Initialize();
}

void UTaeMenuWidget::BuildLayout()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Root;

	// Dim the world behind the menu
	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>();
	Backdrop->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	UOverlaySlot* BackdropSlot = Root->AddChildToOverlay(Backdrop);
	BackdropSlot->SetHorizontalAlignment(HAlign_Fill);
	BackdropSlot->SetVerticalAlignment(VAlign_Fill);

	Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UOverlaySlot* ColumnSlot = Root->AddChildToOverlay(Column);
	ColumnSlot->SetHorizontalAlignment(HAlign_Center);
	ColumnSlot->SetVerticalAlignment(VAlign_Center);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
	Title->SetText(GetTitle());
	Title->SetJustification(ETextJustify::Center);
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.95f, 0.88f)));
	FSlateFontInfo Font = Title->GetFont();
	Font.Size = 48;
	Title->SetFont(Font);
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 32.f));

	BuildButtons();
}

UTaeButton* UTaeMenuWidget::AddButton(const FText& InLabel)
{
	UTaeButton* Button = WidgetTree->ConstructWidget<UTaeButton>(UTaeButton::StaticClass());
	Button->SetLabel(InLabel);
	UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Button);
	ButtonSlot->SetPadding(FMargin(0.f, 6.f));
	ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
	if (!FirstButton)
	{
		FirstButton = Button;
	}
	return Button;
}

TOptional<FUIInputConfig> UTaeMenuWidget::GetDesiredInputConfig() const
{
	return FUIInputConfig(ECommonInputMode::Menu, EMouseCaptureMode::NoCapture);
}

void UTaeMenuWidget::NativeOnActivated()
{
	Super::NativeOnActivated();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetPause(true);
	}
}

void UTaeMenuWidget::NativeOnDeactivated()
{
	Super::NativeOnDeactivated();
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetPause(false);
	}

	// CommonUI keeps the last config when no activatable is left, so restore game input explicitly
	if (UCommonUIActionRouterBase* Router = UCommonUIActionRouterBase::Get(*this))
	{
		Router->SetActiveUIInputConfig(FUIInputConfig(ECommonInputMode::Game, EMouseCaptureMode::CapturePermanently), this);
	}
}

UWidget* UTaeMenuWidget::NativeGetDesiredFocusTarget() const
{
	return FirstButton;
}

void UTaeMenuWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

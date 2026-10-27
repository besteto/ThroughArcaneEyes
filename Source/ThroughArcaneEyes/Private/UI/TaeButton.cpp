// Copyright © 2026 Helen Allien Poe. See LICENSE.

#include "UI/TaeButton.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"

namespace
{
	FSlateBrush MakeRoundedBrush(const FLinearColor& Fill)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.CornerRadii = FVector4(6.f, 6.f, 6.f, 6.f);
		return Brush;
	}
}

UTaeButtonStyle::UTaeButtonStyle()
{
	NormalBase = MakeRoundedBrush(FLinearColor(0.05f, 0.08f, 0.07f, 0.85f));
	NormalHovered = MakeRoundedBrush(FLinearColor(0.12f, 0.30f, 0.22f, 0.95f));
	NormalPressed = MakeRoundedBrush(FLinearColor(0.20f, 0.45f, 0.32f, 1.f));
	Disabled = MakeRoundedBrush(FLinearColor(0.05f, 0.05f, 0.05f, 0.5f));
	ButtonPadding = FMargin(24.f, 10.f);
	MinWidth = 280;
	MinHeight = 56;
}

UTaeButton::UTaeButton()
{
	Style = UTaeButtonStyle::StaticClass();
}

bool UTaeButton::Initialize()
{
	// Build the content before Super wraps WidgetTree->RootWidget in the internal button
	if (!WidgetTree && !HasAnyFlags(RF_ClassDefaultObject))
	{
		WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
		Label = WidgetTree->ConstructWidget<UTextBlock>();
		Label->SetJustification(ETextJustify::Center);
		Label->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.95f, 0.88f)));
		FSlateFontInfo Font = Label->GetFont();
		Font.Size = 22;
		Label->SetFont(Font);
		WidgetTree->RootWidget = Label;
	}
	return Super::Initialize();
}

void UTaeButton::SetLabel(const FText& InLabel)
{
	if (Label)
	{
		Label->SetText(InLabel);
	}
}

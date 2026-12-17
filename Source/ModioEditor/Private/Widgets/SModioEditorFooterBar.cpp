/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/SModioEditorFooterBar.h"

#include "ModioEditorWindowStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

void SModioEditorFooterBar::Construct(const FArguments& InArgs)
{
    TSharedPtr<SHorizontalBox> LeftButtons;
    TSharedPtr<SHorizontalBox> CenterButtons;
    TSharedPtr<SHorizontalBox> RightButtons;

	// clang-format off
    ChildSlot
    [
        SNew(SOverlay)
        + SOverlay::Slot()
        .HAlign(HAlign_Left)
        .VAlign(VAlign_Center)
        [
            SAssignNew(LeftButtons, SHorizontalBox)
        ]
        + SOverlay::Slot()
        .HAlign(HAlign_Center)
        .VAlign(VAlign_Center)
        [
            SAssignNew(CenterButtons, SHorizontalBox)
        ]
        + SOverlay::Slot()
        .HAlign(HAlign_Right)
        .VAlign(VAlign_Center)
        [
            SAssignNew(RightButtons, SHorizontalBox)
        ]
    ];
	// clang-format on

    for (const FModioEditorFooterButtonConfig& ButtonConfig : InArgs._Buttons)
    {
        TSharedPtr<SHorizontalBox> TargetContainer = LeftButtons;
        switch (ButtonConfig.HorizontalAlignment)
        {
            case HAlign_Center:
                TargetContainer = CenterButtons;
                break;
            case HAlign_Right:
                TargetContainer = RightButtons;
                break;
            case HAlign_Left:
            case HAlign_Fill:
            default:
                TargetContainer = LeftButtons;
                break;
        }

        if (TargetContainer.IsValid())
		{
			// clang-format off
            TargetContainer->AddSlot()
            .AutoWidth()
            .Padding(FMargin(2.f, 0.f))
            [
                CreateButtonWidget(ButtonConfig)
            ];
	        // clang-format on
        }
    }
}

TSharedRef<SWidget> SModioEditorFooterBar::CreateButtonWidget(const FModioEditorFooterButtonConfig& ButtonConfig) const
{
    const FName StyleName = ButtonConfig.ButtonStyleName.IsNone()
        ? FModioEditorWindowStyle::ButtonStyleName_NavigationButton
        : ButtonConfig.ButtonStyleName;

	// clang-format off
    return SNew(SButton)
        .ButtonStyle(&FModioEditorWindowStyle::Get().GetWidgetStyle<FButtonStyle>(StyleName))
        .ContentPadding(FModioEditorWindowStyle::GetButtonPadding())
        .Visibility(ButtonConfig.Visibility)
        .IsEnabled(ButtonConfig.IsEnabled)
        .ForegroundColor(ButtonConfig.ForegroundColor)
        .OnClicked(ButtonConfig.OnClicked)
        [
            SNew(STextBlock)
            .Text(ButtonConfig.Text)
            .Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_Button))
            .Justification(ETextJustify::Center)
        ];
	// clang-format on
}

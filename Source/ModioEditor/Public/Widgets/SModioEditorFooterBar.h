/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "CoreMinimal.h"
#include "Input/Reply.h"
#include "Misc/Attribute.h"
#include "Styling/SlateColor.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SCompoundWidget.h"

struct MODIOEDITOR_API FModioEditorFooterButtonConfig
{
    FText Text;
    FOnClicked OnClicked;
    FName ButtonStyleName;
    EHorizontalAlignment HorizontalAlignment = HAlign_Left;
    TAttribute<EVisibility> Visibility = EVisibility::Visible;
    TAttribute<bool> IsEnabled = true;
    FSlateColor ForegroundColor = FSlateColor::UseForeground();

    FModioEditorFooterButtonConfig() = default;

    FModioEditorFooterButtonConfig(FText InText, FOnClicked InOnClicked, FName InButtonStyleName,
        EHorizontalAlignment InHorizontalAlignment = HAlign_Left)
        : Text(MoveTemp(InText))
        , OnClicked(MoveTemp(InOnClicked))
        , ButtonStyleName(MoveTemp(InButtonStyleName))
        , HorizontalAlignment(InHorizontalAlignment)
    {
    }
};

class MODIOEDITOR_API SModioEditorFooterBar : public SCompoundWidget
{
public:
    SLATE_BEGIN_ARGS(SModioEditorFooterBar) {}
        SLATE_ARGUMENT(TArray<FModioEditorFooterButtonConfig>, Buttons)
    SLATE_END_ARGS()

    void Construct(const FArguments& InArgs);

private:
    TSharedRef<SWidget> CreateButtonWidget(const FModioEditorFooterButtonConfig& ButtonConfig) const;
};

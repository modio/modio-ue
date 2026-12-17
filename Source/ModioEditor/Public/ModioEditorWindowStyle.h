/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "CoreMinimal.h"
#include "Textures/SlateIcon.h"
#include "Styling/SlateStyle.h"

/**  */
class MODIOEDITOR_API FModioEditorWindowStyle
{
public:
	static const FName BrushName_HeaderBackground;
	static const FName BrushName_PanelBackground;
	static const FName BrushName_Background;
	static const FName BrushName_BoldSeparator;
	static const FName BrushName_WhiteCog;

	static const FName FontName_HeaderLarge;
	static const FName FontName_HeaderSmall;
	static const FName FontName_Normal;
	static const FName FontName_SubText;
	static const FName FontName_Button;

    static const FName IconName_ToolsDropdown;

	static const FName ButtonStyleName_NavigationButton;
	static const FName ButtonStyleName_NavigationButtonProminent;

	/** @return The Slate style set */
	static const ISlateStyle& Get();
	static void Initialize();
	static void Shutdown();

	/** reloads textures used by slate renderer */
	static void ReloadTextures();

	static const FSlateBrush* GetBrush(FName BrushName);
	static FSlateFontInfo GetFontStyle(FName FontName, TOptional<FName> FaceName = TOptional<FName>(), TOptional<int32> Size = TOptional<int32>());
	static FName GetStyleSetName();
	static FSlateIcon GetDynamicIcon(FName BrushName, UObject* ResourceObject, const FVector2D& IconSize = FVector2D(16.0f, 16.0f));

	
	static FMargin GetPanelPadding();
	static FMargin GetFooterPadding();
	static FMargin GetButtonPadding();

private:
	static TSharedRef< class FSlateStyleSet > Create();
	static TSharedPtr<class FSlateStyleSet> StyleInstance;
};
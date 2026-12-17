/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "ModioEditorWindowStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Brushes/SlateColorBrush.h"
#include "Slate/SlateGameResources.h"
#include "Interfaces/IPluginManager.h"

namespace
{
	const FMargin PanelPadding = FMargin(2.5f);
	const FMargin FooterPadding = FMargin(10.f, 10.f);
	const FMargin ButtonPadding = FMargin(4.f, 4.f);

	// Colour constants to be used uniformly across the plugin's editor windows.
	const FLinearColor ModioColourSkyBlue = FLinearColor(FColor(7, 193, 216, 255));

	const FLinearColor ButtonColourBlueNormal = FLinearColor(FColor(0, 111, 224, 255)) ;
	const FLinearColor ButtonColourBlueHovered = ModioColourSkyBlue;
	const FLinearColor ButtonColourBluePressed = ButtonColourBlueNormal;
	const FLinearColor ButtonColourBlueDisabled = FLinearColor(FColor(12, 69, 125, 255));

	const FLinearColor ButtonColourGreyNormal = FLinearColor(FColor(56, 56, 56, 255));
	const FLinearColor ButtonColourGreyHovered = FLinearColor(FColor(140, 140, 140, 255));
	const FLinearColor ButtonColourGreyPressed = ButtonColourGreyNormal;
	const FLinearColor ButtonColourGreyDisabled = FLinearColor(FColor(88, 88, 88, 255));
} // namespace

TSharedPtr< FSlateStyleSet > FModioEditorWindowStyle::StyleInstance = NULL;

// Brush style names
const FName FModioEditorWindowStyle::BrushName_HeaderBackground(TEXT("ModioEditorWindow.Brush.HeaderBackground"));
const FName FModioEditorWindowStyle::BrushName_PanelBackground(TEXT("ModioEditorWindow.Brush.PanelBackground"));
const FName FModioEditorWindowStyle::BrushName_Background(TEXT("ModioEditorWindow.Brush.Background"));
const FName FModioEditorWindowStyle::BrushName_BoldSeparator(TEXT("ModioEditorWindow.Brush.BoldSeparator"));
const FName FModioEditorWindowStyle::BrushName_WhiteCog(TEXT("ModioEditorWindow.Brush.WhiteCog"));

// Icon style names
const FName FModioEditorWindowStyle::IconName_ToolsDropdown(TEXT("ModioEditorWindow.ModioEditorToolsDropdown"));

// Font style names
const FName FModioEditorWindowStyle::FontName_HeaderLarge(TEXT("ModioEditorWindow.Font.HeaderLarge"));
const FName FModioEditorWindowStyle::FontName_HeaderSmall(TEXT("ModioEditorWindow.Font.HeaderSmall"));
const FName FModioEditorWindowStyle::FontName_Normal(TEXT("ModioEditorWindow.Font.Normal"));
const FName FModioEditorWindowStyle::FontName_SubText(TEXT("ModioEditorWindow.Font.SubText"));
const FName FModioEditorWindowStyle::FontName_Button(TEXT("ModioEditorWindow.Font.Button"));

// Button style names
const FName FModioEditorWindowStyle::ButtonStyleName_NavigationButton(TEXT("ModioEditorWindow.NavigationButton"));
const FName FModioEditorWindowStyle::ButtonStyleName_NavigationButtonProminent(TEXT("ModioEditorWindow.NavigationButtonProminent"));

void FModioEditorWindowStyle::Initialize()
{
	if (!StyleInstance.IsValid())
	{
		StyleInstance = Create();
		FSlateStyleRegistry::RegisterSlateStyle(*StyleInstance);
	}
}

void FModioEditorWindowStyle::Shutdown()
{
  if (StyleInstance.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleInstance);
		ensure(StyleInstance.IsUnique());
		StyleInstance.Reset();
	}
}

FName FModioEditorWindowStyle::GetStyleSetName()
{
	static FName StyleSetName(TEXT("ModioEditorWindowStyle"));
	return StyleSetName;
}

#define IMAGE_BRUSH( RelativePath, ... ) FSlateImageBrush( Style->RootToContentDir( RelativePath, TEXT(".png") ), __VA_ARGS__ )
#define BOX_BRUSH( RelativePath, ... ) FSlateBoxBrush( Style->RootToContentDir( RelativePath, TEXT(".png") ), __VA_ARGS__ )
#define BORDER_BRUSH( RelativePath, ... ) FSlateBorderBrush( Style->RootToContentDir( RelativePath, TEXT(".png") ), __VA_ARGS__ )
#define TTF_FONT( RelativePath, ... ) FSlateFontInfo( Style->RootToContentDir( RelativePath, TEXT(".ttf") ), __VA_ARGS__ )
#define OTF_FONT( RelativePath, ... ) FSlateFontInfo( Style->RootToContentDir( RelativePath, TEXT(".otf") ), __VA_ARGS__ )

const FVector2D Icon16x16(16.0f, 16.0f);
const FVector2D Icon20x20(20.0f, 20.0f);
const FVector2D Icon40x40(40.0f, 40.0f);

TSharedRef<FSlateStyleSet> FModioEditorWindowStyle::Create()
{
	TSharedRef<FSlateStyleSet> Style = MakeShareable(new FSlateStyleSet("ModioEditorWindowStyle"));
	Style->SetContentRoot(IPluginManager::Get().FindPlugin("Modio")->GetBaseDir() /
						  TEXT("Source/ModioEditor/Resources"));

	Style->Set(IconName_ToolsDropdown, new IMAGE_BRUSH(TEXT("ButtonIcon_40x"), Icon40x40));

	FSlateBrush* HeaderBackgroundBrush = new FSlateBrush();
	HeaderBackgroundBrush->TintColor = FLinearColor(0.025f, 0.025f, 0.025f, 1.f);
	HeaderBackgroundBrush->SetImageSize(FVector2D(64.f, 64.f));
	Style->Set(BrushName_HeaderBackground, HeaderBackgroundBrush);

	FSlateBrush* PanelBackgroundBrush = new FSlateBrush();
	PanelBackgroundBrush->TintColor = FLinearColor(0.015f, 0.015f, 0.015f, 1.f);
	Style->Set(BrushName_PanelBackground, PanelBackgroundBrush);

	FSlateBrush* BoldSeparatorBrush = new FSlateBrush();
	BoldSeparatorBrush->TintColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.0f);
	Style->Set(BrushName_BoldSeparator, BoldSeparatorBrush);

	FSlateBrush* BackgroundBrush = new FSlateBrush();
#if ENGINE_MAJOR_VERSION >= 5
	BackgroundBrush->TintColor = FLinearColor(0.01f, 0.01f, 0.01f, 1.f);
#else
	BackgroundBrush->TintColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.f);
#endif
	Style->Set(BrushName_Background, BackgroundBrush);
	Style->Set(FontName_HeaderLarge, GetFontStyle("EmbossedText", FName("Bold"), 16));
	Style->Set(FontName_HeaderSmall, GetFontStyle("EmbossedText", FName("Bold"), 12));
	Style->Set(FontName_Normal, GetFontStyle("EmbossedText", FName("Normal"), 10));
	Style->Set(FontName_SubText, GetFontStyle("EmbossedText", FName("Normal"), 8));
	Style->Set(FontName_Button, GetFontStyle("EmbossedText", FName("Bold"), 10));

	Style->Set(BrushName_WhiteCog,
			   new FSlateImageBrush(
				   TSoftObjectPtr<UObject>(FSoftObjectPath("/Modio/GettingStarted/T_cog_D.T_cog_D")).LoadSynchronous(),
				   FVector2D(32.f, 32.f)));

	// Buttons we would display in our editor windows to run actions, i.e. to: refresh window, go back, etc.
	FButtonStyle ActionButton = FAppStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
	ActionButton.SetNormal(FSlateColorBrush(ButtonColourGreyNormal))
		.SetHovered(FSlateColorBrush(ButtonColourGreyHovered))
		.SetPressed(FSlateColorBrush(ButtonColourGreyPressed))
		.SetDisabled(FSlateColorBrush(ButtonColourGreyDisabled))
		.SetNormalForeground(FSlateColor::UseForeground())
		.SetHoveredForeground(FSlateColor::UseForeground())
		.SetPressedForeground(FSlateColor::UseForeground())
		.SetDisabledForeground(FSlateColor::UseSubduedForeground());

	// A more prominent action button to call for attention, i.e. "Submit Files" compared to a "Cancel" button.
	FButtonStyle ActionButtonProminent = FAppStyle::Get().GetWidgetStyle<FButtonStyle>("Button");
	ActionButtonProminent.SetNormal(FSlateColorBrush(ButtonColourBlueNormal))
		.SetHovered(FSlateColorBrush(ButtonColourBlueHovered))
		.SetPressed(FSlateColorBrush(ButtonColourBluePressed))
		.SetDisabled(FSlateColorBrush(ButtonColourBlueDisabled))
		.SetNormalForeground(FSlateColor::UseForeground())
		.SetHoveredForeground(FSlateColor::UseForeground())
		.SetPressedForeground(FSlateColor::UseForeground())
		.SetDisabledForeground(FSlateColor::UseSubduedForeground());

	Style->Set(ButtonStyleName_NavigationButton, ActionButton);
	Style->Set(ButtonStyleName_NavigationButtonProminent, ActionButtonProminent);
	return Style;
}

#undef IMAGE_BRUSH
#undef BOX_BRUSH
#undef BORDER_BRUSH
#undef TTF_FONT
#undef OTF_FONT

void FModioEditorWindowStyle::ReloadTextures()
{
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().GetRenderer()->ReloadTextureResources();
	}
}

const ISlateStyle& FModioEditorWindowStyle::Get()
{
	return *StyleInstance;
}

const FSlateBrush* FModioEditorWindowStyle::GetBrush(FName BrushName)
{
	return Get().GetBrush(BrushName);
}

FSlateFontInfo FModioEditorWindowStyle::GetFontStyle(FName FontName, TOptional<FName> FaceName /*= TOptional<FName>()*/, TOptional<int32> Size /*= TOptional<int32>()*/)
{
	FSlateFontInfo FontInfo;

	if (StyleInstance.IsValid())
	{
		FontInfo = Get().GetFontStyle(FontName);
	}
	else
	{
		FontInfo = FCoreStyle::Get().GetFontStyle(FontName);
	}

	if (FaceName.IsSet())
	{
		FontInfo.TypefaceFontName = FaceName.GetValue();
	}
	if (Size.IsSet())
	{
		FontInfo.Size = static_cast<float>(Size.GetValue());
	}
	return FontInfo;
}

FMargin FModioEditorWindowStyle::GetPanelPadding()
{
	return PanelPadding;
}

FMargin FModioEditorWindowStyle::GetFooterPadding()
{
	return FooterPadding;
}
FMargin FModioEditorWindowStyle::GetButtonPadding()
{
	return ButtonPadding;
}

FSlateIcon FModioEditorWindowStyle::GetDynamicIcon(FName BrushName, UObject* ResourceObject, const FVector2D& IconSize)
{
	if (!StyleInstance.IsValid() || ResourceObject == nullptr || BrushName.IsNone())
	{
		return FSlateIcon();
	}

	static TSet<FName> RegisteredDynamicBrushes;
	if (!RegisteredDynamicBrushes.Contains(BrushName))
	{
		FSlateBrush* Brush = new FSlateBrush();
		Brush->DrawAs = ESlateBrushDrawType::Image;
		Brush->ImageSize = IconSize;
		Brush->SetResourceObject(ResourceObject);
		StyleInstance->Set(BrushName, Brush);
		RegisteredDynamicBrushes.Add(BrushName);
	}

	return FSlateIcon(GetStyleSetName(), BrushName);
}
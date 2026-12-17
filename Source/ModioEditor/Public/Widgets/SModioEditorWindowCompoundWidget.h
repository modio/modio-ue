/*
 *  Copyright (C) 2024 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "Brushes/SlateDynamicImageBrush.h"
#include "Brushes/SlateImageBrush.h"
#include "CoreMinimal.h"
#include "ModioEditor.h"
#include "Types/ModioErrorCode.h"
#include "Types/ModioGameInfo.h"
#include "Types/ModioUser.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"

class UModioSubsystem;
class UModioBrowseModsObject;
struct FModioModInfo;
struct FModioModID;
struct FModioErrorCode;
struct FModioBrowseModFileStruct;
struct FModioModManagementEvent;

/**
 * @brief A compound widget class used for Modio Editor Functionality to upload and edit mods with detail
 * customizations.
 */
class MODIOEDITOR_API SModioEditorWindowCompoundWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SModioEditorWindowCompoundWidget) : _ShowModInfo(true) {}
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	SLATE_ARGUMENT(TSharedPtr<SWidget>, ContentWidget)
	/** Whether to show the current mod's header below the game's. Dialogs that aren't about a mod turn this off. */
	SLATE_ARGUMENT(bool, ShowModInfo)
	SLATE_END_ARGS()

	DECLARE_DELEGATE(FOnBackPressed);

	FModioEditor* EditorContext = nullptr;

	TSharedPtr<SWidget> Content;

	FVector2D GameImageSize = FVector2D(128.0f, 128.f);
	FVector2D ModImageSize = FVector2D(228.f, 128.f); // Scaled down from 320*180 because mods don't have a square graphic logo

	/** @brief Displayed sizes of the header images. */
	FVector2D GameImageDisplaySize = FVector2D(96.f, 96.f);
	FVector2D ModImageDisplaySize = FVector2D(170.f, 96.f);

	/** @brief Stored property to the panel showing the game's icon, name and summary. Collapsed until game info is available. */
	TSharedPtr<SBorder> GameInfoPanel;

	/** @brief Stored property to the panel showing the current mod's logo, name and summary. Collapsed until a mod is set. */
	TSharedPtr<SBorder> ModInfoPanel;

	/** @brief Stored property to the game icon for which the ModioSubsystem is initialized. */
	TSharedPtr<SImage> GameImage;

	/** @brief Stored property to the mod icon for the current mod being manipulated. */
	TSharedPtr<SImage> ModIcon;

	/** @brief Stored property to a vertical box container that will show other widgets below the game information. */
	TSharedPtr<SBox> SubWindowVerticalBoxContainer;

	/** @brief Stored property to the game name text block. */
	TSharedPtr<STextBlock> GameName;

	/** @brief Stored property to the description text block. */
	TSharedPtr<STextBlock> GameDescription;

	/** @brief Stored property to the game name text block. */
	TSharedPtr<STextBlock> ModName;

	/** @brief Stored property to the description text block. */
	TSharedPtr<STextBlock> ModDescription;

	void Construct(const FArguments& InArgs);

	void LoadGameInfo();
	void OnGameInfoReceived(FModioErrorCode ErrorCode, TOptional<FModioGameInfo> GameInfo);
	void LoadModInfo();

	void DrawSubwindowWidget(TSharedPtr<SWidget> Widget);

	/** @brief Draws the 'game icon widget' on the window client. */
	void DrawGameInfoWidget(const FModioGameInfo& GameInfo);

	/** @brief Draws the 'mod icon widget' on the window client. */
	void DrawModInfoWidget();

	/** @brief Shows the 'circular throbber' widget over the window client, hiding the content until it is drawn. */
	void DrawThrobberWidget();

	/**
	 * @brief Downloads the images from the URL.
	 * @param URL The url of the game's thumbnail.
	 */
	void DownloadImage(FString URL, FVector2D Size, FString SaveAs, TFunction<void(bool)> OnComplete);

	void OnModSelectionChanged();

private:
	/** @brief Builds a header panel's image beside a name and summary, so the game and mod headers match. */
	TSharedRef<SWidget> CreateInfoPanelContent(FVector2D ImageDisplaySize, TSharedPtr<SImage>& OutImage,
											   TSharedPtr<STextBlock>& OutName, TSharedPtr<STextBlock>& OutDescription);

	/** @brief Shows the TexturePool brush for Key in a header image, if it has been loaded. */
	void SetHeaderImage(const TSharedPtr<SImage>& Image, const FString& Key);

	EVisibility GetContentVisibility() const;
	EVisibility GetThrobberVisibility() const;

	bool bShowModInfo = true;
	bool bIsLoading = true;
};
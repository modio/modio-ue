/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/SModioEditorWindowCompoundWidget.h"
#include "Delegates/DelegateSignatureImpl.inl"
#include "Framework/Notifications/NotificationManager.h"
#include "Misc/EngineVersionComparison.h"
#include "SlateOptMacros.h"
#include "Widgets/Notifications/SNotificationList.h"
#if UE_VERSION_OLDER_THAN(5, 3, 0)
	#include "DesktopPlatform/Public/DesktopPlatformModule.h"
	#include "DesktopPlatform/Public/IDesktopPlatform.h"
#else
	#include "DesktopPlatformModule.h"
	#include "IDesktopPlatform.h"
#endif
#include "Brushes/SlateBorderBrush.h"
#include "Engine/Engine.h"
#include "HAL/FileManagerGeneric.h"
#include "HttpModule.h"
#include "IStructureDetailsView.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Libraries/ModioSDKLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/MessageDialog.h"
#include "ModioErrorCondition.h"
#include "ModioSubsystem.h"
#include "Objects/ModioBrowseModFileCollectionObject.h"
#include "Objects/ModioBrowseModFileObject.h"
#include "Objects/ModioBrowseModsObject.h"
#include "SHyperlinkLaunchURL.h"
#include "Styling/SlateBrush.h"
#include "Types/ModioCommonTypes.h"
#include "Types/ModioImageWrapper.h"
#include "Types/ModioModInfo.h"
#include "Widgets/Input/SFilePathPicker.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SHeader.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "WindowManager.h"
#if UE_VERSION_OLDER_THAN(5, 3, 0)
	#include "Launch/Resources/Version.h"
#endif
#include "Kismet/GameplayStatics.h"
#include "Libraries/ModioErrorConditionLibrary.h"
#include "ModioEditor.h"
#include "ModioEditorSettings.h"
#include "ModioEditorWindowStyle.h"
#include "Types/ModioToolMenuEntry.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/SModioEditorUserAuthWidget.h"

#define LOCTEXT_NAMESPACE "LocalizedText"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SModioEditorWindowCompoundWidget::Construct(const FArguments& InArgs)
{
	Content = InArgs._ContentWidget;
	EditorContext = InArgs._EditorContext;
	bShowModInfo = InArgs._ShowModInfo;

	// clang-format off
	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SNew(SImage).Image(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_Background))
		]

		+ SOverlay::Slot()
		[
			SNew(SVerticalBox)
			+SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(12.f, 12.f, 12.f, 0.f))
			[
				SAssignNew(GameInfoPanel, SBorder)
				.Visibility(EVisibility::Collapsed)
				.BorderImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_HeaderBackground))
				.Padding(FMargin(8.f))
				[
					CreateInfoPanelContent(GameImageDisplaySize, GameImage, GameName, GameDescription)
				]
			]

			+SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(12.f, 12.f, 12.f, 0.f))
			[
				SAssignNew(ModInfoPanel, SBorder)
				.Visibility(EVisibility::Collapsed)
				.BorderImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_HeaderBackground))
				.Padding(FMargin(8.f))
				[
					CreateInfoPanelContent(ModImageDisplaySize, ModIcon, ModName, ModDescription)
				]
			]

			+SVerticalBox::Slot()
			.FillHeight(1.0f)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				// The throbber is drawn over the content rather than in place of it, so windows that size themselves
				// to their content are measured with the real content and don't resize when loading finishes
				SNew(SOverlay)

				+ SOverlay::Slot()
				[
					SAssignNew(SubWindowVerticalBoxContainer, SBox)
					.Visibility(this, &SModioEditorWindowCompoundWidget::GetContentVisibility)
				]

				+ SOverlay::Slot()
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.Padding(FMargin(15.f, 15.f, 15.f, 15.f))
					.Visibility(this, &SModioEditorWindowCompoundWidget::GetThrobberVisibility)
					[
						SNew(SCircularThrobber)
						.Radius(50.f)
					]
				]
			]
		]
	];
	// clang-format on

	if (Content.IsValid())
	{
		SubWindowVerticalBoxContainer->SetContent(Content.ToSharedRef());
	}
	DrawThrobberWidget();

	if (bShowModInfo)
	{
		EditorContext->GetUgcContext().OnSelectedUgcChanged().AddSP(
			this, &SModioEditorWindowCompoundWidget::OnModSelectionChanged);
	}

	LoadGameInfo();
}

TSharedRef<SWidget> SModioEditorWindowCompoundWidget::CreateInfoPanelContent(FVector2D ImageDisplaySize,
																			 TSharedPtr<SImage>& OutImage,
																			 TSharedPtr<STextBlock>& OutName,
																			 TSharedPtr<STextBlock>& OutDescription)
{
	// clang-format off
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(ImageDisplaySize.X)
			.HeightOverride(ImageDisplaySize.Y)
			[
				SAssignNew(OutImage, SImage)
				.Image(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_PanelBackground))
			]
		]
		+ SHorizontalBox::Slot()
		.FillWidth(1.0f)
		.VAlign(VAlign_Center)
		.Padding(FMargin(12.f, 0.f, 0.f, 0.f))
		[
			// Caps the desired width so long summaries wrap rather than widening dialogs that size to their content
			SNew(SBox)
			.MaxDesiredWidth(512.f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.f, 0.f, 0.f, 6.f))
				[
					SAssignNew(OutName, STextBlock)
					.Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_HeaderLarge))
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SAssignNew(OutDescription, STextBlock)
					.Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_Normal))
					.AutoWrapText(true)
				]
			]
		];
	// clang-format on
}

void SModioEditorWindowCompoundWidget::LoadGameInfo()
{
	// Game info is normally cached when the subsystem initializes, but that may still be in flight or have failed
	EditorContext->GetGameInfo(
		FOnGetGameInfoDelegateFast::CreateSP(this, &SModioEditorWindowCompoundWidget::OnGameInfoReceived));
}

void SModioEditorWindowCompoundWidget::OnGameInfoReceived(FModioErrorCode ErrorCode,
														  TOptional<FModioGameInfo> GameInfo)
{
	if (ErrorCode || !GameInfo.IsSet())
	{
		// The header stays collapsed; the window's content doesn't depend on it
		UE_LOG(ModioEditor, Warning, TEXT("LoadGameInfo - Could not retrieve game information: %s"),
			   *ErrorCode.GetErrorMessage());
		LoadModInfo();
		return;
	}

	DrawGameInfoWidget(GameInfo.GetValue());
}

void SModioEditorWindowCompoundWidget::LoadModInfo()
{
	if (!bShowModInfo || !EditorContext->GetUgcContext().GetSelectedUgc().IsSet())
	{
		// Go straight to rendering content if we don't have a current mod set
		ModInfoPanel->SetVisibility(EVisibility::Collapsed);
		DrawSubwindowWidget(Content);
		return;
	}

	DrawModInfoWidget();

	// Local UGC has no logo on mod.io
	const FModioModInfo* SelectedProfile = EditorContext->GetUgcContext().GetSelectedUgcProfile();
	if (!SelectedProfile)
	{
		DrawSubwindowWidget(Content);
		return;
	}

	const FModioModID RequestedModId = SelectedProfile->ModId;
	EditorContext->ModioSubsystem->GetModMediaAsync(
		RequestedModId, EModioLogoSize::Thumb320, /*320x180px*/
		FOnGetMediaDelegateFast::CreateSPLambda(this, [this, RequestedModId](FModioErrorCode ErrorCode, auto Image) {
			const FModioModInfo* CurrentProfile = EditorContext->GetUgcContext().GetSelectedUgcProfile();
			if (!CurrentProfile || CurrentProfile->ModId != RequestedModId)
			{
				return;
			}

			if (!ErrorCode && Image.IsSet())
			{
				const FString IconPath = Image->ImagePath;
				const FString Key = FPaths::GetBaseFilename(IconPath);
				if (!EditorContext->TexturePool.Contains(Key))
				{
					EditorContext->TexturePool.Add(Key, new FSlateDynamicImageBrush(FName(*IconPath), ModImageSize));
				}

				SetHeaderImage(ModIcon, Key);
			}
			else
			{
				UE_LOG(ModioEditor, Error, TEXT("LoadModInfo - GetModMediaAsync failed: %s"),
					   *ErrorCode.GetErrorMessage());
			}

			// Draw our content regardless of results
			DrawSubwindowWidget(Content);
		}));
}

void SModioEditorWindowCompoundWidget::DrawSubwindowWidget(TSharedPtr<SWidget> Widget)
{
	if (!Widget.IsValid())
	{
		return;
	}

	SubWindowVerticalBoxContainer->SetContent(Widget.ToSharedRef());
	bIsLoading = false;
}

void SModioEditorWindowCompoundWidget::DrawGameInfoWidget(const FModioGameInfo& GameInfo)
{
	GameName->SetText(EditorContext->Localize("GameName", GameInfo.Name));
	GameDescription->SetText(EditorContext->Localize("GameDesc", GameInfo.Summary));
	GameInfoPanel->SetVisibility(EVisibility::Visible);

	const FString ImagePath =
		EditorContext->ResourcesPath + "Downloaded/" + "HeaderGame_" + GameInfo.GameID.ToString() + ".png";
	const FString Key = FPaths::GetBaseFilename(ImagePath);

	if (!EditorContext->TexturePool.Contains(Key) && FPaths::FileExists(ImagePath))
	{
		EditorContext->TexturePool.Add(Key, new FSlateDynamicImageBrush(FName(*ImagePath), GameImageSize));
	}

	if (EditorContext->TexturePool.Contains(Key))
	{
		SetHeaderImage(GameImage, Key);
		LoadModInfo();
		return;
	}

	// The window may be closed before the download finishes
	TWeakPtr<SModioEditorWindowCompoundWidget> WeakWidget = SharedThis(this);
	DownloadImage(GameInfo.Icon.Thumb128x128, GameImageSize, ImagePath, [WeakWidget, Key](bool bSuccess) {
		TSharedPtr<SModioEditorWindowCompoundWidget> This = WeakWidget.Pin();
		if (!This.IsValid())
		{
			return;
		}

		if (bSuccess)
		{
			This->SetHeaderImage(This->GameImage, Key);
		}

		// Load our mod info regardless of the results
		This->LoadModInfo();
	});
}

void SModioEditorWindowCompoundWidget::DrawModInfoWidget()
{
	const FModioEditorSelectedUgc& Selected = EditorContext->GetUgcContext().GetSelectedUgc().GetValue();
	ModName->SetText(EditorContext->Localize("ModName", Selected.Name));
	if (const FModioModInfo* Profile = Selected.GetProfile())
	{
		ModDescription->SetText(EditorContext->Localize("ModDescription", Profile->ProfileSummary));
	}
	else
	{
		ModDescription->SetText(FText::Format(
			EditorContext->Localize("SelectedLocalUgcDescription",
									"Local [UGC_NAME] that hasn't been added to mod.io yet.\n{0}"),
			FText::FromString(Selected.RootDirectory)));
	}
	// Keep the previous mod's logo from showing beside this mod's details while the new one loads
	ModIcon->SetImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_PanelBackground));
	ModInfoPanel->SetVisibility(EVisibility::Visible);
}

void SModioEditorWindowCompoundWidget::SetHeaderImage(const TSharedPtr<SImage>& Image, const FString& Key)
{
	if (FSlateDynamicImageBrush** LogoBrushPtr = EditorContext->TexturePool.Find(Key))
	{
		FSlateDynamicImageBrush* LogoBrush = *LogoBrushPtr;
		LogoBrush->DrawAs = ESlateBrushDrawType::Box;
		LogoBrush->Margin = FMargin(0.f);
		Image->SetImage(LogoBrush);
	}
}

void SModioEditorWindowCompoundWidget::DrawThrobberWidget()
{
	bIsLoading = true;
}

EVisibility SModioEditorWindowCompoundWidget::GetContentVisibility() const
{
	// Hidden rather than collapsed so the content still takes up its space while the throbber is shown
	return bIsLoading ? EVisibility::Hidden : EVisibility::Visible;
}

EVisibility SModioEditorWindowCompoundWidget::GetThrobberVisibility() const
{
	return bIsLoading ? EVisibility::Visible : EVisibility::Collapsed;
}

void SModioEditorWindowCompoundWidget::DownloadImage(FString URL, FVector2D Size, FString SaveAs, TFunction<void(bool)> OnComplete)
{
	EditorContext->DownloadImage(URL, Size, SaveAs, MoveTemp(OnComplete));
}

void SModioEditorWindowCompoundWidget::OnModSelectionChanged()
{
	LoadModInfo();
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

#undef LOCTEXT_NAMESPACE
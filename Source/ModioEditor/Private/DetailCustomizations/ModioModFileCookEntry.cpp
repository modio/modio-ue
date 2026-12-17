/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "DetailCustomizations/ModioModFileCookInfoEntry.h"

#include "ModioEditorWindowStyle.h"
#include "SlateOptMacros.h"
#include "WindowManager.h"
#include "Libraries/ModioSDKLibrary.h"
#include "Misc/Optional.h"
#include "Widgets/ModioEditorBrowseModFileCookInfoWidget.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"


#define LOCTEXT_NAMESPACE "ModFileCookEntry"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SModioModFileCookEntry::Construct(const FArguments& InArgs, TSharedPtr<FModioModFileCookInfo> InModFileCook, const TSharedRef<STableViewBase>& OwnerTableView)
{
	EditorContext = InArgs._EditorContext;
	ModFileCookInfo = InModFileCook;

	SMultiColumnTableRow<TSharedPtr<FModioModFileCookInfo>>::Construct(
		FSuperRowType::FArguments()
		.Padding(FMargin(0.f, 2.0f)),
		OwnerTableView);
}

TSharedRef<SWidget> SModioModFileCookEntry::GenerateWidgetForColumn(const FName& ColumnName)
{
	// clang-format off
    if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnDateAdded)
	{
		return SNew(STextBlock)
			.Text(FText::AsDateTime(ModFileCookInfo->DateAdded));
	}

	if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnVersion)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(ModFileCookInfo->Version.Len() > 0 ? ModFileCookInfo->Version : TEXT("N/A")));
	}

	if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnPlatform)
	{
		if (ModFileCookInfo->Platform.Num() > 0)
		{
			return SNew(STextBlock)
				.Text(StaticEnum<EModioModfilePlatform>()->GetDisplayNameTextByValue(static_cast<int64>(ModFileCookInfo->Platform[0].Platform)));
		}
		else
		{
			return SNew(STextBlock)
				.Text(FText::FromString(TEXT("N/A")));
		}
	}

	if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnStatus)
	{
		return SNew(STextBlock)
			.Text(StaticEnum<EModioModFileCookStatus>()->GetDisplayNameTextByValue(static_cast<int64>(ModFileCookInfo->Status)));
	}

	if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnFileSize)
	{
		return SNew(STextBlock)
			.Text(FText::FromString(
				UModioSDKLibrary::Filesize_ToString_Unsigned64(
					ModFileCookInfo->Filesize, 0, 2, EFileSizeUnit::KB, true).ToString()));
	}

	if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnTotalJobTime)
	{
		if (ModFileCookInfo->Status != EModioModFileCookStatus::Queued)
		{
			return SNew(STextBlock)
				.Text(FText::FromString(
					FString::Printf(TEXT("%llu seconds"), ModFileCookInfo->Metadata.TotalJobTimeSeconds.Underlying)));
		}
		else
		{
			return SNew(STextBlock).Text(FText::FromString(TEXT("N/A")));
		}
	}

	if (ColumnName == SModioEditorBrowseModFileCookWidget::ColumnLogs)
	{
		if (ModFileCookInfo->Logs.Num() > 0)
		{
			return SNew(SBox)
			   .HAlign(HAlign_Center)
			   .VAlign(VAlign_Top)
				.MinDesiredHeight(30)
			   [
				   SNew(SButton)
				   .ButtonStyle(&FModioEditorWindowStyle::Get().GetWidgetStyle<FButtonStyle>(FModioEditorWindowStyle::ButtonStyleName_NavigationButton))
				   .ContentPadding(FModioEditorWindowStyle::GetButtonPadding())
				   .IsEnabled(ModFileCookInfo->Logs.Num() > 0)
			   	   .OnClicked(this, &SModioModFileCookEntry::OnLogsButtonClicked)
				   [
					   SNew(STextBlock)
					   .Text(LOCTEXT("LogsButton", "Open Logs"))
					   .Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_Button))
					   .Justification(ETextJustify::Center)
				   ] 
			   ];
		}
		else
		{
			return SNew(SBox)
				.HAlign(HAlign_Center)
			    .VAlign(VAlign_Top)
				.MinDesiredHeight(30)
				[
				   SNew(STextBlock).Text(FText::FromString(TEXT("No logs available")))
				];
		}
	}

    return SNew(STextBlock).Text(FText::GetEmpty());
	// clang-format on
}

FReply SModioModFileCookEntry::OnLogsButtonClicked()
{
	if (!ModFileCookInfo.IsValid())
	{
		return FReply::Handled();
	}

	const FString SafeCookId = !ModFileCookInfo->CookUuid.IsValid()
		? FString::Printf(TEXT("Date_%lld"), ModFileCookInfo->DateAdded.ToUnixTimestamp())
		: ModFileCookInfo->CookUuid.ToString().Replace(TEXT("-"), TEXT("_"));

	const FString ModName = (EditorContext && EditorContext->GetUgcContext().GetSelectedUgc().IsSet())
								? EditorContext->GetUgcContext().GetSelectedUgc().GetValue().Name
								: FString();
	const FString PlatformName = ModFileCookInfo->Platform.Num() > 0
		? StaticEnum<EModioModfilePlatform>()->GetDisplayNameTextByValue(static_cast<int64>(ModFileCookInfo->Platform[0].Platform)).ToString()
		: FString(TEXT("N/A"));
	const FString StatusName = StaticEnum<EModioModFileCookStatus>()->GetDisplayNameTextByValue(static_cast<int64>(ModFileCookInfo->Status)).ToString();

	const FName LogWindowId(*FString::Printf(TEXT("ModioCookLogs_%s"), *SafeCookId));
	const FText LogWindowTitle = FText::FromString(FString::Printf(TEXT("Mod %s Cook Results - %s - %s"),
		*ModName, *PlatformName, *StatusName));

	TSharedRef<SBox> LogContentBox = SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SThrobber)
		];

	TSharedPtr<SWidget> LogContent = SNew(SBorder)
		.Padding(12.f)
		[
			LogContentBox
		];

	WindowManager::Get().OpenWindow(nullptr, LogContent, LogWindowTitle, LogWindowId);

	TWeakPtr<SBox> WeakLogContentBox = LogContentBox;
	const FString FallbackLogs = BuildCookLogsText();
	auto SetLogText = [WeakLogContentBox](const FString& LogText) {
		if (TSharedPtr<SBox> PinnedBox = WeakLogContentBox.Pin())
		{
			PinnedBox->SetHAlign(HAlign_Fill);
			PinnedBox->SetVAlign(VAlign_Fill);
			PinnedBox->SetContent(
				SNew(SMultiLineEditableTextBox)
				.IsReadOnly(true)
				.AutoWrapText(true)
				.WrappingPolicy(ETextWrappingPolicy::AllowPerCharacterWrapping)
				.Text(FText::FromString(LogText)));
		}
	};

	if (!EditorContext || !EditorContext->ModioSubsystem || !ModFileCookInfo->CookUuid.IsValid() || ModFileCookInfo->Platform.Num() == 0)
	{
		SetLogText(FallbackLogs);
		return FReply::Handled();
	}

	EditorContext->ModioSubsystem->GetCookLogAsync(ModFileCookInfo->CookUuid, ModFileCookInfo->Platform[0].Platform,
		FOnGetCookLogDelegateFast::CreateLambda([SetLogText, FallbackLogs](FModioErrorCode ErrorCode, TOptional<FString> Log) {
			if (!ErrorCode && Log.IsSet())
			{
				SetLogText(Log.GetValue());
			}
			else
			{
				SetLogText(FString::Printf(TEXT("Failed to fetch verbose cook log: %s\n\n%s"), *ErrorCode.GetErrorMessage(), *FallbackLogs));
			}
		}));

	return FReply::Handled();
}

FString SModioModFileCookEntry::BuildCookLogsText() const
{
	if (!ModFileCookInfo.IsValid() || ModFileCookInfo->Logs.Num() == 0)
	{
		return TEXT("No logs available.");
	}

	FString CombinedLogs;
	CombinedLogs.Reserve(ModFileCookInfo->Logs.Num() * 64);

	for (const FModioModFileCookLog& LogEntry : ModFileCookInfo->Logs)
	{
		CombinedLogs += FString::Printf(TEXT("[%s]%s %s\n"),
			*StaticEnum<EModioModFileCookLogSeverity>()->GetDisplayNameTextByValue(static_cast<int64>(LogEntry.Level)).ToString(),
			LogEntry.bIsPrivate ? TEXT(" [Private]") : TEXT(""),
			*LogEntry.Message);
	}

	return CombinedLogs;
}
END_SLATE_FUNCTION_BUILD_OPTIMIZATION

#undef LOCTEXT_NAMESPACE

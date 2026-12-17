/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/ModioEditorBrowseModFileCookInfoWidget.h"

#include "DetailCustomizations/ModioModFileCookInfoEntry.h"
#include "Misc/Optional.h"
#include "ModioEditor.h"
#include "ModioEditorWindowStyle.h"
#include "ModioSubsystem.h"
#include "SlateOptMacros.h"
#include "Types/ModioCommonTypes.h"
#include "Types/ModioModFileCookInfoList.h"
#include "Types/ModioModInfo.h"
#include "Widgets/SModioEditorFooterBar.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

#define LOCTEXT_NAMESPACE "BrowseModFileCookWidget"


const FName SModioEditorBrowseModFileCookWidget::ColumnDateAdded(TEXT("DateAdded"));
const FName SModioEditorBrowseModFileCookWidget::ColumnVersion(TEXT("Version"));
const FName SModioEditorBrowseModFileCookWidget::ColumnPlatform(TEXT("Platform"));
const FName SModioEditorBrowseModFileCookWidget::ColumnStatus(TEXT("Status"));
const FName SModioEditorBrowseModFileCookWidget::ColumnFileSize(TEXT("FileSize"));
const FName SModioEditorBrowseModFileCookWidget::ColumnTotalJobTime(TEXT("TotalJobTime"));
const FName SModioEditorBrowseModFileCookWidget::ColumnLogs(TEXT("Logs"));


BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION
void SModioEditorBrowseModFileCookWidget::Construct(const FArguments& InArgs)
{
	EditorContext = InArgs._EditorContext;
	CurrentModInfo = InArgs._ModInfo;
	check(EditorContext);

	DrawContent();
}

void SModioEditorBrowseModFileCookWidget::ClearAllWidgets()
{
	if (VerticalBoxList.IsValid())
	{
		if (VerticalBoxList->GetAllChildren()->Num() > 0)
		{
			VerticalBoxList->ClearChildren();
		}
	}
}

void SModioEditorBrowseModFileCookWidget::DrawThrobberWidget()
{
	ClearAllWidgets();

	// clang-format on
	ModFileCookListBox->SetContent(
		SNew(SOverlay) 
		+ SOverlay::Slot()
		.Padding(FMargin(15.f, 15.f, 15.f, 15.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SCircularThrobber).Radius(50.f)
		]);
	// clang-format off
}

void SModioEditorBrowseModFileCookWidget::DrawContent()
{
	FModioEditorFooterButtonConfig UploadAndPublishButton(
		EditorContext->Localize("RefreshButton", "Refresh Status"), FOnClicked::CreateLambda([this]() {
								DrawModFileCookList();
								return FReply::Handled();
		}),
		FModioEditorWindowStyle::ButtonStyleName_NavigationButtonProminent, HAlign_Center);

	TArray<FModioEditorFooterButtonConfig> FooterButtons = {UploadAndPublishButton};

	// clang-format off
	ChildSlot
	[
		SNew(SBox)
		[
			SAssignNew(MainContent, SVerticalBox)

			// Render a vertical box for all our available mod file cook results
			+SVerticalBox::Slot()
			.FillHeight(1.0f)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			.Padding(32.f)
			[
             SAssignNew(ModFileCookListBox, SBox)
			]
			
			// Separator between content and footer
			+ SVerticalBox::Slot()
			.Padding(FMargin(0, 12))
			.AutoHeight()
			.VAlign(VAlign_Bottom)
			[
				SNew(SSeparator)
               .SeparatorImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_BoldSeparator))
				.Thickness(1.0f)
			]
				
			// Begin Footer for button actions
			+ SVerticalBox::Slot()
			.VAlign(VAlign_Bottom)
			.AutoHeight()
			.Padding(FModioEditorWindowStyle::GetFooterPadding())
			[
	           SNew(SModioEditorFooterBar)
				.Buttons(FooterButtons)
			]
			// End Footer
		]
	];

	DrawModFileCookList();

	// clang-format on	
}

void SModioEditorBrowseModFileCookWidget::DrawModFileCookList()
{
	DrawThrobberWidget();

    TWeakPtr<SModioEditorBrowseModFileCookWidget> WeakBrowseWidget = StaticCastWeakPtr<SModioEditorBrowseModFileCookWidget>(AsWeak());

	FModioFilterParams FilterParams;
	EditorContext->ModioSubsystem->ListModFileCookInfoAsync(CurrentModInfo.ModId,
       FilterParams, FOnListModFileCookListDelegateFast::CreateLambda([WeakBrowseWidget](FModioErrorCode ErrorCode, auto OptionalList) {
           TSharedPtr<SModioEditorBrowseModFileCookWidget> PinnedThis = WeakBrowseWidget.Pin();
			if (!PinnedThis.IsValid())
			{
				return;
			}
			
        	PinnedThis->ClearAllWidgets();

			PinnedThis->ModFileCookOriginalSource.Empty();
			if (!ErrorCode)
			{
				const TArray<FModioModFileCookInfo>& RawList = OptionalList.GetValue().GetRawList();
				for (const FModioModFileCookInfo& Mod : RawList)
				{
                  PinnedThis->ModFileCookOriginalSource.Add(MakeShared<FModioModFileCookInfo>(Mod));
				}

                PinnedThis->FilterModFileCookList();

				// clang-format off
				PinnedThis->ModFileCookListBox->SetContent(
					SAssignNew(PinnedThis->ListView, SListView<TSharedPtr<FModioModFileCookInfo>>)
					.SelectionMode(ESelectionMode::None)
                    .ListItemsSource(&PinnedThis->ModFileCookFilteredSource)
                    .HeaderRow(
						SNew(SHeaderRow)
                        + SHeaderRow::Column(ColumnDateAdded).DefaultLabel(LOCTEXT("CookColumnDateAdded", "Date Added")).FillWidth(1.f)
					 .OnSort(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::OnColumnSort)
						.SortMode(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GetColumnSortMode, ColumnDateAdded)
						+ SHeaderRow::Column(ColumnVersion).DefaultLabel(LOCTEXT("CookColumnVersion", "Version")).FillWidth(1.f)
                     .OnSort(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::OnColumnSort)
						.SortMode(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GetColumnSortMode, ColumnVersion)
						+ SHeaderRow::Column(ColumnPlatform).DefaultLabel(LOCTEXT("CookColumnPlatform", "Platform")).FillWidth(1.f)
                        .OnSort(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::OnColumnSort)
						.SortMode(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GetColumnSortMode, ColumnPlatform)
						+ SHeaderRow::Column(ColumnStatus).DefaultLabel(LOCTEXT("CookColumnStatus", "Status")).FillWidth(1.f)
                      .OnSort(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::OnColumnSort)
						.SortMode(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GetColumnSortMode, ColumnStatus)
						+ SHeaderRow::Column(ColumnFileSize).DefaultLabel(LOCTEXT("CookColumnFileSize", "File Size")).FillWidth(1.f)
                        .OnSort(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::OnColumnSort)
						.SortMode(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GetColumnSortMode, ColumnFileSize)
						+ SHeaderRow::Column(ColumnTotalJobTime).DefaultLabel(LOCTEXT("CookColumnJobTime", "Total Job Time")).FillWidth(1.f)
                        .OnSort(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::OnColumnSort)
						.SortMode(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GetColumnSortMode, ColumnTotalJobTime)
						+ SHeaderRow::Column(ColumnLogs).DefaultLabel(LOCTEXT("CookColumnLogs", "Logs")).FillWidth(1.f)
					)
					.OnGenerateRow(PinnedThis.Get(), &SModioEditorBrowseModFileCookWidget::GenerateModFileCookRow)
				);
				// clang-format on
			}
			else
			{
				// Draw error message
			}
		}));
}

void SModioEditorBrowseModFileCookWidget::FilterModFileCookList()
{
	if (FilterString.IsEmpty())
	{
		ModFileCookFilteredSource = ModFileCookOriginalSource;
     SortModFileCookList();
		return;
	}

	ModFileCookFilteredSource.Empty();
	for (const auto& ModFileCook : ModFileCookOriginalSource)
	{
		if (ModFileCook->Filename.Contains(FilterString))
		{
			ModFileCookFilteredSource.Add(ModFileCook);
		}
	}

	SortModFileCookList();

	if (ListView)
	{
		ListView->RequestListRefresh();
	}
}

EColumnSortMode::Type SModioEditorBrowseModFileCookWidget::GetColumnSortMode(const FName ColumnName) const
{
	return ColumnName == ActiveSortColumn ? ActiveSortMode : EColumnSortMode::None;
}

void SModioEditorBrowseModFileCookWidget::OnColumnSort(EColumnSortPriority::Type SortPriority, const FName& ColumnName,
	EColumnSortMode::Type NewSortMode)
{
	ActiveSortColumn = ColumnName;
	ActiveSortMode = NewSortMode;
	SortModFileCookList();

	if (ListView)
	{
		ListView->RequestListRefresh();
	}
}

void SModioEditorBrowseModFileCookWidget::SortModFileCookList()
{
	const bool bAscending = ActiveSortMode != EColumnSortMode::Descending;

	ModFileCookFilteredSource.Sort([this, bAscending](const TSharedPtr<FModioModFileCookInfo>& A, const TSharedPtr<FModioModFileCookInfo>& B)
	{
		if (!A.IsValid() || !B.IsValid())
		{
			return A.IsValid();
		}

		auto CompareValues = [bAscending](const auto& Lhs, const auto& Rhs)
		{
			return bAscending ? (Lhs < Rhs) : (Rhs < Lhs);
		};

		if (ActiveSortColumn == ColumnVersion)
		{
			return CompareValues(A->Version, B->Version);
		}

		if (ActiveSortColumn == ColumnDateAdded)
		{
			return CompareValues(A->DateAdded, B->DateAdded);
		}

		if (ActiveSortColumn == ColumnPlatform)
		{
			const int64 PlatformA = A->Platform.Num() > 0 ? static_cast<int64>(A->Platform[0].Platform) : INDEX_NONE;
			const int64 PlatformB = B->Platform.Num() > 0 ? static_cast<int64>(B->Platform[0].Platform) : INDEX_NONE;
			return CompareValues(PlatformA, PlatformB);
		}

		if (ActiveSortColumn == ColumnStatus)
		{
			return CompareValues(static_cast<int64>(A->Status), static_cast<int64>(B->Status));
		}

		if (ActiveSortColumn == ColumnFileSize)
		{
			return CompareValues(A->Filesize.Underlying, B->Filesize.Underlying);
		}

		if (ActiveSortColumn == ColumnTotalJobTime)
		{
			return CompareValues(A->Metadata.TotalJobTimeSeconds.Underlying, B->Metadata.TotalJobTimeSeconds.Underlying);
		}

		if (ActiveSortColumn == ColumnLogs)
		{
			return CompareValues(A->Logs.Num(), B->Logs.Num());
		}

		return CompareValues(A->DateAdded, B->DateAdded);
	});
}

TSharedRef<ITableRow> SModioEditorBrowseModFileCookWidget::GenerateModFileCookRow(
	TSharedPtr<FModioModFileCookInfo> ModFileCook, const TSharedRef<STableViewBase>& OwnerTable)
{
 return SNew(SModioModFileCookEntry, ModFileCook, OwnerTable).EditorContext(EditorContext);
}
END_SLATE_FUNCTION_BUILD_OPTIMIZATION

#undef LOCTEXT_NAMESPACE
/*
 *  Copyright (C) 2025-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/ModioEditorBrowseModsWidget.h"

#include "DetailCustomizations/ModioModBrowserEntry.h"
#include "ModioEditorWindowStyle.h"
#include "ModioEditor.h"
#include "ModioSubsystem.h"
#include "SlateOptMacros.h"
#include "Types/ModioCommonTypes.h"
#include "Types/ModioModInfo.h"
#include "Types/ModioModInfoList.h"
#include "Widgets/ModioEditorBrowseModFileCookInfoWidget.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Views/SListView.h"

#include <Widgets/SModioEditorFooterBar.h>

#define LOCTEXT_NAMESPACE "BrowseModsWidget"

BEGIN_SLATE_FUNCTION_BUILD_OPTIMIZATION


void SModioEditorBrowseModsWidget::Construct(const FArguments& InArgs)
{
	EditorContext = InArgs._EditorContext;
	ContentState = InArgs._EntryState;
	BrowserIntent = InArgs._BrowseIntent;
	ModSelectedHandler = InArgs._ModSelectedHandler;

	DrawContent();
}

void SModioEditorBrowseModsWidget::DrawContent()
{
	// clang-format off
	if (ContentState == EContentState::BrowseMods)
	{
		DrawBrowserWidget();
	}
	else
	{
		ChildSlot
		[
			GetContent()
		];
	}

	// clang-format on
}

void SModioEditorBrowseModsWidget::DrawBrowserWidget()
{
	// This looks a bit messy, but it's just boiler plate logic to set up a bunch of footer buttons that we could be
	// displaying on this screen due to re-purposing it to determine which mod we're interfacing with before we have a
	// context aware system in place for the editor
	FModioEditorFooterButtonConfig BrowseCookResultsButton(
		LOCTEXT("BrowseModFileCook", "Browse Cook Results"), FOnClicked::CreateLambda([this]() {
			HandleNavigation(SModioEditorBrowseModsWidget::EContentState::BrowseModFileCook);
			return FReply::Handled();
		}),
		FModioEditorWindowStyle::ButtonStyleName_NavigationButtonProminent, HAlign_Right);
	BrowseCookResultsButton.Visibility =
		TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateLambda([this]() {
			return (BrowserIntent == EContentState::BrowseModFileCook) ? EVisibility::Visible : EVisibility::Collapsed;
		}));
	BrowseCookResultsButton.IsEnabled =
		TAttribute<bool>::Create(TAttribute<bool>::FGetter::CreateLambda([this]() { return CurrentModInfo.IsSet(); }));

	TArray<FModioEditorFooterButtonConfig> FooterButtons = {BrowseCookResultsButton};

	// clang-format off
	ChildSlot
	[
		SNew(SBox)
		[
			SAssignNew(MainContent, SVerticalBox)

			+ SVerticalBox::Slot()
			.Padding(0.f, 8.f)
			.AutoHeight()
			[
				SNew(SSearchBox)
				.OnTextChanged_Lambda([this](const FText& NewText)
				{
                    FilterString = NewText.ToString();
					FilterModList();
				})
			]

			// Content Box
			+SVerticalBox::Slot()
			.FillHeight(1.0f)
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			.Padding(32.f)
			[
				SNew(SScrollBox)
				.Orientation(Orient_Vertical)
				+ SScrollBox::Slot()
				[
					SAssignNew(ModListBox, SBox)
				]
			]
			// End Content Box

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

			// Footer for button actions
			+ SVerticalBox::Slot()
			.VAlign(VAlign_Bottom)
			.AutoHeight()
			.Padding(FModioEditorWindowStyle::GetFooterPadding())
			[
               SNew(SModioEditorFooterBar)
               .Buttons(FooterButtons)
			]
		]
	];

	DrawModList();
	// clang-format on	
}

TSharedRef<SWidget> SModioEditorBrowseModsWidget::GetContent()
{
	switch (ContentState)
	{
		case BrowseModFileCook:
			return SNew(SModioEditorBrowseModFileCookWidget)
				.EditorContext(EditorContext)
				.ModInfo(*CurrentModInfo);
		case BrowseMods:
		default:
			return SNullWidget::NullWidget;
	}
}

void SModioEditorBrowseModsWidget::HandleNavigation(EContentState ToState)
{
	ContentState = ToState;
	DrawContent();
}

void SModioEditorBrowseModsWidget::DrawModList()
{
    TWeakPtr<SModioEditorBrowseModsWidget> WeakBrowseWidget = StaticCastWeakPtr<SModioEditorBrowseModsWidget>(AsWeak());

	FModioFilterParams FilterParams;
	EditorContext->ModioSubsystem->ListUserCreatedModsAsync(
        FilterParams, FOnListAllModsDelegateFast::CreateLambda([WeakBrowseWidget](FModioErrorCode ErrorCode, auto OptionalModList) {
           TSharedPtr<SModioEditorBrowseModsWidget> PinnedThis = WeakBrowseWidget.Pin();
			if (!PinnedThis.IsValid())
			{
				return;
			}

			PinnedThis->ModInfoOriginalSource.Empty();
			if (!ErrorCode)
			{
				const TArray<FModioModInfo>& RawList = OptionalModList.GetValue().GetRawList();
				for (const FModioModInfo& Mod : RawList)
				{
                  PinnedThis->ModInfoOriginalSource.Add(MakeShared<FModioModInfo>(Mod));
				}

                PinnedThis->FilterModList();

				// clang-format off
	             PinnedThis->ModListBox->SetContent(
						SAssignNew(PinnedThis->ListView, SListView<TSharedPtr<FModioModInfo>>)
						.SelectionMode(ESelectionMode::Single)
	                    .ListItemsSource(&PinnedThis->ModInfoFilteredSource)
						.OnSelectionChanged(PinnedThis.Get(), &SModioEditorBrowseModsWidget::OnModSelected)
						.OnGenerateRow(PinnedThis.Get(), &SModioEditorBrowseModsWidget::GenerateModInfoRow)
					);
				// clang-format on
			}
		}));
}

void SModioEditorBrowseModsWidget::FilterModList()
{
   if (FilterString.IsEmpty())
	{
		ModInfoFilteredSource = ModInfoOriginalSource;
		return;
	}

	ModInfoFilteredSource.Empty();
	for (const auto& ModInfo : ModInfoOriginalSource)
	{
        if (ModInfo->ProfileName.Contains(FilterString))
		{
			ModInfoFilteredSource.Add(ModInfo);
		}
	}

	if (ListView)
	{
		ListView->RequestListRefresh();
	}
}

TSharedRef<ITableRow> SModioEditorBrowseModsWidget::GenerateModInfoRow(TSharedPtr<FModioModInfo> ModInfo,
																	   const TSharedRef<STableViewBase>& OwnerTable)
{
	// clang-format off
	return SNew(STableRow<TSharedPtr<FModioModInfo>>, OwnerTable)
		[
			SNew(SModioModBrowserEntry, ModInfo, EditorContext->ModioSubsystem)
		];
	// clang-format on
}
void SModioEditorBrowseModsWidget::OnModSelected(const TSharedPtr<FModioModInfo> Item, ESelectInfo::Type SelectInfoType)
{
	CurrentModInfo = *Item;
	ModSelectedHandler.ExecuteIfBound(Item);

	// Since this screen is a temporary solution prior to context aware editing, let's go to the intended screen immediately
	HandleNavigation(BrowserIntent);
}

END_SLATE_FUNCTION_BUILD_OPTIMIZATION

#undef LOCTEXT_NAMESPACE
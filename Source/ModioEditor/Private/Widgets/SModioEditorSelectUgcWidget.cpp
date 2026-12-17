/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/SModioEditorSelectUgcWidget.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/Paths.h"
#include "ModioEditor.h"
#include "ModioSubsystem.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "Types/ModioModInfoList.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/STableRow.h"
#include "WindowManager.h"

#define LOCTEXT_NAMESPACE "SModioEditorSelectUgcWidget"

namespace
{
	const FName NameColumn(TEXT("Name"));
	const FName DateAddedColumn(TEXT("DateAdded"));
	const FName StatusColumn(TEXT("Status"));
	const FName VisibilityColumn(TEXT("Visibility"));
	const FName RootDirectoryColumn(TEXT("RootDirectory"));
	const FVector2D ThumbnailSize(80.f, 45.f);

	/** The status mod.io shows for UGC, in the website's terms. */
	FText GetStatusText(const FModioSelectableUgc& Item)
	{
		if (Item.IsLocal())
		{
			return LOCTEXT("StatusLocal", "Local");
		}
		switch (Item.Profile->ModStatus)
		{
			case EModioModServerSideStatus::Accepted:
				return LOCTEXT("StatusLive", "Live");
			case EModioModServerSideStatus::Deleted:
				return LOCTEXT("StatusDeleted", "Deleted");
			case EModioModServerSideStatus::NotAccepted:
			default:
				return LOCTEXT("StatusPending", "Pending");
		}
	}

	FText GetVisibilityText(const FModioSelectableUgc& Item)
	{
		if (Item.IsLocal())
		{
			return LOCTEXT("VisibilityNoProfile", "No Profile Created");
		}
		return Item.Profile->Visibility == EModioObjectVisibilityFlags::Public ? LOCTEXT("VisibilityPublic", "Public")
																			   : LOCTEXT("VisibilityHidden", "Hidden");
	}

	class SSelectableUgcRow : public SMultiColumnTableRow<SModioEditorSelectUgcWidget::FItemPtr>
	{
	public:
		SLATE_BEGIN_ARGS(SSelectableUgcRow) {}
		SLATE_ARGUMENT(SModioEditorSelectUgcWidget::FItemPtr, Item)
		SLATE_ARGUMENT(UModioSubsystem*, ModioSubsystem)
		SLATE_END_ARGS()

		void Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& OwnerTable)
		{
			Item = InArgs._Item;
			FSuperRowType::Construct(FSuperRowType::FArguments().Padding(FMargin(0.f, 2.f)), OwnerTable);
			LoadThumbnail(InArgs._ModioSubsystem);
		}

		virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override
		{
			if (ColumnName == NameColumn)
			{
				// clang-format off
				return SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(FMargin(4.f, 2.f, 8.f, 2.f))
					[
						SNew(SBox)
						.WidthOverride(ThumbnailSize.X)
						.HeightOverride(ThumbnailSize.Y)
						[
							SNew(SBorder)
							.BorderImage(FAppStyle::Get().GetBrush("Brushes.Recessed"))
							.Padding(0.f)
							[
								SNew(SImage)
								.Image_Lambda([this]() -> const FSlateBrush* { return Thumbnail.Get(); })
							]
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.VAlign(VAlign_Center)
					[
						MakeTextCell(FText::FromString(Item->Name))
					];
				// clang-format on
			}
			if (ColumnName == DateAddedColumn)
			{
				return MakeTextCell(Item->DateAdded.GetTicks() > 0 ? FText::AsDate(Item->DateAdded)
																   : FText::GetEmpty());
			}
			if (ColumnName == StatusColumn)
			{
				return MakeTextCell(GetStatusText(*Item));
			}
			if (ColumnName == VisibilityColumn)
			{
				return MakeTextCell(GetVisibilityText(*Item));
			}
			if (ColumnName == RootDirectoryColumn)
			{
				return MakeTextCell(Item->RootDirectory.IsEmpty()
										? LOCTEXT("RootDirectoryNotSet", "Not Set")
										: FText::FromString(FModioUgcContext::GetDisplayDirectory(Item->RootDirectory)),
									FText::FromString(Item->RootDirectory));
			}
			return SNullWidget::NullWidget;
		}

	private:
		static TSharedRef<SWidget> MakeTextCell(const FText& Text, const FText& ToolTip = FText::GetEmpty())
		{
			return SNew(SBox)
				.VAlign(VAlign_Center)
				.Padding(FMargin(4.f, 0.f))[SNew(STextBlock)
												.Text(Text)
												.ToolTipText(ToolTip.IsEmpty() ? Text : ToolTip)
												.OverflowPolicy(ETextOverflowPolicy::Ellipsis)];
		}

		void LoadThumbnail(UModioSubsystem* ModioSubsystem)
		{
			if (Item->IsLocal() || !ModioSubsystem)
			{
				return;
			}

			TWeakPtr<SSelectableUgcRow> WeakRow = StaticCastSharedRef<SSelectableUgcRow>(AsShared());
			ModioSubsystem->GetModMediaAsync(
				Item->Profile->ModId, EModioLogoSize::Thumb320,
				FOnGetMediaDelegateFast::CreateLambda(
					[WeakRow](FModioErrorCode ErrorCode, TOptional<FModioImageWrapper> Image) {
						TSharedPtr<SSelectableUgcRow> Row = WeakRow.Pin();
						if (Row.IsValid() && !ErrorCode && Image.IsSet())
						{
							Row->Thumbnail =
								MakeShared<FSlateDynamicImageBrush>(FName(*Image->ImagePath), FVector2D(320.f, 180.f));
						}
					}));
		}

		SModioEditorSelectUgcWidget::FItemPtr Item;
		TSharedPtr<FSlateDynamicImageBrush> Thumbnail;
	};
} // namespace

void SModioEditorSelectUgcWidget::Construct(const FArguments& InArgs)
{
	EditorContext = InArgs._EditorContext;
	OnUgcSelected = InArgs._OnUgcSelected;
	check(EditorContext);

	// clang-format off
	ChildSlot
	[
		SNew(SVerticalBox)

		// Root directory
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(12.f, 12.f, 12.f, 0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[
				SNew(STextBlock)
				.Text(EditorContext->Localize("UgcRootDirectoryLabel", "[UGC_NAME] root directory*"))
				.ToolTipText(EditorContext->Localize(
					"SelectUgcRootDirectoryToolTip",
					"The local directory containing the selected [UGC_NAME]'s files. It's remembered with the [UGC_NAME], "
					"so tools such as publishing use it without you specifying it again."))
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(SEditableTextBox)
				.Text_Lambda([this]() { return FText::FromString(RootDirectory); })
				.OnTextChanged_Lambda([this](const FText& NewText) { RootDirectory = NewText.ToString(); })
				.IsEnabled(this, &SModioEditorSelectUgcWidget::CanEditRootDirectory)
				.HintText_Lambda([this]() {
					return SelectedItem.IsValid()
							   ? FText::GetEmpty()
							   : EditorContext->Localize("RootDirectoryHint", "Select a [UGC_NAME] below first");
				})
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(4.f, 0.f, 0.f, 0.f))
			[
				SNew(SButton)
				.ButtonStyle(FAppStyle::Get(), "HoverHintOnly")
				.ContentPadding(FMargin(2.f))
				.ToolTipText(LOCTEXT("BrowseRootDirectoryToolTip", "Choose a directory"))
				.IsEnabled(this, &SModioEditorSelectUgcWidget::CanEditRootDirectory)
				.OnClicked(this, &SModioEditorSelectUgcWidget::OnBrowseRootDirectory)
				[
					SNew(SImage)
					.Image(FAppStyle::Get().GetBrush("PropertyWindow.Button_Ellipsis"))
					.ColorAndOpacity(FSlateColor::UseForeground())
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(12.f, 2.f, 12.f, 0.f))
		[
			SNew(STextBlock)
			.Text(this, &SModioEditorSelectUgcWidget::GetRootDirectoryError)
			.ColorAndOpacity(FStyleColors::Error)
			.Visibility_Lambda([this]() {
				return GetRootDirectoryError().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
			})
		]

		// Filter
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(12.f, 8.f, 12.f, 4.f))
		[
			SNew(SSearchBox)
			.HintText(EditorContext->Localize("FilterUgcHint", "Filter [UGC_NAME]"))
			.OnTextChanged_Lambda([this](const FText& NewText) {
				FilterText = NewText.ToString();
				ApplyFilter();
			})
		]

		// List
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		.Padding(FMargin(12.f, 0.f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			[
				SAssignNew(ListView, SListView<FItemPtr>)
				.ListItemsSource(&FilteredItems)
				.SelectionMode(ESelectionMode::Single)
				.ClearSelectionOnClick(true)
				.OnGenerateRow(this, &SModioEditorSelectUgcWidget::OnGenerateRow)
				.OnSelectionChanged(this, &SModioEditorSelectUgcWidget::OnSelectionChanged)
				.OnMouseButtonDoubleClick(this, &SModioEditorSelectUgcWidget::OnItemDoubleClicked)
				.OnContextMenuOpening(this, &SModioEditorSelectUgcWidget::OnContextMenuOpening)
				.HeaderRow(
					SNew(SHeaderRow)
					+ SHeaderRow::Column(NameColumn).DefaultLabel(LOCTEXT("NameColumn", "Name")).FillWidth(0.34f)
					+ SHeaderRow::Column(DateAddedColumn).DefaultLabel(LOCTEXT("DateAddedColumn", "Date Added")).FillWidth(0.13f)
					+ SHeaderRow::Column(StatusColumn).DefaultLabel(LOCTEXT("StatusColumn", "Status")).FillWidth(0.1f)
					+ SHeaderRow::Column(VisibilityColumn).DefaultLabel(LOCTEXT("VisibilityColumn", "Visibility")).FillWidth(0.15f)
					+ SHeaderRow::Column(RootDirectoryColumn).DefaultLabel(LOCTEXT("RootDirectoryColumn", "Root Directory")).FillWidth(0.28f))
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(this, &SModioEditorSelectUgcWidget::GetListMessage)
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.AutoWrapText(true)
				.Justification(ETextJustify::Center)
				.Visibility_Lambda([this]() {
					return GetListMessage().IsEmpty() ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
				})
			]
		]

		// Buttons
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Right)
		.Padding(FMargin(12.f, 8.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[
				SNew(SButton)
				.Text(EditorContext->Localize("ImportLocalUgcButton", "Import Local [UGC_NAME]"))
				.ToolTipText(EditorContext->Localize(
					"ImportLocalUgcToolTip",
					"Add a directory of [UGC_NAME] files that hasn't been added to mod.io yet, so it can be selected."))
				.OnClicked(this, &SModioEditorSelectUgcWidget::OnImportLocalUgc)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				SNew(SButton)
				.ButtonStyle(&FAppStyle::Get().GetWidgetStyle<FButtonStyle>("PrimaryButton"))
				.TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("PrimaryButtonText"))
				.Text(EditorContext->Localize("SelectUgcButton", "Select [UGC_NAME]"))
				.ToolTipText(this, &SModioEditorSelectUgcWidget::GetSelectToolTip)
				.IsEnabled(this, &SModioEditorSelectUgcWidget::CanSelect)
				.OnClicked(this, &SModioEditorSelectUgcWidget::OnSelectClicked)
			]
		]
	];
	// clang-format on

	RebuildItems();
	RequestProfiles();
}

FReply SModioEditorSelectUgcWidget::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Enter && CanSelect())
	{
		ConfirmSelection();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

void SModioEditorSelectUgcWidget::RequestProfiles(int32 PageIndex)
{
	if (!EditorContext->ModioSubsystem)
	{
		LoadState = ELoadState::Failed;
		return;
	}

	if (PageIndex == 0)
	{
		Profiles.Reset();
		LoadState = ELoadState::Loading;
	}

	// The most mod.io returns per request
	constexpr int32 PageSize = 100;
	TWeakPtr<SModioEditorSelectUgcWidget> WeakSelf = SharedThis(this);
	EditorContext->ModioSubsystem->ListUserCreatedModsAsync(
		FModioFilterParams().PagedResults(PageIndex, PageSize),
		FOnListAllModsDelegateFast::CreateLambda(
			[WeakSelf, PageIndex](FModioErrorCode ErrorCode, TOptional<FModioModInfoList> List) {
				TSharedPtr<SModioEditorSelectUgcWidget> This = WeakSelf.Pin();
				if (!This.IsValid())
				{
					return;
				}

				if (ErrorCode || !List.IsSet())
				{
					UE_LOG(ModioEditor, Error, TEXT("Could not retrieve your UGC from mod.io: %s"),
						   *ErrorCode.GetErrorMessage());
					This->LoadState = ELoadState::Failed;

					// The list's message only shows when it's empty, but local UGC or earlier pages may be listed
					FNotificationInfo Info(This->EditorContext->Localize(
						"LoadUgcFailedToast",
						"Not all of your [UGC_NAME] could be retrieved from mod.io, so the list may be incomplete."));
					FModioEditor::AddOutputLogHyperlink(Info);
					This->EditorContext->ShowToastNotification(Info, SNotificationItem::CS_Fail);
					return;
				}

				for (const FModioModInfo& Profile : List->GetRawList())
				{
					This->Profiles.Add(MakeShared<FModioModInfo>(Profile));
				}

				const bool bHasMorePages = PageIndex + 1 < List->GetPageCount();
				This->LoadState = bHasMorePages ? ELoadState::Loading : ELoadState::Loaded;
				This->RebuildItems();
				if (bHasMorePages)
				{
					This->RequestProfiles(PageIndex + 1);
				}
			}));
}

void SModioEditorSelectUgcWidget::RebuildItems()
{
	const FItemPtr PreviousSelection = SelectedItem;
	AllItems.Reset();

	for (const TSharedPtr<FModioModInfo>& Profile : Profiles)
	{
		FItemPtr Item = MakeShared<FModioSelectableUgc>();
		Item->Profile = Profile;
		Item->Name = Profile->ProfileName;
		Item->RootDirectory = EditorContext->GetUgcContext().GetUgcRootDirectory(Profile->ModId);
		Item->DateAdded = Profile->ProfileDateAdded;
		AllItems.Add(Item);
	}

	for (const FString& Directory : EditorContext->GetUgcContext().GetLocalUgcDirectories())
	{
		// Local UGC that has since been deleted or moved can't be selected
		if (!FModioUgcContext::IsUgcPluginDirectory(Directory))
		{
			continue;
		}

		FItemPtr Item = MakeShared<FModioSelectableUgc>();
		Item->Name = FModioUgcContext::GetLocalUgcName(Directory);
		Item->RootDirectory = Directory;
		Item->DateAdded = IFileManager::Get().GetStatData(*Directory).CreationTime;
		AllItems.Add(Item);
	}

	// Newest first, as on the website
	AllItems.Sort([](const FItemPtr& A, const FItemPtr& B) { return A->DateAdded > B->DateAdded; });
	ApplyFilter();

	// Keep the user's selection, otherwise start from the Selected UGC
	const FItemPtr ToSelect =
		PreviousSelection.IsValid() ? FindMatchingItem(*PreviousSelection) : FindItemForSelectedUgc();
	if (ToSelect.IsValid())
	{
		// Keep a root directory the user has entered
		const FString EnteredRootDirectory = RootDirectory;
		SelectItem(ToSelect);
		if (PreviousSelection.IsValid() && !ToSelect->IsLocal())
		{
			RootDirectory = EnteredRootDirectory;
		}
	}
}

void SModioEditorSelectUgcWidget::ApplyFilter()
{
	FilteredItems.Reset();
	for (const FItemPtr& Item : AllItems)
	{
		if (FilterText.IsEmpty() || Item->Name.Contains(FilterText, ESearchCase::IgnoreCase))
		{
			FilteredItems.Add(Item);
		}
	}

	if (ListView.IsValid())
	{
		ListView->RequestListRefresh();
	}
}

void SModioEditorSelectUgcWidget::SelectItem(const FItemPtr& Item)
{
	if (ListView.IsValid() && FilteredItems.Contains(Item))
	{
		ListView->SetSelection(Item);
		ListView->RequestScrollIntoView(Item);
	}
	else
	{
		OnSelectionChanged(Item, ESelectInfo::Direct);
	}
}

SModioEditorSelectUgcWidget::FItemPtr SModioEditorSelectUgcWidget::FindItemForSelectedUgc() const
{
	const TOptional<FModioEditorSelectedUgc>& Selected = EditorContext->GetUgcContext().GetSelectedUgc();
	if (!Selected.IsSet())
	{
		return nullptr;
	}
	const FModioModInfo* Profile = Selected->GetProfile();
	return Profile ? FindItemWithProfile(Profile->ModId) : FindItemWithRootDirectory(Selected->RootDirectory);
}

SModioEditorSelectUgcWidget::FItemPtr SModioEditorSelectUgcWidget::FindMatchingItem(
	const FModioSelectableUgc& Ugc) const
{ return Ugc.IsLocal() ? FindItemWithRootDirectory(Ugc.RootDirectory) : FindItemWithProfile(Ugc.Profile->ModId); }

SModioEditorSelectUgcWidget::FItemPtr SModioEditorSelectUgcWidget::FindItemWithProfile(const FModioModID& ModId) const
{
	const FItemPtr* Found = AllItems.FindByPredicate(
		[&ModId](const FItemPtr& Item) { return Item->Profile.IsValid() && Item->Profile->ModId == ModId; });
	return Found ? *Found : nullptr;
}

SModioEditorSelectUgcWidget::FItemPtr SModioEditorSelectUgcWidget::FindItemWithRootDirectory(
	const FString& Directory) const
{
	if (Directory.IsEmpty())
	{
		return nullptr;
	}
	const FItemPtr* Found = AllItems.FindByPredicate([&Directory](const FItemPtr& Item) {
		return !Item->RootDirectory.IsEmpty() && FPaths::IsSamePath(Item->RootDirectory, Directory);
	});
	return Found ? *Found : nullptr;
}

TSharedRef<ITableRow> SModioEditorSelectUgcWidget::OnGenerateRow(FItemPtr Item,
																 const TSharedRef<STableViewBase>& OwnerTable)
{ return SNew(SSelectableUgcRow, OwnerTable).Item(Item).ModioSubsystem(EditorContext->ModioSubsystem); }

void SModioEditorSelectUgcWidget::OnSelectionChanged(FItemPtr Item, ESelectInfo::Type SelectInfo)
{
	SelectedItem = Item;

	// Each UGC has its own remembered directory, so another UGC's files aren't used by mistake
	RootDirectory = Item.IsValid() ? Item->RootDirectory : FString();
}

void SModioEditorSelectUgcWidget::OnItemDoubleClicked(FItemPtr Item)
{
	if (Item.IsValid() && Item == SelectedItem && CanSelect())
	{
		ConfirmSelection();
	}
}

TSharedPtr<SWidget> SModioEditorSelectUgcWidget::OnContextMenuOpening()
{
	const FItemPtr Item = SelectedItem;
	if (!Item.IsValid())
	{
		return nullptr;
	}

	FMenuBuilder MenuBuilder(true, nullptr);
	if (!Item->RootDirectory.IsEmpty() && FPaths::DirectoryExists(Item->RootDirectory))
	{
		MenuBuilder.AddMenuEntry(LOCTEXT("ShowInExplorer", "Show in Explorer"),
								 LOCTEXT("ShowInExplorerToolTip", "Open the root directory in your file browser."),
								 FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([Item]() {
									 FPlatformProcess::ExploreFolder(*Item->RootDirectory);
								 })));
	}

	if (Item->IsLocal())
	{
		TWeakPtr<SModioEditorSelectUgcWidget> WeakSelf = SharedThis(this);
		MenuBuilder.AddMenuEntry(
			LOCTEXT("RemoveLocalUgc", "Remove from List"),
			EditorContext->Localize("RemoveLocalUgcToolTip",
									"Stop listing this local [UGC_NAME]. Its files aren't affected."),
			FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([WeakSelf, Item]() {
				TSharedPtr<SModioEditorSelectUgcWidget> This = WeakSelf.Pin();
				if (!This.IsValid())
				{
					return;
				}

				const TOptional<FModioEditorSelectedUgc>& Selected =
					This->EditorContext->GetUgcContext().GetSelectedUgc();
				if (Selected.IsSet() && !Selected->Profile.IsSet() &&
					FPaths::IsSamePath(Selected->RootDirectory, Item->RootDirectory))
				{
					This->EditorContext->GetUgcContext().ClearSelectedUgc();
				}

				This->EditorContext->GetUgcContext().RemoveLocalUgcDirectory(Item->RootDirectory);
				This->ListView->ClearSelection();
				This->RebuildItems();
			})));
	}

	return MenuBuilder.MakeWidget();
}

FReply SModioEditorSelectUgcWidget::OnBrowseRootDirectory()
{
	const FString PickedDirectory = WindowManager::Get().OpenFolderDialog(
		EditorContext->Localize("ChooseUgcRootDirectory", "Choose [UGC_NAME] root directory").ToString(),
		FPaths::DirectoryExists(RootDirectory) ? RootDirectory : FString());
	if (!PickedDirectory.IsEmpty())
	{
		RootDirectory = PickedDirectory;
	}
	return FReply::Handled();
}

FReply SModioEditorSelectUgcWidget::OnImportLocalUgc()
{
	const FString Directory = WindowManager::Get().OpenFolderDialog(
		EditorContext->Localize("ChooseLocalUgcDirectory", "Choose a directory of [UGC_NAME] files").ToString());
	if (Directory.IsEmpty())
	{
		return FReply::Handled();
	}

	// A directory that's already listed, e.g. as the root directory of UGC with a profile, is selected instead
	FItemPtr Existing = FindItemWithRootDirectory(Directory);
	if (!Existing.IsValid())
	{
		if (!EditorContext->GetUgcContext().AddLocalUgcDirectory(Directory))
		{
			FNotificationInfo Info(EditorContext->Localize(
				"ImportLocalUgcNotPlugin",
				"Can't import the directory as local [UGC_NAME]: it must contain a plugin (one .uplugin file)."));
			Info.SubText = FText::FromString(Directory);
			EditorContext->ShowToastNotification(Info, SNotificationItem::CS_Fail);
			return FReply::Handled();
		}
		RebuildItems();
		Existing = FindItemWithRootDirectory(Directory);
	}

	if (Existing.IsValid())
	{
		FilterText.Reset();
		ApplyFilter();
		SelectItem(Existing);
	}
	return FReply::Handled();
}

FReply SModioEditorSelectUgcWidget::OnSelectClicked()
{
	if (CanSelect())
	{
		ConfirmSelection();
	}
	return FReply::Handled();
}

bool SModioEditorSelectUgcWidget::CanEditRootDirectory() const
{
	// A local UGC's directory is the UGC itself, so it can't be changed
	return SelectedItem.IsValid() && !SelectedItem->IsLocal();
}

FText SModioEditorSelectUgcWidget::GetRootDirectoryError() const
{
	if (!SelectedItem.IsValid() || RootDirectory.IsEmpty())
	{
		return FText::GetEmpty();
	}
	if (!FPaths::DirectoryExists(RootDirectory))
	{
		return LOCTEXT("RootDirectoryMissing", "The root directory doesn't exist.");
	}
	if (!FModioUgcContext::IsUgcPluginDirectory(RootDirectory))
	{
		return LOCTEXT("RootDirectoryNotPlugin", "The root directory must contain a plugin (one .uplugin file).");
	}
	return FText::GetEmpty();
}

bool SModioEditorSelectUgcWidget::CanSelect() const
{ return SelectedItem.IsValid() && !RootDirectory.IsEmpty() && GetRootDirectoryError().IsEmpty(); }

FText SModioEditorSelectUgcWidget::GetSelectToolTip() const
{
	if (!SelectedItem.IsValid())
	{
		return EditorContext->Localize("SelectUgcNoneToolTip", "Choose a [UGC_NAME] from the list.");
	}
	if (RootDirectory.IsEmpty())
	{
		return EditorContext->Localize(
			"SelectUgcNoRootToolTip",
			"Specify the [UGC_NAME] root directory: the local directory containing its files.");
	}
	const FText RootDirectoryError = GetRootDirectoryError();
	if (!RootDirectoryError.IsEmpty())
	{
		return RootDirectoryError;
	}
	return EditorContext->Localize("SelectUgcToolTip",
								   "Make this the Selected [UGC_NAME], which tools such as Edit [UGC_NAME] Profile and "
								   "Publish [UGC_NAME] Files act on.");
}

FText SModioEditorSelectUgcWidget::GetListMessage() const
{
	if (FilteredItems.Num() > 0)
	{
		return FText::GetEmpty();
	}
	if (LoadState == ELoadState::Loading)
	{
		return EditorContext->Localize("LoadingUgc", "Loading your [UGC_NAME]...");
	}
	if (!FilterText.IsEmpty() && AllItems.Num() > 0)
	{
		return EditorContext->Localize("NoUgcMatchesFilter", "No [UGC_NAME] matches the filter.");
	}
	if (LoadState == ELoadState::Failed)
	{
		return EditorContext->Localize(
			"LoadUgcFailed", "Your [UGC_NAME] couldn't be retrieved from mod.io. See the Output Log for details.");
	}
	return EditorContext->Localize("NoUgc", "You don't have any [UGC_NAME] yet. Create one with New [UGC_NAME], or "
											"import a directory of local [UGC_NAME] files.");
}

void SModioEditorSelectUgcWidget::ConfirmSelection()
{
	const FItemPtr Item = SelectedItem;
	if (!Item.IsValid())
	{
		return;
	}

	// Completes with what was selected, as a listener of the change may already have replaced the Selected UGC
	FModioUgcContext& UgcContext = EditorContext->GetUgcContext();
	TOptional<FModioEditorSelectedUgc> Selected;
	if (Item->IsLocal())
	{
		Selected = UgcContext.SelectLocalUgc(RootDirectory);
	}
	else
	{
		Selected = UgcContext.SelectUgc(*Item->Profile, RootDirectory);
	}
	if (!Selected.IsSet())
	{
		return;
	}

	FModioUgcContext::ShowInContentBrowser(Selected->RootDirectory);
	OnUgcSelected.ExecuteIfBound(Selected.GetValue());
}

#undef LOCTEXT_NAMESPACE

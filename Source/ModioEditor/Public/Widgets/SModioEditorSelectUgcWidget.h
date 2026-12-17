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
#include "Types/ModioEditorSelectedUgc.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"

class FModioEditor;

/** UGC listed in the Select UGC form: either UGC with a profile on mod.io, or local UGC. */
struct FModioSelectableUgc
{
	/** The UGC's profile on mod.io, or null for local UGC. */
	TSharedPtr<FModioModInfo> Profile;

	FString Name;

	/** The UGC's remembered root directory, or the local UGC's directory. May be empty for UGC with a profile. */
	FString RootDirectory;

	FDateTime DateAdded;

	bool IsLocal() const
	{ return !Profile.IsValid(); }
};

/** The form for choosing the Selected UGC and its root directory from the user's UGC on mod.io and local UGC. */
class MODIOEDITOR_API SModioEditorSelectUgcWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SModioEditorSelectUgcWidget) : _EditorContext(nullptr) {}
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	/** Invoked once the chosen UGC has been made the Selected UGC. */
	SLATE_EVENT(FOnModioUgcSelected, OnUgcSelected)
	SLATE_END_ARGS()

	using FItemPtr = TSharedPtr<FModioSelectableUgc>;

	void Construct(const FArguments& InArgs);

	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class ELoadState : uint8
	{
		Loading,
		Loaded,
		Failed
	};

	/** Requests a page of the user's UGC on mod.io, then each page after it. */
	void RequestProfiles(int32 PageIndex = 0);

	/** Rebuilds the list, keeping the selected item selected if it's still listed. */
	void RebuildItems();
	void ApplyFilter();
	void SelectItem(const FItemPtr& Item);
	FItemPtr FindItemForSelectedUgc() const;
	/** The listed item for the same UGC, e.g. after the list has been rebuilt. */
	FItemPtr FindMatchingItem(const FModioSelectableUgc& Ugc) const;
	FItemPtr FindItemWithProfile(const FModioModID& ModId) const;
	FItemPtr FindItemWithRootDirectory(const FString& Directory) const;

	TSharedRef<ITableRow> OnGenerateRow(FItemPtr Item, const TSharedRef<STableViewBase>& OwnerTable);
	void OnSelectionChanged(FItemPtr Item, ESelectInfo::Type SelectInfo);
	void OnItemDoubleClicked(FItemPtr Item);
	TSharedPtr<SWidget> OnContextMenuOpening();

	FReply OnBrowseRootDirectory();
	FReply OnImportLocalUgc();
	FReply OnSelectClicked();

	bool CanEditRootDirectory() const;
	FText GetRootDirectoryError() const;
	bool CanSelect() const;
	FText GetSelectToolTip() const;
	FText GetListMessage() const;

	/** Makes the selected item the Selected UGC and invokes OnUgcSelected. */
	void ConfirmSelection();

	FModioEditor* EditorContext = nullptr;
	FOnModioUgcSelected OnUgcSelected;

	TArray<TSharedPtr<FModioModInfo>> Profiles;
	TArray<FItemPtr> AllItems;
	TArray<FItemPtr> FilteredItems;
	TSharedPtr<SListView<FItemPtr>> ListView;

	FItemPtr SelectedItem;
	FString FilterText;
	FString RootDirectory;
	ELoadState LoadState = ELoadState::Loading;
};

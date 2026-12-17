/*
 *  Copyright (C) 2025-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"
#include "Types/ModioModInfo.h"

class FModioEditor;

/**
 *
 */
class MODIOEDITOR_API SModioEditorBrowseModsWidget : public SCompoundWidget
{
public:
	enum EContentState
	{
		BrowseMods,
		BrowseModFileCook
	};

	DECLARE_DELEGATE_OneParam(FOnNavigate, SModioEditorBrowseModsWidget::EContentState);
	DECLARE_DELEGATE_OneParam(FOnModSelected, TSharedPtr<FModioModInfo> ModInfo);

	SLATE_BEGIN_ARGS(SModioEditorBrowseModsWidget)
	{
		// Default to browsing mods if not set
		_EntryState = BrowseMods;
	}
	SLATE_EVENT(FOnModSelected, ModSelectedHandler)
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	SLATE_ARGUMENT(EContentState, BrowseIntent)
	SLATE_ARGUMENT(EContentState, EntryState)
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	void DrawBrowserWidget();
	void DrawContent();

private:
	void DrawModList();

	void FilterModList();

	TSharedRef<SWidget> GetContent();

	FOnModSelected ModSelectedHandler;

	TSharedPtr<SVerticalBox> MainContent;
	TSharedPtr<SBox> ModListBox;
	TSharedPtr<SListView<TSharedPtr<FModioModInfo>>> ListView;

	TSharedRef<ITableRow> GenerateModInfoRow(TSharedPtr<FModioModInfo> ModInfo,
											 const TSharedRef<STableViewBase>& OwnerTable);

	void OnModSelected(const TSharedPtr<FModioModInfo> Item, ESelectInfo::Type SelectInfoType);
	void HandleNavigation(EContentState FromState);

    FString FilterString;
	TArray<TSharedPtr<FModioModInfo>> ModInfoOriginalSource;
	TArray<TSharedPtr<FModioModInfo>> ModInfoFilteredSource;

	FModioEditor* EditorContext = nullptr;
	EContentState ContentState = BrowseMods;
	EContentState BrowserIntent = EContentState::BrowseMods;

	TOptional<FModioModInfo> CurrentModInfo;
};

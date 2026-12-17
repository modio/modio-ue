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
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"
#include "Types/ModioModInfo.h"

struct FModioModFileCookInfo;
class FModioEditor;

/**
 * Lists the cloud cooking results of a UGC's source files, used by the Cloud Cooking Results dialog.
 */
class MODIOEDITOR_API SModioEditorBrowseModFileCookWidget : public SCompoundWidget
{
public:
	static const FName ColumnDateAdded;
	static const FName ColumnVersion;
	static const FName ColumnPlatform;
	static const FName ColumnStatus;
	static const FName ColumnFileSize;
	static const FName ColumnTotalJobTime;
	static const FName ColumnLogs;

	DECLARE_DELEGATE_OneParam(FOnModSelected, TSharedPtr<FModioModInfo> ModInfo);

	SLATE_BEGIN_ARGS(SModioEditorBrowseModFileCookWidget) : _EditorContext(nullptr) {}
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	/** The UGC to show cloud cooking results for, which must have a profile on mod.io. */
	SLATE_ARGUMENT(FModioModInfo, ModInfo)
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
	void Construct(const FArguments& InArgs);
	void ClearAllWidgets();
	void DrawThrobberWidget();
	void DrawContent();

private:
	void DrawModFileCookList();

	void FilterModFileCookList();
	void SortModFileCookList();

	EColumnSortMode::Type GetColumnSortMode(const FName ColumnName) const;
	void OnColumnSort(EColumnSortPriority::Type SortPriority, const FName& ColumnName, EColumnSortMode::Type NewSortMode);

	TSharedPtr<SVerticalBox> MainContent;
	TSharedPtr<SBox> ModFileCookListBox;
	TSharedPtr<SVerticalBox> VerticalBoxList;
	TSharedPtr<SListView<TSharedPtr<FModioModFileCookInfo>>> ListView;

	TSharedRef<ITableRow> GenerateModFileCookRow(TSharedPtr<FModioModFileCookInfo> ModInfo,
											 const TSharedRef<STableViewBase>& OwnerTable);

    FString FilterString;
	TArray<TSharedPtr<FModioModFileCookInfo>> ModFileCookOriginalSource;
	TArray<TSharedPtr<FModioModFileCookInfo>> ModFileCookFilteredSource;
	FName ActiveSortColumn = SModioEditorBrowseModFileCookWidget::ColumnDateAdded;
	EColumnSortMode::Type ActiveSortMode = EColumnSortMode::Descending;

	FModioEditor* EditorContext = nullptr;

	FModioModInfo CurrentModInfo;
};

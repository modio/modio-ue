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
#include "ModioEditor.h"
#include "Brushes/SlateImageBrush.h"
#include "Misc/Optional.h"
#include "ModioSubsystem.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Views/STableRow.h"

/**
 *
 */
class MODIOEDITOR_API SModioModFileCookEntry : public SMultiColumnTableRow<TSharedPtr<FModioModFileCookInfo>>
{
public:
	SLATE_BEGIN_ARGS(SModioModFileCookEntry) {}
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	SLATE_END_ARGS()

	/** Constructs this widget with InArgs */
  void Construct(const FArguments& InArgs, TSharedPtr<FModioModFileCookInfo> InModFileCook,
				   const TSharedRef<STableViewBase>& OwnerTableView);

	virtual TSharedRef<SWidget> GenerateWidgetForColumn(const FName& ColumnName) override;

private:
	FModioEditor* EditorContext = nullptr;

	TSharedPtr<FModioModFileCookInfo> ModFileCookInfo;


	FReply OnLogsButtonClicked();
	FString BuildCookLogsText() const;
};
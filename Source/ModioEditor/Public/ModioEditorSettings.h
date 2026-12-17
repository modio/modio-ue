/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "Types/ModioGettingStartedEntry.h"
#include "Types/ModioToolMenuEntry.h"

#include "ModioEditorSettings.generated.h"

UCLASS(Config = Editor, defaultconfig)
class MODIOEDITOR_API UModioEditorSettings : public UObject
{
	GENERATED_BODY()

public:
	UModioEditorSettings(const FObjectInitializer& Initializer);

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Config, Category = "modio Editor")
	bool bDisplayToolsMenuItem = true;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Config, Category = "modio Editor|Getting Started")
	TSoftObjectPtr<class UEditorUtilityWidgetBlueprint> GettingStartedWidget;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "modio Editor|Getting Started")
	TSet<FModioGettingStartedEntry> GettingStartedEntries;

	/* This set is populated automatically by submodules on load */
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "modio Editor|Getting Started")
	TSet<FModioGettingStartedEntry> SubmoduleGettingStartedEntries;

	/* The tools shown in the mod.io menu. Remove or disable entries to hide them. Once saved, tools added in later
	 * plugin versions only appear after resetting this to its default */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "modio Editor|Tool Window")
	TArray<FModioToolMenuSection> ToolEntries;

	/* This set is populated automatically by submodules on load */
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "modio Editor|Tool Window")
	TArray<FModioToolMenuSection> SubmoduleToolEntries;

	/* How many recently selected UGC the Recent UGC menu lists. To hide that menu, remove or disable its entry in
	 * Tool Entries */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Config, Category = "modio Editor|UGC",
			  meta = (DisplayName = "Max Recent UGC", ClampMin = 1, ClampMax = 100, UIMin = 1, UIMax = 30))
	int32 MaxRecentUgc = 5;
};
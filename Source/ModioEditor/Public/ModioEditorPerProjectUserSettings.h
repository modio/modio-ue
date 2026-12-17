/*
 *  Copyright (C) 2024 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "CoreMinimal.h"

#include "ModioEditorPerProjectUserSettings.generated.h"

/* A recently selected UGC: either UGC with a profile on mod.io, or local UGC */
USTRUCT()
struct FModioEditorRecentUgcEntry
{
	GENERATED_BODY()

	/* "Environment/GameId/UgcId" for UGC with a profile, else empty */
	UPROPERTY()
	FString UgcKey;

	/* The saved directory of local UGC, else empty */
	UPROPERTY()
	FString LocalDirectory;

	/* The cached name of UGC with a profile, so it can be listed without retrieving its details */
	UPROPERTY()
	FString Name;

	bool IsLocal() const
	{ return !LocalDirectory.IsEmpty(); }

	bool operator==(const FModioEditorRecentUgcEntry& Other) const
	{ return UgcKey == Other.UgcKey && LocalDirectory == Other.LocalDirectory && Name == Other.Name; }
};

UCLASS(Config = EditorPerProjectUserSettings)
class UModioEditorPerProjectUserSettings : public UObject
{
	GENERATED_BODY()

public:

	UModioEditorPerProjectUserSettings(const FObjectInitializer& Initializer);

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Config, Category = "modio Editor")
	bool bShowGettingStartedOnStartup = true;

	/* The local directory containing each UGC's files, keyed by "Environment/GameId/UgcId". Set when UGC is created or
	 * selected in the editor, so other tools can use it without it being specified again */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Config, Category = "modio Editor|UGC")
	TMap<FString, FString> UgcRootDirectories;

	/* Directories of local UGC (UGC without a profile on mod.io yet) that can be selected in the Select UGC dialog */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Config, Category = "modio Editor|UGC")
	TArray<FString> LocalUgcDirectories;

	/* The Selected UGC when the editor was last closed, as "Environment/GameId/UgcId". Empty if it was local UGC */
	UPROPERTY(Config)
	FString LastSelectedUgcKey;

	/* The Selected local UGC's directory when the editor was last closed. Empty if it had a profile on mod.io */
	UPROPERTY(Config)
	FString LastSelectedLocalUgcDirectory;

	/* Recently selected UGC, most recent first */
	UPROPERTY(Config)
	TArray<FModioEditorRecentUgcEntry> RecentUgc;
};

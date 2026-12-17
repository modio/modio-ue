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

#include "CoreMinimal.h"
#include "ModioEditorWindowStyle.h"
#include "Objects/ModioToolMenuAction.h"
#include "Templates/SubclassOf.h"
#include "Textures/SlateIcon.h"
#include "ModioToolMenuEntry.generated.h"

/**
 * An entry in the mod.io tool menu. Everything here is saved with the project settings, so tools can be disabled,
 * removed or reordered there.
 */
USTRUCT(BlueprintType)
struct MODIOEDITOR_API FModioToolMenuEntry
{
	GENERATED_BODY()

public:
	/* If false, this entry will not be displayed in the Tool Menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Entry")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Entry")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Entry")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Entry")
	TSoftObjectPtr<UObject> IconOverride;

	/* What the entry does when selected. Entries without an action are not displayed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Entry")
	TSubclassOf<UModioToolMenuAction> Action;

	FModioToolMenuEntry() {}

	FModioToolMenuEntry(const FText& InName, const FText& InDescription, TSubclassOf<UModioToolMenuAction> InAction,
						TSoftObjectPtr<UObject> InIconOverride = nullptr)
		: Name(InName),
		  Description(InDescription),
		  IconOverride(InIconOverride),
		  Action(InAction)
	{}

	/** @brief The action's class default object, or nullptr if there is no action. */
	const UModioToolMenuAction* GetAction() const
	{
		return Action ? Action->GetDefaultObject<UModioToolMenuAction>() : nullptr;
	}

	bool IsVisible(class FModioEditor* EditorContext) const
	{
		const UModioToolMenuAction* EntryAction = GetAction();
		return bEnabled && EntryAction && EntryAction->IsVisible(EditorContext);
	}

	FORCEINLINE bool operator==(const FModioToolMenuEntry& Other) const
	{
		return Name.EqualTo(Other.Name);
	}

	FORCEINLINE bool operator!=(const FModioToolMenuEntry& Other) const
	{
		return !Name.EqualTo(Other.Name);
	}

	FORCEINLINE friend uint32 GetTypeHash(const FModioToolMenuEntry& Entry)
	{
		return HashCombine(GetTypeHash(Entry.Name.ToString()), GetTypeHash(Entry.Description.ToString()));
	}

    FORCEINLINE FSlateIcon GetSlateIcon() const
	{
		UObject* IconResource = IconOverride.LoadSynchronous();
		if (IconResource == nullptr)
		{
			return FSlateIcon();
		}

        const FName BrushName(*FString::Printf(TEXT("ToolEntryIcon_%u"), GetTypeHash(IconOverride.ToSoftObjectPath())));
		return FModioEditorWindowStyle::GetDynamicIcon(BrushName, IconResource);
	}
};

/**
 * A titled group of entries in the mod.io tool menu. Sections are hidden when none of their entries are displayed and
 * they have no footer.
 */
USTRUCT(BlueprintType)
struct MODIOEDITOR_API FModioToolMenuSection
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Section")
	FText Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Section")
	TArray<FModioToolMenuEntry> Entries;

	/* Optional widget displayed beneath the section's entries. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modio Tool Window Section")
	TSubclassOf<UModioToolMenuFooter> Footer;

	FModioToolMenuSection() {}
};

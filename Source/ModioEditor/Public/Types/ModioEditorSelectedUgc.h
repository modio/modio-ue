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
#include "Misc/Paths.h"
#include "Types/ModioModInfo.h"

/**
 * The Selected UGC: the UGC that tools such as Edit UGC Profile and Publish UGC Files act on, so it doesn't have to be
 * chosen again in each of them. It's either UGC with a profile on mod.io, or local UGC: a folder of UGC that hasn't
 * been added to mod.io yet.
 */
struct MODIOEDITOR_API FModioEditorSelectedUgc
{
	/** The UGC's name: its profile's name, or the local UGC's plugin or folder name. */
	FString Name;

	/** The absolute path of the local directory containing the UGC's files. May be empty for UGC with a profile. */
	FString RootDirectory;

	/** The UGC's profile on mod.io, or unset for local UGC. */
	TOptional<FModioModInfo> Profile;

	/** @brief The UGC's profile on mod.io, or null for local UGC. */
	const FModioModInfo* GetProfile() const
	{ return Profile.GetPtrOrNull(); }

	/** @brief Whether Other is the same UGC: by ID if either has a profile, else by root directory. */
	bool IsSameUgc(const FModioEditorSelectedUgc& Other) const
	{
		if (Profile.IsSet() || Other.Profile.IsSet())
		{
			return Profile.IsSet() && Other.Profile.IsSet() && Profile->ModId == Other.Profile->ModId;
		}
		return FPaths::IsSamePath(RootDirectory, Other.RootDirectory);
	}

	static FModioEditorSelectedUgc FromProfile(const FModioModInfo& InProfile, const FString& InRootDirectory)
	{
		FModioEditorSelectedUgc Selected;
		Selected.Name = InProfile.ProfileName;
		Selected.RootDirectory = InRootDirectory;
		Selected.Profile = InProfile;
		return Selected;
	}

	static FModioEditorSelectedUgc FromLocal(const FString& InName, const FString& InRootDirectory)
	{
		FModioEditorSelectedUgc Selected;
		Selected.Name = InName;
		Selected.RootDirectory = InRootDirectory;
		return Selected;
	}
};

struct MODIOEDITOR_API FModioEditorRecentUgc
{
	/** The local UGC's plugin or folder name, or the name cached for UGC with a profile (its ID if none is cached). */
	FString Name;

	/** The ID of UGC with a profile on mod.io, or unset for local UGC. */
	TOptional<FModioModID> ModId;

	/** The absolute path of local UGC's directory, or the root directory remembered for UGC with a profile (if any). */
	FString RootDirectory;

	/** @brief Whether it's local UGC: a folder of UGC that hasn't been added to mod.io yet. */
	bool IsLocal() const
	{ return !ModId.IsSet(); }
};

/**
 * Invoked exactly once when selecting UGC finishes, e.g. when the Select UGC dialog closes.
 * @param SelectedUgc The UGC that was selected, or unset if no UGC was selected.
 * @param bSuperseded Whether no UGC was selected because another selection superseded this one, rather than it
 * failing or being cancelled.
 */
DECLARE_DELEGATE_TwoParams(FOnModioSelectUgcComplete, const TOptional<FModioEditorSelectedUgc>& /*SelectedUgc*/,
						   bool /*bSuperseded*/);

/** Invoked when UGC is selected in the Select UGC form. */
DECLARE_DELEGATE_OneParam(FOnModioUgcSelected, const FModioEditorSelectedUgc& /*SelectedUgc*/);
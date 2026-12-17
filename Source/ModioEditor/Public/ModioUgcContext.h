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

class IPlugin;
struct FPluginDescriptor;

/**
 * The UGC context shared by the editor's UGC tools: the Selected UGC that tools such as Edit UGC Profile and Publish
 * UGC Files act on, the root directory remembered for each UGC, and the local UGC (directories of UGC that haven't
 * been added to mod.io yet) that can be selected. All of it is saved per project and per user, and the Selected UGC is
 * restored in the next editor session.
 *
 * Owned by FModioEditor; use FModioEditor::GetUgcContext() to select UGC from your own editor tooling.
 */
class MODIOEDITOR_API FModioUgcContext
{
public:
	/** @brief The Selected UGC, or unset if no UGC is selected. */
	const TOptional<FModioEditorSelectedUgc>& GetSelectedUgc() const
	{ return SelectedUgc; }

	/** @brief The Selected UGC's profile on mod.io, or null if no UGC is selected or it's local UGC without one. */
	const FModioModInfo* GetSelectedUgcProfile() const
	{ return SelectedUgc.IsSet() ? SelectedUgc->GetProfile() : nullptr; }

	/** @brief The Selected UGC's root directory, or an empty string if there's no Selected UGC or it has none. */
	FString GetSelectedUgcRootDirectory() const
	{ return SelectedUgc.IsSet() ? SelectedUgc->RootDirectory : FString(); }

	/**
	 * @brief The Selected UGC's plugin, or null if no UGC is selected or its plugin hasn't been found. A plugin that's
	 * been found may still not be usable, e.g. if it's disabled.
	 */
	TSharedPtr<IPlugin> GetSelectedUgcPlugin() const;

	/**
	 * @brief Selects UGC that has a profile on mod.io, or refreshes its details if it's already selected.
	 * @param RootDirectory The local directory containing its files, which is remembered for it. If empty, the
	 * directory remembered for it (if any) is used.
	 * @returns The UGC it selected, which a listener of the change may already have replaced.
	 */
	FModioEditorSelectedUgc SelectUgc(const FModioModInfo& Profile, const FString& RootDirectory = FString());

	/**
	 * @brief Selects UGC with a profile on mod.io by its ID, once its details have been retrieved.
	 * @param RootDirectory As for SelectUgc().
	 * @param OnComplete Invoked with the Selected UGC, or unset if its details couldn't be retrieved and there's no
	 * FallbackProfile, or if another selection superseded this one (once that selection is complete), in which case
	 * bSuperseded is true.
	 * @param FallbackProfile If set, the details it's selected with if its details couldn't be retrieved.
	 */
	void SelectUgcById(const FModioModID& ModId, const FString& RootDirectory = FString(),
					   FOnModioSelectUgcComplete OnComplete = FOnModioSelectUgcComplete(),
					   const TOptional<FModioModInfo>& FallbackProfile = TOptional<FModioModInfo>());

	/**
	 * @brief Selects local UGC: a directory of UGC files that hasn't been added to mod.io yet. It's added to the local
	 * UGC that can be selected, if it isn't already.
	 * @returns The UGC it selected, which a listener of the change may already have replaced, or unset if the
	 * directory doesn't contain a plugin.
	 */
	TOptional<FModioEditorSelectedUgc> SelectLocalUgc(const FString& RootDirectory);

	/** @brief Refreshes the Selected UGC's details if Profile is its profile, e.g. after it's been edited. */
	void RefreshSelectedUgcProfile(const FModioModInfo& Profile);

	/** @brief Clears the Selected UGC. */
	void ClearSelectedUgc();

	/** @brief Broadcast whenever the Selected UGC is set, refreshed or cleared. */
	FSimpleMulticastDelegate& OnSelectedUgcChanged()
	{ return SelectedUgcChangedDelegate; }

	/**
	 * @brief Selects the UGC that was selected when the editor was last closed. UGC with a profile is only restored
	 * once the user is logged in. Does nothing if UGC has already been selected, e.g. by your own startup workflow.
	 */
	void RestoreSelectedUgc();

	/**
	 * @brief The recently selected UGC, most recent first, as listed in the Recent UGC menu. UGC is added whenever a
	 * different UGC is selected, including by your own tooling, but not when RestoreSelectedUgc() restores it. Lists
	 * local UGC and UGC with a profile for the project's environment and game, at most
	 * UModioEditorSettings::MaxRecentUgc.
	 */
	TArray<FModioEditorRecentUgc> GetRecentUgc() const;

	/**
	 * @brief Selects recently selected UGC. Local UGC whose directory no longer contains a plugin can't be selected, so
	 * it's removed from the recent UGC.
	 * @param OnComplete As for SelectUgcById().
	 */
	void SelectRecentUgc(const FModioEditorRecentUgc& Recent,
						 FOnModioSelectUgcComplete OnComplete = FOnModioSelectUgcComplete());

	/** @brief Clears the recently selected UGC. The Selected UGC isn't affected. */
	void ClearRecentUgc();

	/**
	 * @brief Retrieves and saves the names of listed recent UGC that has a profile on mod.io but no saved name, so
	 * they're listed by name rather than ID. Does nothing unless the user is logged in.
	 */
	void CacheMissingUgcNames();

	/**
	 * @brief The local directory containing a UGC's files, as specified when it was created or selected. Saved per
	 * game and environment, as UGC IDs are only unique within them.
	 * @returns The absolute path to the directory, or an empty string if none has been specified.
	 */
	FString GetUgcRootDirectory(const FModioModID& ModId) const;

	/** @brief Saves the local directory containing a UGC's files. An empty RootDirectory forgets it. */
	void SetUgcRootDirectory(const FModioModID& ModId, const FString& RootDirectory);

	/**
	 * @brief Saves RootDirectory as a UGC's root directory and removes it from the local UGC, as it now belongs to UGC
	 * with a profile. Does nothing if RootDirectory is empty.
	 */
	void AssignUgcRootDirectory(const FModioModID& ModId, const FString& RootDirectory);

	/** @brief The directories of local UGC (UGC without a profile on mod.io) that can be selected. */
	TArray<FString> GetLocalUgcDirectories() const;

	/** @brief Adds a directory of local UGC that can be selected. @returns False if it doesn't contain a plugin. */
	bool AddLocalUgcDirectory(const FString& RootDirectory);

	/** @brief Removes a directory from the local UGC that can be selected. Its files aren't affected. */
	void RemoveLocalUgcDirectory(const FString& RootDirectory);

	/** @brief The name of the local UGC in a directory: its plugin's friendly name if it has one, else the folder's. */
	static FString GetLocalUgcName(const FString& RootDirectory);

	/** @brief A directory as shown to users: relative to the project (e.g. "/Plugins/MyUgc") if it's inside it. */
	static FString GetDisplayDirectory(const FString& Directory);

	/**
	 * @brief Shows a UGC's root directory in the Content Browser, if the editor has mounted it, e.g. because it's a
	 * plugin of the project. Logs why if it hasn't.
	 */
	static void ShowInContentBrowser(const FString& RootDirectory);

	/**
	 * @brief The plugin in a UGC's root directory, if the editor has found it. A plugin that's been found may still not
	 * be usable, e.g. if it's disabled.
	 */
	static TSharedPtr<IPlugin> FindUgcPlugin(const FString& RootDirectory);

	/** @brief The descriptor of the plugin in a UGC's root directory, even if the editor hasn't found the plugin. */
	static TOptional<FPluginDescriptor> FindUgcPluginDescriptor(const FString& RootDirectory);

	/** @brief Whether a directory can be a UGC's root directory: it contains a plugin (a single .uplugin file). */
	static bool IsUgcPluginDirectory(const FString& RootDirectory);

private:
	/**
	 * @brief Makes Selected the Selected UGC, or clears it if unset, remembers it for the next editor session and
	 * notifies listeners. Every change of selection goes through this, so it supersedes any pending SelectUgcById().
	 * (Refreshing the Selected UGC's details isn't a change of selection.)
	 */
	void SetSelectedUgc(const TOptional<FModioEditorSelectedUgc>& Selected);

	/** @brief Moves UGC to the front of the recent UGC, adding it if needed. */
	void AddRecentUgc(const FModioEditorSelectedUgc& Selected);

	/** @brief Updates the name saved for UGC with a profile, if it's in the recent UGC. */
	void UpdateRecentUgcName(const FModioModInfo& Profile);

	/** @brief Removes local UGC from the recent UGC. */
	void RemoveRecentLocalUgc(const FString& RootDirectory);

	TOptional<FModioEditorSelectedUgc> SelectedUgc;

	/** The OnComplete of the SelectUgcById() waiting for the UGC's details, if any. */
	TSharedPtr<FOnModioSelectUgcComplete> PendingSelection;
	FSimpleMulticastDelegate SelectedUgcChangedDelegate;
};

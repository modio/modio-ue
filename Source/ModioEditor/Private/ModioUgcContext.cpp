/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "ModioUgcContext.h"

#include "ContentBrowserModule.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "IContentBrowserSingleton.h"
#include "Interfaces/IPluginManager.h"
#include "Libraries/ModioSDKLibrary.h"
#include "Misc/Paths.h"
#include "ModioEditor.h"
#include "ModioEditorPerProjectUserSettings.h"
#include "ModioEditorSettings.h"
#include "ModioSubsystem.h"
#include "Modules/ModuleManager.h"
#include "PluginDescriptor.h"

namespace
{
	/** An absolute path with forward slashes and no trailing slash, so directories can be compared and saved. */
	FString NormalizeUgcDirectory(const FString& Directory)
	{
		FString Normalized = FPaths::ConvertRelativePathToFull(Directory);
		FPaths::NormalizeDirectoryName(Normalized);
		return Normalized;
	}

	/** How a directory is saved: relative to the project if it's inside it, so it survives the project moving. */
	FString ToSavedDirectory(const FString& Directory)
	{
		const FString Absolute = NormalizeUgcDirectory(Directory);
		const FString ProjectDirectory = NormalizeUgcDirectory(FPaths::ProjectDir());
		if (!FPaths::IsUnderDirectory(Absolute, ProjectDirectory))
		{
			return Absolute;
		}

		FString Relative = Absolute;
		FPaths::MakePathRelativeTo(Relative, *(ProjectDirectory + TEXT("/")));
		return Relative;
	}

	/** The absolute path of a saved directory. */
	FString FromSavedDirectory(const FString& SavedDirectory)
	{
		if (SavedDirectory.IsEmpty())
		{
			return FString();
		}
		return NormalizeUgcDirectory(FPaths::IsRelative(SavedDirectory) ? FPaths::ProjectDir() / SavedDirectory
																		: SavedDirectory);
	}

	/** The plugin descriptor in a directory, or an empty string unless there's exactly one. */
	FString FindPluginDescriptorFile(const FString& Directory)
	{
		TArray<FString> DescriptorFiles;
		IFileManager::Get().FindFiles(DescriptorFiles, *(Directory / TEXT("*.uplugin")), true, false);
		return DescriptorFiles.Num() == 1 ? Directory / DescriptorFiles[0] : FString();
	}

	/** The start of the keys UGC is saved under for the project's environment and game, e.g. "Live/1234/". */
	FString GetUgcKeyPrefix()
	{
		const FString Environment = StaticEnum<EModioEnvironment>()->GetNameStringByValue(
			static_cast<int64>(UModioSDKLibrary::GetProjectEnvironment()));
		return FString::Printf(TEXT("%s/%s/"), *Environment, *UModioSDKLibrary::GetProjectGameId().ToString());
	}

	/** The key a UGC's root directory and the last Selected UGC are saved under. */
	FString MakeUgcKey(const FModioModID& ModId)
	{ return GetUgcKeyPrefix() + ModId.ToString(); }

	/** The ID of the UGC a key was made for, if it was made for the project's environment and game. */
	TOptional<FModioModID> ParseUgcKey(const FString& Key)
	{
		const FString KeyPrefix = GetUgcKeyPrefix();
		int64 ModId = 0;
		if (!Key.StartsWith(KeyPrefix) || !LexTryParseString(ModId, *Key.RightChop(KeyPrefix.Len())))
		{
			return {};
		}
		return FModioModID(ModId);
	}

	UModioSubsystem* GetModioSubsystem()
	{ return GEngine ? GEngine->GetEngineSubsystem<UModioSubsystem>() : nullptr; }

	int32 GetMaxRecentUgc()
	{ return FMath::Max(1, GetDefault<UModioEditorSettings>()->MaxRecentUgc); }

	FModioEditorRecentUgcEntry MakeRecentLocalEntry(const FString& RootDirectory)
	{
		FModioEditorRecentUgcEntry Entry;
		Entry.LocalDirectory = ToSavedDirectory(RootDirectory);
		return Entry;
	}

	FModioEditorRecentUgcEntry MakeRecentEntry(const FModioEditorSelectedUgc& Selected)
	{
		const FModioModInfo* Profile = Selected.GetProfile();
		if (!Profile)
		{
			return MakeRecentLocalEntry(Selected.RootDirectory);
		}

		FModioEditorRecentUgcEntry Entry;
		Entry.UgcKey = MakeUgcKey(Profile->ModId);
		Entry.Name = Profile->ProfileName;
		return Entry;
	}

	/** Whether recent UGC is listed: it's local, or its profile is for the project's environment and game. */
	bool IsListedRecentUgc(const FModioEditorRecentUgcEntry& Entry)
	{ return Entry.IsLocal() || ParseUgcKey(Entry.UgcKey).IsSet(); }

	/** Whether two entries are the same UGC. Local UGC is compared by path, as it can be saved differently. */
	bool IsSameRecentUgc(const FModioEditorRecentUgcEntry& A, const FModioEditorRecentUgcEntry& B)
	{
		if (A.IsLocal() != B.IsLocal())
		{
			return false;
		}
		if (!A.IsLocal())
		{
			return A.UgcKey == B.UgcKey;
		}
		return FPaths::IsSamePath(FromSavedDirectory(A.LocalDirectory), FromSavedDirectory(B.LocalDirectory));
	}

	/** The recent UGC that's listed, most recent first. */
	TArray<FModioEditorRecentUgcEntry> GetListedRecentUgc()
	{
		TArray<FModioEditorRecentUgcEntry> Listed;
		const int32 MaxRecent = GetMaxRecentUgc();
		for (const FModioEditorRecentUgcEntry& Entry : GetDefault<UModioEditorPerProjectUserSettings>()->RecentUgc)
		{
			if (Listed.Num() >= MaxRecent)
			{
				break;
			}
			if (IsListedRecentUgc(Entry))
			{
				Listed.Add(Entry);
			}
		}
		return Listed;
	}
} // namespace

TSharedPtr<IPlugin> FModioUgcContext::GetSelectedUgcPlugin() const
{
	return SelectedUgc.IsSet() ? FindUgcPlugin(SelectedUgc->RootDirectory) : nullptr;
}

FModioEditorSelectedUgc FModioUgcContext::SelectUgc(const FModioModInfo& Profile, const FString& RootDirectory)
{
	AssignUgcRootDirectory(Profile.ModId, RootDirectory);
	const FModioEditorSelectedUgc Selected =
		FModioEditorSelectedUgc::FromProfile(Profile, GetUgcRootDirectory(Profile.ModId));
	SetSelectedUgc(Selected);
	return Selected;
}

void FModioUgcContext::AssignUgcRootDirectory(const FModioModID& ModId, const FString& RootDirectory)
{
	if (RootDirectory.IsEmpty())
	{
		return;
	}

	SetUgcRootDirectory(ModId, RootDirectory);
	// The directory now belongs to UGC with a profile, so it's no longer listed as local UGC
	RemoveLocalUgcDirectory(RootDirectory);
}

void FModioUgcContext::SelectUgcById(const FModioModID& ModId, const FString& RootDirectory,
									 FOnModioSelectUgcComplete OnComplete,
									 const TOptional<FModioModInfo>& FallbackProfile)
{
	UModioSubsystem* ModioSubsystem = GetModioSubsystem();
	if (!ModioSubsystem)
	{
		UE_LOG(ModioEditor, Warning, TEXT("Cannot select UGC %s: ModioSubsystem is null"), *ModId.ToString());
		OnComplete.ExecuteIfBound({}, false);
		return;
	}

	// This becomes the pending selection before the one it supersedes is told, so if that one's listener selects other
	// UGC, this one is superseded in turn
	const TSharedPtr<FOnModioSelectUgcComplete> Superseded = MoveTemp(PendingSelection);
	PendingSelection = MakeShared<FOnModioSelectUgcComplete>(MoveTemp(OnComplete));
	TWeakPtr<FOnModioSelectUgcComplete> WeakPending = PendingSelection;
	if (Superseded.IsValid())
	{
		Superseded->ExecuteIfBound({}, true);
	}

	ModioSubsystem->GetModInfoAsync(
		ModId, FOnGetModInfoDelegateFast::CreateLambda([this, ModId, RootDirectory, FallbackProfile, WeakPending](
														   FModioErrorCode ErrorCode, TOptional<FModioModInfo> ModInfo) {
			const TSharedPtr<FOnModioSelectUgcComplete> Pending = WeakPending.Pin();
			if (!Pending.IsValid())
			{
				return;
			}
			PendingSelection.Reset();

			if (ErrorCode || !ModInfo.IsSet())
			{
				if (!FallbackProfile.IsSet())
				{
					UE_LOG(ModioEditor, Error, TEXT("Cannot select UGC %s: its details couldn't be retrieved: %s"),
						   *ModId.ToString(), *ErrorCode.GetErrorMessage());
					Pending->ExecuteIfBound({}, false);
					return;
				}

				UE_LOG(ModioEditor, Warning,
					   TEXT("The details of UGC %s couldn't be retrieved, selecting it with the details given: %s"),
					   *ModId.ToString(), *ErrorCode.GetErrorMessage());
				ModInfo = FallbackProfile;
			}

			// What this selected, which a listener of the change may already have replaced
			Pending->ExecuteIfBound(SelectUgc(ModInfo.GetValue(), RootDirectory), false);
		}));
}

TOptional<FModioEditorSelectedUgc> FModioUgcContext::SelectLocalUgc(const FString& RootDirectory)
{
	const FString Directory = NormalizeUgcDirectory(RootDirectory);
	if (!AddLocalUgcDirectory(Directory))
	{
		UE_LOG(ModioEditor, Warning, TEXT("Cannot select local UGC '%s': the directory doesn't contain a plugin"),
			   *Directory);
		return {};
	}

	const FModioEditorSelectedUgc Selected = FModioEditorSelectedUgc::FromLocal(GetLocalUgcName(Directory), Directory);
	SetSelectedUgc(Selected);
	return Selected;
}

void FModioUgcContext::SetSelectedUgc(const TOptional<FModioEditorSelectedUgc>& Selected)
{
	// Any pending selection is superseded. It's only told once this change is complete, so its listener sees the new
	// selection and can change it again
	const TSharedPtr<FOnModioSelectUgcComplete> Superseded = MoveTemp(PendingSelection);
	SelectedUgc = Selected;

	// Only saved when it changes, as selecting the same UGC again doesn't change what's remembered
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	const FModioModInfo* Profile = GetSelectedUgcProfile();
	const FString LastKey = Profile ? MakeUgcKey(Profile->ModId) : FString();
	const FString LastLocalDirectory =
		Selected.IsSet() && !Profile ? ToSavedDirectory(Selected->RootDirectory) : FString();
	if (UserSettings->LastSelectedUgcKey != LastKey ||
		UserSettings->LastSelectedLocalUgcDirectory != LastLocalDirectory)
	{
		UserSettings->LastSelectedUgcKey = LastKey;
		UserSettings->LastSelectedLocalUgcDirectory = LastLocalDirectory;
		UserSettings->SaveConfig();
		if (Selected.IsSet())
		{
			UE_LOG(ModioEditor, Display, TEXT("Selected UGC '%s' (%s) with root directory '%s'"), *Selected->Name,
				   Profile ? *FString::Printf(TEXT("ID %s"), *Profile->ModId.ToString()) : TEXT("local"),
				   *Selected->RootDirectory);
			AddRecentUgc(Selected.GetValue());
		}
		else
		{
			UE_LOG(ModioEditor, Display, TEXT("Cleared the Selected UGC"));
		}
	}

	SelectedUgcChangedDelegate.Broadcast();
	if (Superseded.IsValid())
	{
		Superseded->ExecuteIfBound({}, true);
	}
}

void FModioUgcContext::RefreshSelectedUgcProfile(const FModioModInfo& Profile)
{
	const FModioModInfo* SelectedProfile = GetSelectedUgcProfile();
	if (SelectedProfile && SelectedProfile->ModId == Profile.ModId)
	{
		// Not through SetSelectedUgc(), which would cancel a pending selection of other UGC, and what's remembered
		// about the selection hasn't changed
		SelectedUgc = FModioEditorSelectedUgc::FromProfile(Profile, SelectedUgc->RootDirectory);
		UpdateRecentUgcName(Profile);
		SelectedUgcChangedDelegate.Broadcast();
	}
}

TArray<FModioEditorRecentUgc> FModioUgcContext::GetRecentUgc() const
{
	TArray<FModioEditorRecentUgc> Recent;
	for (const FModioEditorRecentUgcEntry& Saved : GetListedRecentUgc())
	{
		FModioEditorRecentUgc& Entry = Recent.AddDefaulted_GetRef();
		if (Saved.IsLocal())
		{
			// Local UGC is named from its plugin, so it's always up to date
			Entry.RootDirectory = FromSavedDirectory(Saved.LocalDirectory);
			Entry.Name = GetLocalUgcName(Entry.RootDirectory);
		}
		else
		{
			Entry.ModId = ParseUgcKey(Saved.UgcKey);
			Entry.Name = Saved.Name.IsEmpty() ? Entry.ModId->ToString() : Saved.Name;
			Entry.RootDirectory = GetUgcRootDirectory(Entry.ModId.GetValue());
		}
	}
	return Recent;
}

void FModioUgcContext::SelectRecentUgc(const FModioEditorRecentUgc& Recent, FOnModioSelectUgcComplete OnComplete)
{
	if (Recent.ModId.IsSet())
	{
		SelectUgcById(Recent.ModId.GetValue(), FString(), MoveTemp(OnComplete));
		return;
	}

	const TOptional<FModioEditorSelectedUgc> Selected = SelectLocalUgc(Recent.RootDirectory);
	if (!Selected.IsSet())
	{
		RemoveRecentLocalUgc(Recent.RootDirectory);
	}
	OnComplete.ExecuteIfBound(Selected, false);
}

void FModioUgcContext::ClearRecentUgc()
{
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	if (UserSettings->RecentUgc.Num() > 0)
	{
		UserSettings->RecentUgc.Empty();
		UserSettings->SaveConfig();
		UE_LOG(ModioEditor, Display, TEXT("Cleared the recent UGC"));
	}
}

void FModioUgcContext::AddRecentUgc(const FModioEditorSelectedUgc& Selected)
{
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	TArray<FModioEditorRecentUgcEntry>& Recent = UserSettings->RecentUgc;
	const TArray<FModioEditorRecentUgcEntry> Previous = Recent;
	const FModioEditorRecentUgcEntry NewEntry = MakeRecentEntry(Selected);
	Recent.RemoveAll([&NewEntry](const FModioEditorRecentUgcEntry& Entry) { return IsSameRecentUgc(Entry, NewEntry); });
	Recent.Insert(NewEntry, 0);

	// Only what's listed for this environment and game counts towards the maximum. UGC for others is kept for when
	// they're used again
	const int32 MaxRecent = GetMaxRecentUgc();
	int32 NumListed = 0;
	Recent.RemoveAll([MaxRecent, &NumListed](const FModioEditorRecentUgcEntry& Entry) {
		return IsListedRecentUgc(Entry) && ++NumListed > MaxRecent;
	});

	if (Recent != Previous)
	{
		UserSettings->SaveConfig();
	}
}

void FModioUgcContext::UpdateRecentUgcName(const FModioModInfo& Profile)
{
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	const FString Key = MakeUgcKey(Profile.ModId);
	FModioEditorRecentUgcEntry* Entry = UserSettings->RecentUgc.FindByPredicate(
		[&Key](const FModioEditorRecentUgcEntry& Recent) { return !Recent.IsLocal() && Recent.UgcKey == Key; });
	if (Entry && Entry->Name != Profile.ProfileName)
	{
		Entry->Name = Profile.ProfileName;
		UserSettings->SaveConfig();
	}
}

void FModioUgcContext::CacheMissingUgcNames()
{
	UModioSubsystem* ModioSubsystem = GetModioSubsystem();
	if (!ModioSubsystem || !ModioSubsystem->QueryUserProfile().IsSet())
	{
		return;
	}

	for (const FModioEditorRecentUgcEntry& Entry : GetListedRecentUgc())
	{
		if (Entry.IsLocal() || !Entry.Name.IsEmpty())
		{
			continue;
		}

		const TOptional<FModioModID> ModId = ParseUgcKey(Entry.UgcKey);
		ModioSubsystem->GetModInfoAsync(
			ModId.GetValue(),
			FOnGetModInfoDelegateFast::CreateLambda(
				[this, Id = ModId.GetValue()](FModioErrorCode ErrorCode, TOptional<FModioModInfo> ModInfo) {
					if (ErrorCode || !ModInfo.IsSet())
					{
						UE_LOG(ModioEditor, Warning, TEXT("Could not retrieve the name of recent UGC %s: %s"),
							   *Id.ToString(), *ErrorCode.GetErrorMessage());
						return;
					}
					UpdateRecentUgcName(ModInfo.GetValue());
				}));
	}
}

void FModioUgcContext::RemoveRecentLocalUgc(const FString& RootDirectory)
{
	const FModioEditorRecentUgcEntry Removed = MakeRecentLocalEntry(RootDirectory);
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	const int32 NumRemoved = UserSettings->RecentUgc.RemoveAll(
		[&Removed](const FModioEditorRecentUgcEntry& Entry) { return IsSameRecentUgc(Entry, Removed); });
	if (NumRemoved > 0)
	{
		UserSettings->SaveConfig();
	}
}

void FModioUgcContext::ClearSelectedUgc()
{
	SetSelectedUgc(TOptional<FModioEditorSelectedUgc>());
}

void FModioUgcContext::RestoreSelectedUgc()
{
	if (SelectedUgc.IsSet() || PendingSelection.IsValid())
	{
		return;
	}

	const UModioEditorPerProjectUserSettings* UserSettings = GetDefault<UModioEditorPerProjectUserSettings>();
	if (!UserSettings->LastSelectedLocalUgcDirectory.IsEmpty())
	{
		SelectLocalUgc(FromSavedDirectory(UserSettings->LastSelectedLocalUgcDirectory));
		return;
	}

	// UGC with a profile is only restored for the same environment and game, once the user is logged in
	const TOptional<FModioModID> LastModId = ParseUgcKey(UserSettings->LastSelectedUgcKey);
	UModioSubsystem* ModioSubsystem = GetModioSubsystem();
	if (!LastModId.IsSet() || !ModioSubsystem || !ModioSubsystem->QueryUserProfile().IsSet())
	{
		return;
	}

	SelectUgcById(LastModId.GetValue());
}

FString FModioUgcContext::GetUgcRootDirectory(const FModioModID& ModId) const
{
	const FString* RootDirectory =
		GetDefault<UModioEditorPerProjectUserSettings>()->UgcRootDirectories.Find(MakeUgcKey(ModId));
	return RootDirectory ? FromSavedDirectory(*RootDirectory) : FString();
}

void FModioUgcContext::SetUgcRootDirectory(const FModioModID& ModId, const FString& RootDirectory)
{
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	if (RootDirectory.IsEmpty())
	{
		UserSettings->UgcRootDirectories.Remove(MakeUgcKey(ModId));
	}
	else
	{
		UserSettings->UgcRootDirectories.Add(MakeUgcKey(ModId), ToSavedDirectory(RootDirectory));
	}
	UserSettings->SaveConfig();
}

TArray<FString> FModioUgcContext::GetLocalUgcDirectories() const
{
	TArray<FString> Directories;
	for (const FString& SavedDirectory : GetDefault<UModioEditorPerProjectUserSettings>()->LocalUgcDirectories)
	{
		Directories.Add(FromSavedDirectory(SavedDirectory));
	}
	return Directories;
}

bool FModioUgcContext::AddLocalUgcDirectory(const FString& RootDirectory)
{
	const FString Directory = NormalizeUgcDirectory(RootDirectory);
	if (!IsUgcPluginDirectory(Directory))
	{
		return false;
	}

	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	const bool bAlreadyAdded =
		UserSettings->LocalUgcDirectories.ContainsByPredicate([&Directory](const FString& SavedDirectory) {
			return FPaths::IsSamePath(FromSavedDirectory(SavedDirectory), Directory);
		});
	if (!bAlreadyAdded)
	{
		UserSettings->LocalUgcDirectories.Add(ToSavedDirectory(Directory));
		UserSettings->SaveConfig();
	}
	return true;
}

void FModioUgcContext::RemoveLocalUgcDirectory(const FString& RootDirectory)
{
	const FString Directory = NormalizeUgcDirectory(RootDirectory);
	UModioEditorPerProjectUserSettings* UserSettings = GetMutableDefault<UModioEditorPerProjectUserSettings>();
	const int32 NumRemoved = UserSettings->LocalUgcDirectories.RemoveAll([&Directory](const FString& SavedDirectory) {
		return FPaths::IsSamePath(FromSavedDirectory(SavedDirectory), Directory);
	});
	if (NumRemoved > 0)
	{
		UserSettings->SaveConfig();
	}

	// Including when it's now UGC with a profile, which is listed in its place once selected
	RemoveRecentLocalUgc(Directory);
}

FString FModioUgcContext::GetLocalUgcName(const FString& RootDirectory)
{
	const FString Directory = NormalizeUgcDirectory(RootDirectory);
	const TOptional<FPluginDescriptor> Descriptor = FindUgcPluginDescriptor(Directory);
	if (Descriptor.IsSet() && !Descriptor->FriendlyName.IsEmpty())
	{
		return Descriptor->FriendlyName;
	}

	// A plugin the editor hasn't found is named from its descriptor
	const FString DescriptorFile = FindPluginDescriptorFile(Directory);
	return DescriptorFile.IsEmpty() ? FPaths::GetCleanFilename(Directory) : FPaths::GetBaseFilename(DescriptorFile);
}

FString FModioUgcContext::GetDisplayDirectory(const FString& Directory)
{
	const FString SavedDirectory = ToSavedDirectory(Directory);
	return FPaths::IsRelative(SavedDirectory) ? TEXT("/") + SavedDirectory : SavedDirectory;
}

void FModioUgcContext::ShowInContentBrowser(const FString& RootDirectory)
{
	const TSharedPtr<IPlugin> Plugin = FindUgcPlugin(RootDirectory);
	if (!Plugin.IsValid() || !Plugin->IsEnabled() || !Plugin->CanContainContent() || !Plugin->IsMounted())
	{
		UE_LOG(ModioEditor, Display, TEXT("The UGC in '%s' can't be shown in the Content Browser: %s"), *RootDirectory,
			   !Plugin.IsValid()              ? TEXT("the editor hasn't found its plugin")
			   : !Plugin->IsEnabled()         ? TEXT("its plugin is disabled")
			   : !Plugin->CanContainContent() ? TEXT("its plugin has no content")
											  : TEXT("its plugin's content isn't mounted"));
		return;
	}

	// The plugin's mount point, e.g. "/PinataBears/"
	FString MountedAssetPath = Plugin->GetMountedAssetPath();
	MountedAssetPath.RemoveFromEnd(TEXT("/"));
	FContentBrowserModule& ContentBrowser = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	ContentBrowser.Get().SyncBrowserToFolders({MountedAssetPath});
}

TSharedPtr<IPlugin> FModioUgcContext::FindUgcPlugin(const FString& RootDirectory)
{
	if (RootDirectory.IsEmpty())
	{
		return nullptr;
	}

	// The plugin manager finds plugins by name, so match the directory each discovered plugin's descriptor is in
	const FString Directory = NormalizeUgcDirectory(RootDirectory);
	for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetDiscoveredPlugins())
	{
		if (FPaths::IsSamePath(NormalizeUgcDirectory(FPaths::GetPath(Plugin->GetDescriptorFileName())), Directory))
		{
			return Plugin;
		}
	}
	return nullptr;
}

TOptional<FPluginDescriptor> FModioUgcContext::FindUgcPluginDescriptor(const FString& RootDirectory)
{
	if (const TSharedPtr<IPlugin> Plugin = FindUgcPlugin(RootDirectory))
	{
		return Plugin->GetDescriptor();
	}

	const FString DescriptorFile =
		RootDirectory.IsEmpty() ? FString() : FindPluginDescriptorFile(NormalizeUgcDirectory(RootDirectory));
	FPluginDescriptor Descriptor;
	FText FailReason;
	if (DescriptorFile.IsEmpty() || !Descriptor.Load(DescriptorFile, FailReason))
	{
		return {};
	}
	return Descriptor;
}

bool FModioUgcContext::IsUgcPluginDirectory(const FString& RootDirectory)
{ return !RootDirectory.IsEmpty() && !FindPluginDescriptorFile(NormalizeUgcDirectory(RootDirectory)).IsEmpty(); }

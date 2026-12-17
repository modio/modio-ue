/*
 *  Copyright (C) 2025-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "ModioEditorSettings.h"

#include "Interfaces/IPluginManager.h"
#include "Modules/ModuleManager.h"
#include "Objects/ModioCoreToolMenuActions.h"
#include "Objects/ModioOpenSettingsAction.h"
#include "Objects/ModioOpenWeblinkAction.h"
#include "Types/ModioToolMenuEntry.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioEditorSettings)

#define LOCTEXT_NAMESPACE "ModioEditorSettings"

UModioEditorSettings::UModioEditorSettings(const FObjectInitializer& Initializer) : Super(Initializer)
{
	GettingStartedWidget = TSoftObjectPtr<UEditorUtilityWidgetBlueprint>(
		FSoftObjectPath("/Modio/GettingStarted/OnboardingGuideWidget.OnboardingGuideWidget"));

	// Maybe move these to some other file/namespace just for neatness.
	GettingStartedEntries.Add(FModioGettingStartedEntry(
		true, LOCTEXT("DocumentationEntryName", "Documentation"),
		LOCTEXT("DocumentationEntryDescription", "Plugin's concepts, how to guides, and class documentation"),
		TSoftObjectPtr<UTexture2D>(FSoftObjectPath("/Modio/GettingStarted/T_documentation_D.T_documentation_D")),
		UModioOpenWeblinkAction::StaticClass(), "https://docs.mod.io/unreal"));
	GettingStartedEntries.Add(FModioGettingStartedEntry(
		true, LOCTEXT("SettingsEntryName", "Settings"),
		LOCTEXT("SettingsEntryDescription", "Required settings for the plugin to function correctly"),
		TSoftObjectPtr<UTexture2D>(FSoftObjectPath("/Modio/GettingStarted/T_tutorials_D.T_tutorials_D")),
		UModioOpenSettingsAction::StaticClass(), ""));
	GettingStartedEntries.Add(FModioGettingStartedEntry(
		true, LOCTEXT("GithubEntryName", "mod.io Github"),
		LOCTEXT("GithubEntryDescription", "Access source code for our C++ SDK, Unreal and Unity plugins"),
		TSoftObjectPtr<UTexture2D>(FSoftObjectPath("/Modio/GettingStarted/T_github_D.T_github_D")),
		UModioOpenWeblinkAction::StaticClass(), "https://github.com/modio"));
	GettingStartedEntries.Add(FModioGettingStartedEntry(
		true, LOCTEXT("DiscordEntryName", "mod.io Discord"),
		LOCTEXT("DiscordEntryDescription",
				"Join our Discord to ask questions or talk to other developers adding UGC to their titles"),
		TSoftObjectPtr<UTexture2D>(FSoftObjectPath("/Modio/GettingStarted/T_discord_D.T_discord_D")),
		UModioOpenWeblinkAction::StaticClass(), "https://discord.mod.io"));
	GettingStartedEntries.Add(
		FModioGettingStartedEntry(true, LOCTEXT("RestApiEntryName", "REST API Documentation"),
								  LOCTEXT("RestApiEntryDescription", "Documentation for our low-level REST API"),
								  TSoftObjectPtr<UTexture2D>(FSoftObjectPath("/Modio/GettingStarted/T_api_D.T_api_D")),
								  UModioOpenWeblinkAction::StaticClass(), "https://docs.mod.io/restapi"));

	const TSharedPtr<IPlugin> ComponentUIPlugin = IPluginManager::Get().FindPlugin("ModioComponentUI");
	if (!ComponentUIPlugin.IsValid() || !ComponentUIPlugin->IsEnabled())
	{
		GettingStartedEntries.Add(FModioGettingStartedEntry(
			true, LOCTEXT("DownloadComponentUIName", "Download Component UI"),
			LOCTEXT("DownloadComponentUIDescription",
					"Download the mod.io Component UI Plugin for building custom UGC Browser UIs"),
			TSoftObjectPtr<UTexture2D>(FSoftObjectPath("/Modio/GettingStarted/T_modbrowser_D.T_modbrowser_D")),
			UModioOpenWeblinkAction::StaticClass(), "https://github.com/modio/modio-ue-component-ui"));
	}

	// Set up all our tooling for the mod.io core plugin. These are saved to config, so if names or
	// descriptions change, keep their LOCTEXT keys so projects that have saved them pick up the change
	const TSoftObjectPtr<UObject> LogInIcon(FSoftObjectPath("/Modio/GettingStarted/T_LogIn_D.T_LogIn_D"));
	const TSoftObjectPtr<UObject> LogOutIcon(FSoftObjectPath("/Modio/GettingStarted/T_LogOut_D.T_LogOut_D"));

	FModioToolMenuSection CoreSection;
	CoreSection.Name = LOCTEXT("CoreSectionName", "mod.io");
	CoreSection.Entries.Add(FModioToolMenuEntry(LOCTEXT("CoreLogInName", "Log In"),
												LOCTEXT("CoreLogInDescription", "Log in to the mod.io service."),
												UModioLogInToolMenuAction::StaticClass(), LogInIcon));
	CoreSection.Entries.Add(FModioToolMenuEntry(LOCTEXT("CoreLogOutName", "Log Out"),
												LOCTEXT("CoreLogOutDescription", "Log out of the mod.io service."),
												UModioLogOutToolMenuAction::StaticClass(), LogOutIcon));
	CoreSection.Footer = UModioAccountToolMenuFooter::StaticClass();
	ToolEntries.Add(CoreSection);

	// UGC Profile entries for creating and editing Ugc profiles
	FModioToolMenuSection UgcProfileSection;
	UgcProfileSection.Name = LOCTEXT("UgcProfileSectionName", "[UGC_NAME]");
	UgcProfileSection.Entries.Add(
		FModioToolMenuEntry(LOCTEXT("UGCProfileCreateName", "New [UGC_NAME]"),
							LOCTEXT("UGCProfileCreateDescription", "Add a new [UGC_NAME] to mod.io"),
							UModioCreateUgcProfileToolMenuAction::StaticClass()));
	UgcProfileSection.Entries.Add(FModioToolMenuEntry(
		LOCTEXT("UGCSelectName", "Select [UGC_NAME]"),
		LOCTEXT("UGCSelectDescription",
				"Choose the [UGC_NAME], and its root directory, that the other [UGC_NAME] tools act on"),
		UModioSelectUgcToolMenuAction::StaticClass()));
	UgcProfileSection.Entries.Add(FModioToolMenuEntry(
		LOCTEXT("UGCRecentName", "Recent [UGC_NAME]"),
		LOCTEXT("UGCRecentDescription", "Select a recently selected [UGC_NAME] again"),
		UModioRecentUgcToolMenuAction::StaticClass()));
	UgcProfileSection.Footer = UModioSelectedUgcToolMenuFooter::StaticClass();
	ToolEntries.Add(UgcProfileSection);

	// Entries that act on the Selected UGC
	FModioToolMenuSection EditUgcSection;
	EditUgcSection.Name = LOCTEXT("EditUgcSectionName", "Edit [UGC_NAME]");
	EditUgcSection.Entries.Add(
		FModioToolMenuEntry(LOCTEXT("UGCProfileEditName", "Edit [UGC_NAME] Profile"),
							LOCTEXT("UGCProfileEditDescription", "Edit the Selected [UGC_NAME]'s profile on mod.io"),
							UModioEditUgcProfileToolMenuAction::StaticClass()));
	EditUgcSection.Entries.Add(FModioToolMenuEntry(
		LOCTEXT("UGCProfilePublishFilesName", "Publish [UGC_NAME] Files"),
		LOCTEXT("UGCProfilePublishFilesDescription",
				"Upload the Selected [UGC_NAME]'s files to mod.io, and publish them or keep them as a draft"),
		UModioPublishUgcFilesToolMenuAction::StaticClass()));
	ToolEntries.Add(EditUgcSection);

	// Cloud Cooking entries for publishing source files and browsing mod file cooks
	FModioToolMenuSection CloudCookingSection;
	CloudCookingSection.Name = LOCTEXT("CloudCookingSectionName", "Cloud Cooking");
	CloudCookingSection.Entries.Add(FModioToolMenuEntry(
		LOCTEXT("UGCProfilePublishCloudCookingName", "Publish Source Files"),
		LOCTEXT("UGCProfilePublishCloudCookingDescription", "Upload [UGC_NAME] source files for cloud cooking"),
		UModioPublishSourceFilesToolMenuAction::StaticClass()));
	CloudCookingSection.Entries.Add(FModioToolMenuEntry(LOCTEXT("ModFileCookName", "Cloud Cooking Results"),
														LOCTEXT("ModFileCookDescription", "Browse [UGC_NAME] file cooks"),
														UModioCloudCookingResultsToolMenuAction::StaticClass()));
	ToolEntries.Add(CloudCookingSection);
}

#undef LOCTEXT_NAMESPACE
/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "ModioEditorUtilityFunctions.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "CoreGlobals.h"
#include "Editor.h"
#include "ISettingsModule.h"
#include "LevelEditor.h"
#include "Misc/EngineVersionComparison.h"
#include "ModioEditorPerProjectUserSettings.h"
#include "ModioEditorSettings.h"
#include "Modules/ModuleManager.h"
#include "Objects/ModioStaticExecutionBase.h"
#include "Templates/UnrealTemplate.h"
#include "Types/ModioToolMenuEntry.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioEditorUtilityFunctions)

void UModioEditorUtilityFunctions::SelectAssetsInContentBrowser(const TArray<FString>& AssetPaths)
{
	TGuardValue<bool> UnattendedScriptGuard(GIsRunningUnattendedScript, true);

	if (GEditor)
	{
		TArray<FAssetData> Assets;
		for (const FString& AssetPath : AssetPaths)
		{
			FString FailureReason;
			FAssetRegistryModule& AssetRegistryModule =
				FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
#if UE_VERSION_OLDER_THAN(5, 1, 0)
			FAssetData Asset = AssetRegistryModule.Get().GetAssetByObjectPath(*AssetPath);
#else
			FAssetData Asset = AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(AssetPath));
#endif
			if (Asset.IsValid())
			{
				Assets.Add(Asset);
			}
		}
		if (Assets.Num() > 0)
		{
			GEditor->SyncBrowserToObjects(Assets);
		}
	}
}

void UModioEditorUtilityFunctions::SetDisplayGettingStartedWidgetOnStartup(bool bNewValue)
{
	if (UModioEditorPerProjectUserSettings* EditorUserSettings =
			GetMutableDefault<UModioEditorPerProjectUserSettings>())
	{
		EditorUserSettings->bShowGettingStartedOnStartup = bNewValue;
		EditorUserSettings->SaveConfig();
	}
}

void UModioEditorUtilityFunctions::SetDisplayToolsMenuItem(bool bNewValue)
{
	if (UModioEditorSettings* EditorSettings = GetMutableDefault<UModioEditorSettings>())
	{
		EditorSettings->bDisplayToolsMenuItem = bNewValue;
		EditorSettings->SaveConfig();
	}
}

void UModioEditorUtilityFunctions::OpenTutorialBrowser()
{
	FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>(TEXT("LevelEditor"));
	LevelEditorModule.GetLevelEditorTabManager()->TryInvokeTab(FTabId("TutorialsBrowser"));
}

void UModioEditorUtilityFunctions::OpenModioSettings()
{
#if WITH_EDITOR
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->ShowViewer("Project", "Plugins", "mod.io");
	}
#endif
}

void UModioEditorUtilityFunctions::AddGettingStartedWidgetEntries(TSet<FModioGettingStartedEntry> NewEntries)
{
	if (UModioEditorSettings* EditorSettings = GetMutableDefault<UModioEditorSettings>())
	{
		EditorSettings->SubmoduleGettingStartedEntries.Append(NewEntries);
	}
}

void UModioEditorUtilityFunctions::AddToolWindowEntries(const TArray<FModioToolMenuSection>& NewEntries)
{
	if (UModioEditorSettings* EditorSettings = GetMutableDefault<UModioEditorSettings>())
	{
		EditorSettings->SubmoduleToolEntries.Append(NewEntries);
	}
}

bool UModioEditorUtilityFunctions::ExecuteStaticExecutor(UObject* Context,
														 TSubclassOf<UModioStaticExecutionBase> Executor, FString Args)
{
	if (Executor)
	{
		if (UModioStaticExecutionBase* ExecutorRef = NewObject<UModioStaticExecutionBase>(Context, Executor))
		{
			return ExecutorRef->ExecuteAction(Args);
		}
		else
		{
			UE_LOG(LogTemp, Warning,
				   TEXT("Tried to execute a Static Executor, but failed to create the object provided."));
			return false;
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Tried to execute a Static Executor, but null class was provided."));
	return false;
}

TArray<TPair<FText, EModioModfilePlatform>> UModioEditorUtilityFunctions::GetModfilePlatformOptions()
{
	TArray<EModioModfilePlatform> SupportedPlatforms =
	{
		EModioModfilePlatform::Windows, 
		EModioModfilePlatform::Linux, 
		EModioModfilePlatform::XboxOne,
		EModioModfilePlatform::XboxSeriesX, 
		EModioModfilePlatform::PS4,
		EModioModfilePlatform::PS5,
		EModioModfilePlatform::Switch,      
		EModioModfilePlatform::Switch2,
	};

	UEnum* ModfilePlatformEnum = StaticEnum<EModioModfilePlatform>();
	TArray<TTuple<FText, EModioModfilePlatform>> PlatformOptions;
	for (auto& Platform : SupportedPlatforms)
	{
		PlatformOptions.Emplace(ModfilePlatformEnum->GetDisplayNameTextByValue(static_cast<int64>(Platform)), Platform);
	}

	return PlatformOptions;
}
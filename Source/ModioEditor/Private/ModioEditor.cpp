/*
 *  Copyright (C) 2025-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "ModioEditor.h"
#include "Misc/EngineVersionComparison.h"
#include "ModioEditorSettings.h"
#include "Runtime/Launch/Resources/Version.h"

#if WITH_EDITOR
#include "Editor.h"
#include "EditorUtilitySubsystem.h"
#include "EditorUtilityWidgetBlueprint.h"
#include "ISettingsModule.h"
#include "Interfaces/IMainFrameModule.h"
#include "Modules/ModuleManager.h"

#include "GenericPlatform/GenericPlatformMisc.h"
#include "Interfaces/IPluginManager.h"
#include "Libraries/ModioSDKLibrary.h"
#include "Misc/MessageDialog.h"
#include "ModioEditorPerProjectUserSettings.h"
#include "ModioEditorWindowStyle.h"
#include "ToolMenus.h"
#include "WindowManager.h"
#include "Widgets/SModioEditorWindowCompoundWidget.h"
#endif

#include "DetailCustomizations/ModioSettingsDetails.h"
#include "ModioSettings.h"

#include "ModioSubsystem.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Notifications/NotificationManager.h"
#include "HAL/FileManagerGeneric.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Libraries/ModioErrorConditionLibrary.h"
#include "Misc/FileHelper.h"
#include "Objects/ModioCoreToolMenuActions.h"
#include "Widgets/Notifications/SNotificationList.h"

DEFINE_LOG_CATEGORY(ModioEditor);

const FVector2D DefaultImageSize = FVector2D(48.f, 48.f);
const FVector2D GameLogoSize = FVector2D(320.f, 180.f);

#define LOCTEXT_NAMESPACE "FModioEditor"

void FModioEditor::StartupModule()
{
	#if WITH_EDITOR
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FModioEditor::Tick));
	LoadResources();
	LoadModioSubsystem();
	// The user's Selected UGC from their last session can be restored once they're logged in
	OnLoggedIn().AddRaw(&UgcContext, &FModioUgcContext::RestoreSelectedUgc);
	OnLoggedIn().AddRaw(&UgcContext, &FModioUgcContext::CacheMissingUgcNames);

	FPropertyEditorModule& PropertyModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	PropertyModule.RegisterCustomClassLayout(
		UModioSettings::StaticClass()->GetFName(),
		FOnGetDetailCustomizationInstance::CreateStatic(&FModioSettingsDetails::MakeInstance));

	PropertyModule.NotifyCustomizationModuleChanged();

	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->RegisterSettings(
			"Project", "Plugins", "mod.io Editor", LOCTEXT("EditorSettingsName", "mod.io Editor"),
			LOCTEXT("EditorSettingsDescription", "Configure the mod.io plugin's editor-specific behaviour"),
			GetMutableDefault<UModioEditorSettings>());

		SettingsModule->RegisterSettings(
			"Project", "Plugins", "mod.io User Editor", LOCTEXT("UserEditorSettingsName", "mod.io Editor User"),
			LOCTEXT("UserEditorSettingsDescription", "Configure the mod.io plugin's editor-specific behaviour"),
			GetMutableDefault<UModioEditorPerProjectUserSettings>());
	}
	if (GetMutableDefault<UModioEditorPerProjectUserSettings>()->bShowGettingStartedOnStartup)
	{
		IMainFrameModule& MainFrameModule = IMainFrameModule::Get();
		if (MainFrameModule.IsWindowInitialized())
		{
			DisplayGettingStarted();
		}
		else
		{
			MainFrameModule.OnMainFrameCreationFinished().AddStatic(&FModioEditor::DisplayGettingStarted_PostMainFrame);
		}
	}

	FModioEditorWindowStyle::Initialize();
	FModioEditorWindowStyle::ReloadTextures();

	UICommands = MakeShareable(new FUICommandList);

	if (GetMutableDefault<UModioEditorSettings>()->bDisplayToolsMenuItem)
	{
		UToolMenus::RegisterStartupCallback(
			FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FModioEditor::RegisterMenus));
	}

	WindowManager::Get().RegisterObjectCustomizations();
	#endif // WITH_EDITOR
}

void FModioEditor::ShutdownModule()
{
	#if WITH_EDITOR
	if (TickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
		TickHandle.Reset();
	}

	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->UnregisterSettings("Project", "Plugins", "mod.io Editor");
	}

	UToolMenus::UnRegisterStartupCallback(this);

	UToolMenus::UnregisterOwner(this);

	FModioEditorWindowStyle::Shutdown();

	WindowManager::Get().UnregisterObjectCustomizations();
	#endif // WITH_EDITOR
}

void FModioEditor::LoadModioSubsystem()
{
	FModioInitializeOptions InitializeOptions =
		UModioSDKLibrary::GetProjectInitializeOptionsForSessionId(FString("ModioUnrealEditor"));

	if (GEngine)
	{
		ModioSubsystem = GEngine->GetEngineSubsystem<UModioSubsystem>();
		if (ModioSubsystem)
		{
			ModioSubsystem->InitializeAsync(InitializeOptions,
			                                FOnErrorOnlyDelegateFast::CreateRaw(this, &FModioEditor::OnInitCallback));
		}
	}
}

void FModioEditor::OnInitCallback(FModioErrorCode ErrorCode)
{
	if (!ErrorCode ||
	    UModioErrorConditionLibrary::ErrorCodeMatches(ErrorCode, EModioErrorCondition::SDKAlreadyInitialized))
	{
		// TODO: Enable mod management in relevant tooling, i.e. when publishing to know when it's completed
		// EnableModManagement();

		GetGameInfo(FOnGetGameInfoDelegateFast::CreateLambda([](FModioErrorCode ErrorCode, TOptional<FModioGameInfo>) {
			if (ErrorCode)
			{
				FText Message = FText::Format(
					LOCTEXT("{0}", "{1}"), FText::FromString("ModioGameInfoError"),
					FText::FromString(FString::Printf(TEXT("Could not retrieve game information from mod.io\n%s"),
							  *ErrorCode.GetErrorMessage())));
				FMessageDialog::Open(EAppMsgType::Ok, Message);
			}
		}));

		UgcContext.RestoreSelectedUgc();
		UgcContext.CacheMissingUgcNames();
	}
	else
	{
		UE_LOG(ModioEditor, Error,
		       TEXT("ModioSubsystem - OnInitCallback - Could not initialize ModioSubsystem - ErrorCode: %d | "
			       "ErrorMessage: %s"),
		       ErrorCode.GetValue(), *ErrorCode.GetErrorMessage());
	}
}

void FModioEditor::LoadResources()
{
	ResourcesPath = IPluginManager::Get().FindPlugin("Modio")->GetBaseDir() / TEXT("Source/ModioEditor/Resources/");
	if (FPaths::DirectoryExists(ResourcesPath))
	{
		TArray<FString> Files;
		FFileManagerGeneric::Get().FindFilesRecursive(Files, *ResourcesPath, TEXT("*.png"), true, false, false);
		for (FString File : Files)
		{
			FString Key = FPaths::GetBaseFilename(File);
			FSlateDynamicImageBrush* DynamicImageBrush =
				new FSlateDynamicImageBrush(FName(*File), Key.Contains("Logo_") ? GameLogoSize : DefaultImageSize);
			TexturePool.Add(Key, DynamicImageBrush);
		}
	}

}

void FModioEditor::UnloadResources()
{
	TexturePool.Empty();
}

void FModioEditor::DownloadImage(const FString& URL, FVector2D Size, const FString& SaveAs,
								 TFunction<void(bool)> OnComplete)
{
	FHttpModule* HttpModule = &FHttpModule::Get();

#if UE_VERSION_NEWER_THAN(4, 25, 0)
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = HttpModule->CreateRequest();
#else
	TSharedRef<IHttpRequest> Request = HttpModule->CreateRequest();
#endif

	Request->SetURL(URL);
	Request->SetVerb("GET");
	Request->OnProcessRequestComplete().BindLambda(
		[this, URL, SaveAs, OnComplete, Size](FHttpRequestPtr, FHttpResponsePtr Response, bool bWasSuccessful) {
			if (!bWasSuccessful || !Response.IsValid() || !EHttpResponseCodes::IsOk(Response->GetResponseCode()))
			{
				const FString Content = Response.IsValid() ? Response->GetContentAsString() : TEXT("<no response>");
				UE_LOG(ModioEditor, Error, TEXT("DownloadImage - Request Failed - url: %s | content: %s"), *URL,
					   *Content);
				if (OnComplete)
				{
					OnComplete(false);
				}
				return;
			}

			if (!FFileHelper::SaveArrayToFile(Response->GetContent(), *SaveAs))
			{
				UE_LOG(ModioEditor, Error, TEXT("DownloadImage - Failed to save image to: %s"), *SaveAs);
				if (OnComplete)
				{
					OnComplete(false);
				}
				return;
			}

			const FString Key = FPaths::GetBaseFilename(SaveAs);
			if (!TexturePool.Contains(Key))
			{
				TexturePool.Add(Key, new FSlateDynamicImageBrush(FName(*SaveAs), Size));
			}

			if (OnComplete)
			{
				OnComplete(true);
			}
		});
	Request->ProcessRequest();
}

bool FModioEditor::Tick(float DeltaTime)
{
	#if WITH_EDITOR
	if (GEditor)
	{
		if (ModioSubsystem && !ModioSubsystem->IsUsingBackgroundThread())
		{
			ModioSubsystem->RunPendingHandlers();
		}

		if (UploadToastNotification.IsValid())
		{
			UpdateModFileUploadTracking();
		}
	}
	#endif
	return true;
}

void FModioEditor::EnableModManagement()
{
	ModioSubsystem->EnableModManagement(
		FOnModManagementDelegateFast::CreateRaw(this, &FModioEditor::OnModManagementCallback));
}

void FModioEditor::OnModManagementCallback(FModioModManagementEvent Event)
{
	UE_LOG(ModioEditor, Verbose, TEXT("ModEvent: %d, ID: %s, Msg: %s"), (int) Event.Event, *Event.ID.ToString(),
		   *Event.Status.GetErrorMessage());

	// Only upload events finish an upload, e.g. not installing the same UGC because its creator is subscribed to it
	const bool bIsUploadEvent = Event.Event == EModioModManagementEventType::BeginUpload ||
								Event.Event == EModioModManagementEventType::Uploaded;
	if (!bIsUploadEvent || !UploadingModInfo.IsSet() || Event.ID != UploadingModInfo->ModId)
	{
		return;
	}

	// Completed, either through success or failure
	if (Event.Status || Event.Event == EModioModManagementEventType::Uploaded)
	{
		EndModFileUploadTracking(Event);
	}
}

void FModioEditor::SubmitUgcFilesAsync(const FModioModInfo& ModInfo, const FModioCreateModFileParams& Params,
									   bool bMakePublic, FOnModioUgcFilesSubmitted Callback)
{
	auto FailToStart = [this, &Callback](const FModioErrorCode& ErrorCode, const FString& Reason) {
		UE_LOG(ModioEditor, Error, TEXT("Could not publish UGC files: %s"), *Reason);
		FNotificationInfo Info(Localize("PublishUgcFilesFailed", "Publishing [UGC_NAME] Files Failed"));
		Info.SubText = FText::FromString(Reason);
		Info.ExpireDuration = 10.f;
		AddOutputLogHyperlink(Info);
		ShowToastNotification(Info, SNotificationItem::CS_Fail);
		Callback.ExecuteIfBound(ErrorCode, TOptional<FModioModInfo>());
	};

	// SubmitNewModFileForMod only logs these problems, so they're checked first to report them
	if (IsUploadInProgress())
	{
		FailToStart(FModioErrorCode::SystemError(), TEXT("Another upload is in progress. Wait for it to finish."));
		return;
	}
	if (!ModioSubsystem || !ModioSubsystem->QueryUserProfile().IsSet())
	{
		FailToStart(FModioErrorCode::SystemError(), TEXT("You must be logged in to mod.io."));
		return;
	}

	UploadingModInfo = ModInfo;
	UploadingSourceFile = false;
	bUploadingActiveRelease = Params.bSetAsActiveRelease.Get(true);
	bMakeUploadPublic = bMakePublic;
	UploadCallback = MoveTemp(Callback);

	UE_LOG(ModioEditor, Display, TEXT("Publishing files for UGC '%s' (ID %s) from '%s' %s"), *ModInfo.ProfileName,
		   *ModInfo.ModId.ToString(), *Params.PathToModRootDirectory,
		   bUploadingActiveRelease ? TEXT("as its current release") : TEXT("as a draft"));

	// Mod management must be enabled before the upload is queued, or the upload is dropped
	if (BeginModFileUploadTracking())
	{
		ModioSubsystem->SubmitNewModFileForMod(ModInfo.ModId, Params);
	}
}

void FModioEditor::SubmitSourceFilesAsync(const FModioModInfo& ModInfo, const FModioCreateSourceFileParams& Params,
										  FOnModioUgcFilesSubmitted Callback)
{
	auto FailToStart = [this, &Callback](const FModioErrorCode& ErrorCode, const FString& Reason) {
		UE_LOG(ModioEditor, Error, TEXT("Could not upload UGC source files: %s"), *Reason);
		FNotificationInfo Info(Localize("UploadSourceFilesFailed", "Uploading [UGC_NAME] Source Files Failed"));
		Info.SubText = FText::FromString(Reason);
		Info.ExpireDuration = 10.f;
		AddOutputLogHyperlink(Info);
		ShowToastNotification(Info, SNotificationItem::CS_Fail);
		Callback.ExecuteIfBound(ErrorCode, TOptional<FModioModInfo>());
	};

	if (IsUploadInProgress())
	{
		FailToStart(FModioErrorCode::SystemError(), TEXT("Another upload is in progress. Wait for it to finish."));
		return;
	}
	if (!ModioSubsystem || !ModioSubsystem->QueryUserProfile().IsSet())
	{
		FailToStart(FModioErrorCode::SystemError(), TEXT("You must be logged in to mod.io."));
		return;
	}

	UploadingModInfo = ModInfo;
	UploadingSourceFile = true;
	bUploadingActiveRelease = false;
	bMakeUploadPublic = false;
	UploadCallback = MoveTemp(Callback);

	UE_LOG(ModioEditor, Display, TEXT("Uploading source files for UGC '%s' (ID %s) from '%s'"), *ModInfo.ProfileName,
		   *ModInfo.ModId.ToString(), *Params.PathToModRootDirectory);

	// Mod management must be enabled before the upload is queued, or the upload is dropped
	if (BeginModFileUploadTracking())
	{
		ModioSubsystem->SubmitNewSourceFileForMod(ModInfo.ModId, Params);
	}
}

void FModioEditor::CancelModFileUpload()
{
	if (!IsUploadInProgress())
	{
		return;
	}

	UE_LOG(ModioEditor, Display, TEXT("Cancelled the upload of files for UGC %s"), *UploadingModInfo->ModId.ToString());
	FModioModManagementEvent Event;
	Event.ID = UploadingModInfo->ModId;
	Event.Event = EModioModManagementEventType::Uploaded;
	Event.Status = FModioErrorCode::CancelledError();
	EndModFileUploadTracking(Event, /*bCancelled*/ true);
}

bool FModioEditor::BeginModFileUploadTracking()
{
	UploadTrackingToken = MakeShared<uint8>();
	const FModioErrorCode EnableError =
		ModioSubsystem->EnableModManagement(FOnModManagementDelegateFast::CreateSPLambda(
			UploadTrackingToken.ToSharedRef(),
			[this](FModioModManagementEvent Event) { OnModManagementCallback(MoveTemp(Event)); }));
	bUploadOwnsModManagement = !EnableError;

	FNotificationInfo Info(UploadingSourceFile
							   ? Localize("UploadingSourceFiles", "Uploading [UGC_NAME] Source Files...")
							   : Localize("PublishingUgcFiles", "Publishing [UGC_NAME] Files..."));
	// Failures stay on screen until they're dismissed, so the message can be read
	TSharedRef<TWeakPtr<SNotificationItem>> ToastHolder = MakeShared<TWeakPtr<SNotificationItem>>();
	Info.ButtonDetails.Add(FNotificationButtonInfo(LOCTEXT("UploadFailureConfirm", "Dismiss"), FText::GetEmpty(),
												   FSimpleDelegate::CreateLambda([ToastHolder]() {
													   if (TSharedPtr<SNotificationItem> Toast = ToastHolder->Pin())
													   {
														   Toast->ExpireAndFadeout();
													   }
												   }),
												   SNotificationItem::CS_Fail));
	// Only cancels the upload that this toast tracks. The toast stays pending after tracking ends while a hidden UGC
	// is made public, and by then another upload may have started.
	Info.ButtonDetails.Add(FNotificationButtonInfo(LOCTEXT("UploadCancel", "Cancel Upload"), FText::GetEmpty(),
												   FSimpleDelegate::CreateLambda([this, ToastHolder]() {
													   const TSharedPtr<SNotificationItem> Toast = ToastHolder->Pin();
													   if (Toast.IsValid() && Toast == UploadToastNotification)
													   {
														   CancelModFileUpload();
													   }
												   }),
												   SNotificationItem::CS_Pending));
	Info.bFireAndForget = false;
	Info.bUseSuccessFailIcons = true;
	Info.Image = FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_WhiteCog);
	AddOutputLogHyperlink(Info);

	UploadToastNotification = ShowToastNotification(Info, SNotificationItem::CS_Pending);
	*ToastHolder = UploadToastNotification;

	if (EnableError)
	{
		// e.g. mod management is enabled by a Play In Editor session, whose callback can't report this upload
		UE_LOG(ModioEditor, Error, TEXT("Could not track the upload, as mod management couldn't be enabled: %s"),
			   *EnableError.GetErrorMessage());
		FModioModManagementEvent Event;
		Event.ID = UploadingModInfo.IsSet() ? UploadingModInfo->ModId : FModioModID();
		Event.Event = EModioModManagementEventType::Uploaded;
		Event.Status = EnableError;
		EndModFileUploadTracking(Event);
		return false;
	}
	return true;
}

void FModioEditor::UpdateModFileUploadTracking()
{
	TOptional<FModioModProgressInfo> ProgressInfo = ModioSubsystem->QueryCurrentModUpdate();
	if (!ProgressInfo.IsSet() || !UploadToastNotification.IsValid())
	{
		return;
	}

	const EModioModProgressState State = ProgressInfo->GetCurrentState();
	if (State != EModioModProgressState::Compressing && State != EModioModProgressState::Uploading)
	{
		return;
	}

	const float CurrentProgress = static_cast<float>(ProgressInfo->GetCurrentProgress(State));
	const float TotalProgress = static_cast<float>(ProgressInfo->GetTotalProgress(State));
	const int32 Percentage = TotalProgress > 0.f ? FMath::RoundToInt((CurrentProgress / TotalProgress) * 100.0f) : 0;
	UploadToastNotification->SetSubText(
		State == EModioModProgressState::Compressing
			? FText::Format(LOCTEXT("CompressingModfile", "Zipping {0}%"), FText::AsNumber(Percentage))
			: FText::Format(LOCTEXT("UploadingModfile", "Uploading {0}%"), FText::AsNumber(Percentage)));
}

void FModioEditor::CompleteUploadToast(const TSharedPtr<SNotificationItem>& Toast, bool bSucceeded, const FText& Text,
									   const FText& SubText)
{
	if (!Toast.IsValid())
	{
		return;
	}

	Toast->SetText(Text);
	Toast->SetSubText(SubText);
	Toast->SetCompletionState(bSucceeded ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	if (bSucceeded)
	{
		// Failures stay until they're dismissed, to give time to follow the link to the Output Log
		Toast->SetExpireDuration(4.f);
		Toast->ExpireAndFadeout();
	}
}

void FModioEditor::EndModFileUploadTracking(const FModioModManagementEvent& Event, bool bCancelled)
{
	if (bUploadOwnsModManagement)
	{
		// Also cancels the upload, if it's still in progress
		ModioSubsystem->DisableModManagement();
		bUploadOwnsModManagement = false;
	}
	// Disabling mod management doesn't discard events already queued to the game thread, so they're ignored from here
	UploadTrackingToken.Reset();

	// Reset first, so another upload can start from the callback
	const TOptional<FModioModInfo> ModInfo = UploadingModInfo;
	const bool bWasSourceFile = UploadingSourceFile;
	const bool bWasActiveRelease = bUploadingActiveRelease;
	const bool bMakePublic = bMakeUploadPublic;
	const FOnModioUgcFilesSubmitted Callback = UploadCallback;
	const TSharedPtr<SNotificationItem> Toast = UploadToastNotification;
	UploadingModInfo.Reset();
	UploadingSourceFile = false;
	bUploadingActiveRelease = false;
	bMakeUploadPublic = false;
	UploadCallback.Unbind();
	UploadToastNotification.Reset();

	if (Event.Status)
	{
		if (bCancelled)
		{
			CompleteUploadToast(Toast, false,
								bWasSourceFile
									? Localize("UploadSourceFilesCancelled", "Uploading [UGC_NAME] Source Files Cancelled")
									: Localize("PublishUgcFilesCancelled", "Publishing [UGC_NAME] Files Cancelled"));
		}
		else
		{
			UE_LOG(ModioEditor, Error, TEXT("Could not upload files for UGC %s: %s (error %d)"),
				   ModInfo.IsSet() ? *ModInfo->ModId.ToString() : TEXT("<none>"), *Event.Status.GetErrorMessage(),
				   Event.Status.GetValue());
			CompleteUploadToast(Toast, false,
								bWasSourceFile
									? Localize("UploadSourceFilesFailed", "Uploading [UGC_NAME] Source Files Failed")
									: Localize("PublishUgcFilesFailed", "Publishing [UGC_NAME] Files Failed"),
								FText::FromString(Event.Status.GetErrorMessage()));
		}
		Callback.ExecuteIfBound(Event.Status, TOptional<FModioModInfo>());
		return;
	}

	UE_LOG(ModioEditor, Display, TEXT("Uploaded files for UGC %s"),
		   ModInfo.IsSet() ? *ModInfo->ModId.ToString() : TEXT("<none>"));

	if (bWasSourceFile)
	{
		CompleteUploadToast(Toast, true, Localize("UploadedSourceFiles", "Uploaded [UGC_NAME] Source Files!"));

		// Open the cook results to show the user the progress of their cook
		if (ModInfo.IsSet())
		{
			UgcContext.SelectUgc(*ModInfo);
			UModioCloudCookingResultsToolMenuAction::OpenCloudCookingResultsDialog();
		}
		Callback.ExecuteIfBound(FModioErrorCode(), ModInfo);
		return;
	}

	const FText SuccessText = bWasActiveRelease
								  ? Localize("PublishedUgcFiles", "Published [UGC_NAME] Files!")
								  : Localize("UploadedUgcFilesAsDraft", "Uploaded [UGC_NAME] Files as a Draft!");
	if (!ModInfo.IsSet())
	{
		CompleteUploadToast(Toast, true, SuccessText);
		Callback.ExecuteIfBound(FModioErrorCode(), ModInfo);
		return;
	}
	if (!bMakePublic || ModInfo->Visibility != EModioObjectVisibilityFlags::Hidden)
	{
		CompleteUploadToast(Toast, true, SuccessText);
		CompleteUploadWithLatestDetails(*ModInfo, Callback);
		return;
	}

	if (Toast.IsValid())
	{
		Toast->SetSubText(Localize("MakingUgcPublic", "Making the [UGC_NAME] public..."));
	}
	UE_LOG(ModioEditor, Display, TEXT("Making UGC %s public"), *ModInfo->ModId.ToString());

	FModioEditModParams EditParams;
	EditParams.Visibility = EModioObjectVisibilityFlags::Public;
	ModioSubsystem->SubmitModChangesAsync(
		ModInfo->ModId, EditParams,
		FOnGetModInfoDelegateFast::CreateLambda([this, Toast, Callback, ModInfo, SuccessText](
													FModioErrorCode ErrorCode, TOptional<FModioModInfo> UpdatedInfo) {
			if (ErrorCode || !UpdatedInfo.IsSet())
			{
				// The files were still uploaded, so this doesn't fail the upload
				UE_LOG(ModioEditor, Error, TEXT("Uploaded files for UGC %s, but could not make it public: %s (error %d)"),
					   *ModInfo->ModId.ToString(), *ErrorCode.GetErrorMessage(), ErrorCode.GetValue());
				CompleteUploadToast(
					Toast, false,
					Localize("PublishedUgcFilesNotPublic", "Published [UGC_NAME] Files, but the [UGC_NAME] is Hidden"),
					Localize("MakeUgcPublicFailed",
							 "Make it public from Edit [UGC_NAME] Profile or on the mod.io website."));
				CompleteUploadWithLatestDetails(*ModInfo, Callback);
				return;
			}

			UE_LOG(ModioEditor, Display, TEXT("Made UGC %s public"), *ModInfo->ModId.ToString());
			UgcContext.RefreshSelectedUgcProfile(UpdatedInfo.GetValue());
			CompleteUploadToast(Toast, true, SuccessText);
			Callback.ExecuteIfBound(FModioErrorCode(), UpdatedInfo);
		}));
}

void FModioEditor::CompleteUploadWithLatestDetails(const FModioModInfo& FallbackModInfo,
												   const FOnModioUgcFilesSubmitted& Callback)
{
	ModioSubsystem->GetModInfoAsync(
		FallbackModInfo.ModId,
		FOnGetModInfoDelegateFast::CreateLambda(
			[this, FallbackModInfo, Callback](FModioErrorCode ErrorCode, TOptional<FModioModInfo> LatestInfo) {
				if (ErrorCode || !LatestInfo.IsSet())
				{
					// The files were still uploaded, so this doesn't fail the upload
					UE_LOG(ModioEditor, Warning,
						   TEXT("Uploaded files for UGC %s, but could not retrieve its latest details, so its "
								"details from before the upload are used: %s"),
						   *FallbackModInfo.ModId.ToString(), *ErrorCode.GetErrorMessage());
					Callback.ExecuteIfBound(FModioErrorCode(), FallbackModInfo);
					return;
				}

				UgcContext.RefreshSelectedUgcProfile(LatestInfo.GetValue());
				Callback.ExecuteIfBound(FModioErrorCode(), LatestInfo);
			}));
}

void FModioEditor::DisplayGettingStarted_PostMainFrame(TSharedPtr<SWindow>, bool)
{
	DisplayGettingStarted();
}

void FModioEditor::DisplayGettingStarted()
{
	#if WITH_EDITOR
	UEditorUtilityWidgetBlueprint* Blueprint =
		GetMutableDefault<UModioEditorSettings>()->GettingStartedWidget.LoadSynchronous();

	if (Blueprint)
	{
		if (UEditorUtilitySubsystem* Subsystem = GEditor->GetEditorSubsystem<UEditorUtilitySubsystem>())
		{
			Subsystem->SpawnAndRegisterTab(Blueprint);
		}
	}
	#endif // WITH_EDITOR
}

void FModioEditor::RegisterMenus()
{
	// Owner will be used for cleanup in call to UToolMenus::UnregisterOwner
	FToolMenuOwnerScoped OwnerScoped(this);

	// Shows the logged in user and the Selected UGC, as they change
	const TAttribute<FText> ToolTip =
		TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateRaw(this, &FModioEditor::GetToolbarToolTip));

	{
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Window");
		{
			FToolMenuSection& Section = Menu->FindOrAddSection("WindowLayout");
            FToolMenuEntry& EntryComboButton = Section.AddEntry(FToolMenuEntry::InitComboButton(
				"ModioMainMenu", FUIAction(),
				FNewToolMenuChoice(
					FOnGetContent::CreateRaw(this, &FModioEditor::PopulateDropdownMenu, UICommands)),
				LOCTEXT("ModioMainMenuLabel", "mod.io"),
				ToolTip,
               FSlateIcon(FModioEditorWindowStyle::GetStyleSetName(), FModioEditorWindowStyle::IconName_ToolsDropdown),
				false));
		}
	}
	{
#if !UE_VERSION_OLDER_THAN(5, 0, 0)
		FName ToolBarName = "LevelEditor.LevelEditorToolBar.PlayToolBar";
		FName ExtensionPoint = "Play";
		#else
		FName ToolBarName = "LevelEditor.LevelEditorToolBar";
		FName ExtensionPoint = "Settings";
		#endif
		UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu(ToolBarName);
		{
			FToolMenuSection& Section = ToolbarMenu->FindOrAddSection(ExtensionPoint);
			{
				FToolMenuEntry& EntryComboButton = Section.AddEntry(FToolMenuEntry::InitComboButton(
					"Modio", FUIAction(),
					FNewToolMenuChoice(
						FOnGetContent::CreateRaw(this, &FModioEditor::PopulateDropdownMenu, UICommands)),
					LOCTEXT("ModioDropDownLabel", "mod.io"),
					ToolTip,
                  FSlateIcon(FModioEditorWindowStyle::GetStyleSetName(), FModioEditorWindowStyle::IconName_ToolsDropdown),
					false));
			}
		}
	}
}

FText FModioEditor::GetToolbarToolTip()
{
	// Shows who is logged in and what the UGC tools act on, without opening the menu
	TArray<FText> Lines;
	Lines.Add(LOCTEXT("ModioToolbarToolTipTitle", "mod.io"));

	const TOptional<FModioUser> CurrentUser =
		ModioSubsystem ? ModioSubsystem->QueryUserProfile() : TOptional<FModioUser>();
	Lines.Add(CurrentUser.IsSet() ? FText::Format(LOCTEXT("ModioToolbarToolTipLoggedIn", "Logged in as: {0}"),
												  FText::FromString(CurrentUser->Username))
								  : LOCTEXT("ModioToolbarToolTipLoggedOut", "Not logged in"));

	const TOptional<FModioEditorSelectedUgc>& Selected = UgcContext.GetSelectedUgc();
	if (Selected.IsSet())
	{
		const FText Name = Selected->Profile.IsSet()
							   ? FText::FromString(Selected->Name)
							   : FText::Format(LOCTEXT("ModioToolbarToolTipLocalUgc", "{0} (local)"),
											   FText::FromString(Selected->Name));
		Lines.Add(FText::Format(FText::FromString(SanitizeStringForUgcTerminology(
									LOCTEXT("ModioToolbarToolTipSelectedUgc", "Selected [UGC_NAME]: {0}").ToString())),
								Name));
	}

	return FText::Join(FText::FromString(TEXT("\n")), Lines);
}

TSharedRef<SWidget> FModioEditor::PopulateDropdownMenu(TSharedPtr<FUICommandList> Commands)
{
	FMenuBuilder MenuBuilder(true, Commands);
	MenuBuilder.SetSearchable(false);
	UModioSubsystem* Subsystem = GEngine ? GEngine->GetEngineSubsystem<UModioSubsystem>() : nullptr;
	TOptional<FModioUser> CurrentUser = Subsystem ? Subsystem->QueryUserProfile() : TOptional<FModioUser>();
	FModioEditor* EditorContext = this;

    auto AddToolEntryToMenu = [EditorContext, Subsystem, &MenuBuilder,
							   this](const FModioToolMenuEntry& Entry) 
	{
		// Disabled in settings, has no action, or the action is unavailable for this game
		if (!Entry.IsVisible(EditorContext))
		{
			return;
		}

		// Each tool can define the slate icon to use. If there is no override fallback to the mod.io cog icon
		const FSlateIcon EntryIcon = Entry.GetSlateIcon();
		const FSlateIcon DefaultToolIcon(
			FModioEditorWindowStyle::GetStyleSetName(),
			FModioEditorWindowStyle::BrushName_WhiteCog);
		
    	FText SanitizedName = FText::FromString(SanitizeStringForUgcTerminology(Entry.Name.ToString()));
		FText SanitizedDesc = FText::FromString(SanitizeStringForUgcTerminology(Entry.Description.ToString()));

		const FCanExecuteAction CanExecuteEntry = FCanExecuteAction::CreateLambda([Entry, EditorContext]() {
			const UModioToolMenuAction* Action = Entry.GetAction();
			return Action && Action->CanExecute(EditorContext);
		});

		if (Entry.GetAction()->HasSubMenu(EditorContext))
		{
			MenuBuilder.AddSubMenu(
				SanitizedName, SanitizedDesc,
				FNewMenuDelegate::CreateLambda([Entry, EditorContext](FMenuBuilder& SubMenuBuilder) {
					if (const UModioToolMenuAction* Action = Entry.GetAction())
					{
						Action->FillSubMenu(EditorContext, SubMenuBuilder);
					}
				}),
				FUIAction(FExecuteAction(), CanExecuteEntry), NAME_None, EUserInterfaceActionType::Button, false,
				EntryIcon.IsSet() ? EntryIcon : DefaultToolIcon);
			return;
		}

		MenuBuilder.AddMenuEntry(
			SanitizedName, 
			SanitizedDesc, 
          EntryIcon.IsSet() ? EntryIcon : DefaultToolIcon,
			FUIAction(FExecuteAction::CreateLambda([&, Entry, SanitizedName, EditorContext, Subsystem]() {
						  const UModioToolMenuAction* Action = Entry.GetAction();
						  if (Action == nullptr)
						  {
							  return;
						  }

						  if (Subsystem == nullptr)
						  {
							  UE_LOG(ModioEditor, Warning,
									 TEXT("Cannot execute mod.io action '%s': ModioSubsystem is null"),
									 *Entry.Name.ToString());
							  return;
						  }

						  Action->Execute(EditorContext);

						  TSharedPtr<SWidget> Widget = Action->CreateWindowContent(EditorContext);
						  if (Widget.IsValid())
						  {
							  WindowManager::Get().OpenEditorWindow(this, Widget, SanitizedName);
						  }
					  }),
					  CanExecuteEntry));
	};

	auto AddToolSectionToMenu = [EditorContext, &MenuBuilder, this, AddToolEntryToMenu](const FModioToolMenuSection& Section) {
		const UModioToolMenuFooter* Footer =
			Section.Footer ? Section.Footer->GetDefaultObject<UModioToolMenuFooter>() : nullptr;
		TSharedPtr<SWidget> FooterWidget = Footer ? Footer->CreateWidget(EditorContext, Section) : nullptr;

		// Hide sections with nothing to show, e.g. when all of their tools are disabled or unavailable
		const bool bHasVisibleEntries = Section.Entries.ContainsByPredicate(
			[EditorContext](const FModioToolMenuEntry& Entry) { return Entry.IsVisible(EditorContext); });
		if (!bHasVisibleEntries && !FooterWidget.IsValid())
		{
			return;
		}

		const FName SectionName = FName(*Section.Name.ToString());
		MenuBuilder.BeginSection(SectionName, FText::FromString(SanitizeStringForUgcTerminology(Section.Name.ToString())));

		// Add all our entries into this section
		for (const FModioToolMenuEntry& Entry : Section.Entries)
		{
			AddToolEntryToMenu(Entry);
		}

		// If we have a footer, separate and render that widget as well
		if (FooterWidget.IsValid())
		{
			if (bHasVisibleEntries)
			{
				MenuBuilder.AddSeparator();
			}
			MenuBuilder.AddWidget(FooterWidget.ToSharedRef(), FText::GetEmpty());
		}

		MenuBuilder.EndSection();
	};

	auto AddToolSectionsToMenu = [AddToolSectionToMenu](const TArray<FModioToolMenuSection>& Sections) {
		for (const FModioToolMenuSection& Section : Sections)
		{
			AddToolSectionToMenu(Section);
		}
	};

	if (UModioEditorSettings* EditorSettings = GetMutableDefault<UModioEditorSettings>())
	{
		AddToolSectionsToMenu(EditorSettings->ToolEntries);
		AddToolSectionsToMenu(EditorSettings->SubmoduleToolEntries);
	}

	return MenuBuilder.MakeWidget();
}

FString FModioEditor::ToNonPlural(const FString& String)
{
	if (String.EndsWith("s", ESearchCase::IgnoreCase))
	{
		FString NonPlural = FString(String);
		NonPlural.RemoveFromEnd("s", ESearchCase::IgnoreCase);
		return NonPlural;
	}
	return String;
}

FString FModioEditor::SanitizeStringForUgcTerminology(FString StringToSanitize, const FString& TerminologyToken /*= "[UGC_NAME]"*/)
{
	if (StringToSanitize.Contains(TerminologyToken))
	{
		// Game info may not have been retrieved yet, e.g. while the subsystem is still initializing
		FString UgcTerminology = ModioGameInfo.IsSet() && !ModioGameInfo->UgcName.IsEmpty()
									 ? ToNonPlural(ModioGameInfo->UgcName)
									 : FString(TEXT("UGC"));
		FString SanitizedString = StringToSanitize.Replace(*TerminologyToken, *UgcTerminology);
		return SanitizedString;
	}
	
	return StringToSanitize;
}

FText FModioEditor::Localize(const FString& Key, const FString& Text)
{
	return FText::Format(LOCTEXT("{0}", "{1}"), FText::FromString(Key),
		FText::FromString(SanitizeStringForUgcTerminology(Text)));
}

TSharedPtr<SNotificationItem> FModioEditor::ShowToastNotification(const FText& Notification)
{
	// TODO: Might need to sanitize the strings for UGC terminology here as well prior to firing it off
	FNotificationInfo Info(Notification);
	Info.ExpireDuration = 3.0f;
	Info.FadeOutDuration = 0.25f;
	Info.bUseSuccessFailIcons = true;

	return ShowToastNotification(Info, SNotificationItem::CS_Success);
}

TSharedPtr<SNotificationItem> FModioEditor::ShowToastNotification(const FNotificationInfo& NotificationInfo, SNotificationItem::ECompletionState CompletionState)
{
	TSharedPtr<SNotificationItem> NotificationItem = FSlateNotificationManager::Get().AddNotification(NotificationInfo);
	if (NotificationItem.IsValid())
	{
		NotificationItem->SetCompletionState(CompletionState);
	}

	return NotificationItem;
}

void FModioEditor::ModSelectionChanged(TSharedPtr<FModioModInfo> ModInfo)
{
	if (ModInfo.IsValid())
	{
		UgcContext.SelectUgc(*ModInfo);
	}
}

void FModioEditor::GetGameInfo(FOnGetGameInfoDelegateFast OnComplete)
{
	if (ModioGameInfo.IsSet())
	{
		OnComplete.ExecuteIfBound(FModioErrorCode(), ModioGameInfo);
		return;
	}

	ModioSubsystem->GetGameInfoAsync(
		UModioSDKLibrary::GetProjectGameId(),
		FOnGetGameInfoDelegateFast::CreateLambda(
			[this, OnComplete](FModioErrorCode ErrorCode, TOptional<FModioGameInfo> GameInfo) {
				if (!ErrorCode && GameInfo.IsSet())
				{
					ModioGameInfo = GameInfo;
				}
				OnComplete.ExecuteIfBound(ErrorCode, GameInfo);
			}));
}

void FModioEditor::AddOutputLogHyperlink(FNotificationInfo& NotificationInfo)
{
	NotificationInfo.Hyperlink =
		FSimpleDelegate::CreateLambda([]() { FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("OutputLog"))); });
	NotificationInfo.HyperlinkText = LOCTEXT("ShowOutputLog", "Show Output Log");
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FModioEditor, ModioEditor)

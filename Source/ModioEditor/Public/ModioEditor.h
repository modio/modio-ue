/*
 *  Copyright (C) 2025-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once
#include "Templates/SharedPointer.h"
#include "Widgets/SWindow.h"
#include "ModioUgcContext.h"
#include "ModioSubsystem.h"
#include "Types/ModioGameInfo.h"

#include "Modules/ModuleManager.h"
#include "Styling/SlateBrush.h"
#include "Types/ModioCreateModFileParams.h"
#include "Types/ModioCreateSourceFileParams.h"
#include "Types/ModioPublishUgcFilesTypes.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SNotificationList.h"

class SProgressBar;
struct FModioGameInfo;
struct FModioErrorCode;
class UModioSubsystem;
struct FModioModManagementEvent;

DECLARE_LOG_CATEGORY_EXTERN(ModioEditor, All, All);

class MODIOEDITOR_API FModioEditor : public IModuleInterface
{
public:
	static FModioEditor& Get()
	{
		static FModioEditor INSTANCE;
		return INSTANCE;
	}
	virtual void StartupModule() override;

	virtual void ShutdownModule() override;

	void LoadModioSubsystem();
	void OnInitCallback(FModioErrorCode ErrorCode);

	void EnableModManagement();
	void OnModManagementCallback(FModioModManagementEvent Event);

	bool Tick(float DeltaTime);

	static void DisplayGettingStarted_PostMainFrame(TSharedPtr<SWindow>, bool);

	static void DisplayGettingStarted();

private:
	void RegisterMenus();
	TSharedRef<class SWidget> PopulateDropdownMenu(TSharedPtr<class FUICommandList> Commands);
	/** The toolbar button's tooltip, showing the logged in user and the Selected UGC */
	FText GetToolbarToolTip();
	FString ToNonPlural(const FString& String);

	TSharedPtr<class FUICommandList> UICommands;

	FTSTicker::FDelegateHandle TickHandle;

	inline static constexpr TCHAR UGC_TERMINOLOGY_TOKEN[] = TEXT("[UGC_NAME]");

	FModioUgcContext UgcContext;
	FSimpleMulticastDelegate LoggedInDelegate;


public:
	/** @brief Invoked when we change the currently active mod we're interacting with (through mod selection of the browser widget for now). */
	void ModSelectionChanged(TSharedPtr<FModioModInfo> ModInfo);

	/** @brief The Selected UGC and the other UGC context shared by the UGC tools. */
	FModioUgcContext& GetUgcContext()
	{
		return UgcContext;
	}

	const FModioUgcContext& GetUgcContext() const
	{
		return UgcContext;
	}

	/** @brief Broadcast when the user logs in to mod.io in the editor. */
	FSimpleMulticastDelegate& OnLoggedIn()
	{
		return LoggedInDelegate;
	}

	/** @brief Adds a "Show Output Log" link to a notification, so the details of an operation can be inspected. */
	static void AddOutputLogHyperlink(FNotificationInfo& NotificationInfo);

	/** @brief Tracking the mod that is currently being uploaded. */
	TOptional<FModioModInfo> UploadingModInfo;

	/** @brief Flags if the currently uploaded mod file is source or not to react accordingly when complete. */
	bool UploadingSourceFile = false;

	TSharedPtr<SNotificationItem> UploadToastNotification;

	/** @brief Stored property to a ModioSubsystem pointer loaded by ModioSubsystem.cpp */
	UModioSubsystem* ModioSubsystem = nullptr;

	/** @brief Stored property to a game information such as game name, description etc. */
	TOptional<FModioGameInfo> ModioGameInfo;

	/** @brief Invokes OnComplete with the game's details, retrieving them from mod.io into ModioGameInfo if needed. */
	void GetGameInfo(FOnGetGameInfoDelegateFast OnComplete);

	/** @brief Stored property to all PNG brushes in Resources directory. */
	TMap<FString, FSlateDynamicImageBrush*> TexturePool;

	/** @brief Stored property to loaded brushes from assets */
   TMap<TSoftObjectPtr<UObject>, FSlateBrush> TextureAssetPool;

	/** @brief Path to the root directory of resources. */
	FString ResourcesPath;

	/** @brief Loads and instantiates resources such as brushes and other values. */
	void LoadResources();

	/** @brief Unloads resources and other objects whenever a request for close window is called. */
	void UnloadResources();

	/**
	 * @brief Downloads an image, saves it to disk and adds a brush for it to the TexturePool, keyed by file name.
	 * @param URL The url of the image to download.
	 * @param Size The image size of the created brush.
	 * @param SaveAs The file path to save the image to.
	 * @param OnComplete Invoked with true if the image was downloaded and its brush is available in the TexturePool.
	 */
	void DownloadImage(const FString& URL, FVector2D Size, const FString& SaveAs, TFunction<void(bool)> OnComplete);

	/** @brief Create and display a toast notification. */
	TSharedPtr<SNotificationItem> ShowToastNotification(const FText& Notification);
	TSharedPtr<SNotificationItem> ShowToastNotification(const FNotificationInfo& NotificationInfo, SNotificationItem::ECompletionState CompletionState = SNotificationItem::CS_None);

	/**
	 * @brief Localizes a specified string.
	 * @param Key A key for the localization text.
	 * @param Text The actual string to localize.
	 * @returns Returns a localized FText.
	 */
	FText Localize(const FString& Key, const FString& Text);

	/**
	 * @brief Searches a string for our terminology token and replaces it with the appropriate value.
	 * @param StringToSanitize The string to sanitize.
	 * @param TerminologyToken The terminology token to search for.
	 * @returns Returns the sanitized string.
	 */
	FString SanitizeStringForUgcTerminology(FString StringToSanitize,
											const FString& TerminologyToken = UGC_TERMINOLOGY_TOKEN);

	/**
	 * @brief Uploads the files in a root directory as a new release of a UGC's files, showing the upload's progress in
	 * a notification with a link to the Output Log. The files are zipped for you. Only one upload can be in progress at
	 * a time.
	 * @param ModInfo The UGC to upload files for, which must have a profile on mod.io.
	 * @param Params The files' details. bSetAsActiveRelease true publishes them as the UGC's current release, false
	 * keeps them as a draft.
	 * @param bMakePublic Whether to make the UGC public once its files are uploaded, if it's hidden. Failing to do so
	 * is reported in the notification and the Output Log, but the upload still succeeds.
	 * @param Callback Invoked once when the upload succeeds, fails or is cancelled.
	 */
	void SubmitUgcFilesAsync(const FModioModInfo& ModInfo, const FModioCreateModFileParams& Params, bool bMakePublic,
							 FOnModioUgcFilesSubmitted Callback);

	/**
	 * @brief Uploads the files in a root directory as a UGC's source files for cloud cooking, showing the upload's
	 * progress in a notification with a link to the Output Log. Only one upload can be in progress at a time.
	 * @param ModInfo The UGC to upload source files for, which must have a profile on mod.io.
	 * @param Params The source files' details.
	 * @param Callback Invoked once when the upload succeeds, fails or is cancelled.
	 */
	void SubmitSourceFilesAsync(const FModioModInfo& ModInfo, const FModioCreateSourceFileParams& Params,
								FOnModioUgcFilesSubmitted Callback);

	/** @brief Whether UGC files or source files are being uploaded, in which case another upload can't start. */
	bool IsUploadInProgress() const
	{
		return UploadingModInfo.IsSet();
	}

	/** @brief Cancels the upload in progress, if any. */
	void CancelModFileUpload();

	/**
	 * @brief Registers to mod management events, and displays a toast notification when a file is being published to a
	 * mod profile. Set UploadingModInfo and UploadingSourceFile first.
	 * @return False if mod management couldn't be enabled to track the upload, in which case tracking has ended with a
	 * failure.
	 */
	bool BeginModFileUploadTracking();

	/** @brief Updates details on the mod file upload toast notification per frame based on the progress. */
	void UpdateModFileUploadTracking();

	/** @brief Disables mod management, and expires mod file upload toast notification with appropriate result */
	void EndModFileUploadTracking(const FModioModManagementEvent& Event, bool bCancelled = false);

private:
	void CompleteUploadToast(const TSharedPtr<SNotificationItem>& Toast, bool bSucceeded, const FText& Text,
							 const FText& SubText = FText::GetEmpty());

	/**
	 * Completes a successful upload with the UGC's details from mod.io, e.g. with its new release, and refreshes the
	 * Selected UGC with them. If they can't be retrieved, completes with FallbackModInfo instead.
	 */
	void CompleteUploadWithLatestDetails(const FModioModInfo& FallbackModInfo, const FOnModioUgcFilesSubmitted& Callback);

	/** Whether the upload in progress enabled mod management, so must disable it when it ends. */
	bool bUploadOwnsModManagement = false;

	/**
	 * Valid while an upload is tracked. Its mod management delegate is bound to this, because events are queued to the
	 * game thread: an upload that has ended, e.g. a cancelled one, could otherwise deliver events during a retry.
	 */
	TSharedPtr<uint8> UploadTrackingToken;

	/** Whether the upload in progress is the UGC's new current release. */
	bool bUploadingActiveRelease = false;

	/** Whether to make the UGC public once the upload in progress succeeds, if it's hidden. */
	bool bMakeUploadPublic = false;

	FOnModioUgcFilesSubmitted UploadCallback;
};
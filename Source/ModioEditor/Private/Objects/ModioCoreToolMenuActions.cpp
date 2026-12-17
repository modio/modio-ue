/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Objects/ModioCoreToolMenuActions.h"

#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Framework/Notifications/NotificationManager.h"
#include "ModioEditor.h"
#include "ModioSubsystem.h"
#include "Modules/ModuleManager.h"
#include "Types/ModioToolMenuEntry.h"
#include "Widgets/ModioEditorBrowseModFileCookInfoWidget.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SModioEditorPublishUgcFilesWidget.h"
#include "Widgets/SModioEditorSelectUgcWidget.h"
#include "Widgets/SModioEditorUgcProfileWidget.h"
#include "Widgets/SModioEditorUserAuthWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "WindowManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioCoreToolMenuActions)

#define LOCTEXT_NAMESPACE "ModioCoreToolMenuActions"

namespace
{
	TSharedRef<SWidget> CreateFooterText(const FText& Text)
	{
		return SNew(STextBlock).Text(Text).Margin(FMargin(10.0f, 0.0f, 10.0f, 0.0f)).WrapTextAt(300.0f);
	}

	const FName SelectUgcDialogId(TEXT("ModioEditorSelectUgcDialog"));
	const FName CreateUgcProfileDialogId(TEXT("ModioEditorCreateUgcProfileDialog"));
	const FName EditUgcProfileDialogId(TEXT("ModioEditorEditUgcProfileDialog"));
	const FName PublishUgcFilesDialogId(TEXT("ModioEditorPublishUgcFilesDialog"));
	const FName PublishSourceFilesDialogId(TEXT("ModioEditorPublishSourceFilesDialog"));
	const FName CloudCookingResultsDialogId(TEXT("ModioEditorCloudCookingResultsDialog"));
	const FVector2D SelectUgcDialogSize(760.f, 680.f);
	const FVector2D UgcProfileDialogSize(680.f, 780.f);
	const FVector2D PublishUgcFilesDialogSize(760.f, 780.f);
	const FVector2D PublishSourceFilesDialogSize(760.f, 780.f);
	const FVector2D CloudCookingResultsDialogSize(1000.f, 680.f);

	/**
	 * One request to show a UGC dialog, from the log in prompt until the dialog closes. Owned by whatever is pending, so
	 * if every owner goes away without finishing it (e.g. the log in dialog was closed), it finishes with no result.
	 */
	template<typename ResultType, typename ListenerType>
	struct TUgcDialogRequest
	{
		TArray<ListenerType> Listeners;
		bool bSubmitting = false;
		bool bFinished = false;

		~TUgcDialogRequest()
		{
			// Listeners may rely on systems that are already shut down if the editor is closing
			if (!bFinished && !IsEngineExitRequested())
			{
				UE_LOG(ModioEditor, Display, TEXT("A UGC dialog closed without completing"));
				Finish(TOptional<ResultType>());
			}
		}

		void Finish(const TOptional<ResultType>& Result)
		{
			if (bFinished)
			{
				return;
			}
			bFinished = true;

			const TArray<ListenerType> ToNotify = MoveTemp(Listeners);
			for (const ListenerType& Listener : ToNotify)
			{
				Listener.ExecuteIfBound(Result);
			}
		}
	};

	// The dialog is never superseded, so OpenSelectUgcDialog() adapts its FOnModioSelectUgcComplete to this
	using FSelectUgcDialogListener = TDelegate<void(const TOptional<FModioEditorSelectedUgc>&)>;
	using FSelectUgcRequest = TUgcDialogRequest<FModioEditorSelectedUgc, FSelectUgcDialogListener>;
	using FUgcProfileRequest = TUgcDialogRequest<FModioModInfo, FOnModioUgcProfileDialogClosed>;
	using FPublishUgcFilesRequest = TUgcDialogRequest<FModioPublishUgcFilesResult, FOnModioPublishUgcFilesDialogClosed>;
	using FPublishSourceFilesRequest =
		TUgcDialogRequest<FModioPublishSourceFilesResult, FOnModioPublishSourceFilesDialogClosed>;
	// The results dialog only displays the Selected UGC's cooks, so finishes without a result when it closes
	using FCloudCookingResultsDialogListener = TDelegate<void(const TOptional<FModioModInfo>&)>;
	using FCloudCookingResultsRequest = TUgcDialogRequest<FModioModInfo, FCloudCookingResultsDialogListener>;

	/** @returns A new request for the dialog, or null if one is in progress, in which case OnClosed has joined it. */
	template<typename RequestType, typename ListenerType>
	TSharedPtr<RequestType> BeginDialogRequest(const FName& DialogId, ListenerType OnClosed)
	{
		static TMap<FName, TWeakPtr<RequestType>> ActiveRequests;
		TSharedPtr<RequestType> Active = ActiveRequests.FindRef(DialogId).Pin();
		if (Active.IsValid() && !Active->bFinished)
		{
			Active->Listeners.Add(MoveTemp(OnClosed));
			if (WindowManager::Get().IsWindowOpen(DialogId))
			{
				WindowManager::Get().BringWindowToFront(DialogId, true);
			}
			return nullptr;
		}

		TSharedRef<RequestType> Request = MakeShared<RequestType>();
		Request->Listeners.Add(MoveTemp(OnClosed));
		ActiveRequests.Add(DialogId, Request);
		return Request;
	}

	/** Runs OnReady once the user has logged in and the game's details, such as its tags, are available. */
	template<typename RequestType>
	void WhenDialogReady(TSharedRef<RequestType> Request, TFunction<void(FModioEditor&)> OnReady)
	{
		UModioLogInToolMenuAction::OpenLogInDialog(
			FOnErrorOnlyDelegateFast::CreateLambda([Request, OnReady](FModioErrorCode ErrorCode) {
				FModioEditor& EditorContext = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
				if (ErrorCode)
				{
					UE_LOG(ModioEditor, Warning, TEXT("Could not log in to mod.io: %s"), *ErrorCode.GetErrorMessage());
					Request->Finish({});
					return;
				}

				EditorContext.GetGameInfo(FOnGetGameInfoDelegateFast::CreateLambda(
					[Request, OnReady](FModioErrorCode GameInfoErrorCode, TOptional<FModioGameInfo> GameInfo) {
						FModioEditor& Context = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
						if (GameInfoErrorCode || !GameInfo.IsSet())
						{
							UE_LOG(ModioEditor, Error, TEXT("Could not retrieve the game's details from mod.io: %s"),
								   *GameInfoErrorCode.GetErrorMessage());
							FNotificationInfo Info(
								LOCTEXT("GameInfoFailure", "Could not retrieve the game's details from mod.io."));
							FModioEditor::AddOutputLogHyperlink(Info);
							Context.ShowToastNotification(Info, SNotificationItem::CS_Fail);
							Request->Finish({});
							return;
						}
						OnReady(Context);
					}));
			}));
	}

	/** Opens a dialog window, finishing Request with no result if it closes while nothing is being submitted. */
	template<typename RequestType>
	void OpenDialogWindow(TSharedRef<RequestType> Request, FModioEditor& EditorContext, const FName& DialogId,
						  const FText& Title, TSharedRef<SWidget> Content, const FVector2D& Size,
						  bool bShowSelectedUgc = false)
	{
		TSharedPtr<SWindow> Window =
			WindowManager::Get().OpenDialogWindow(&EditorContext, Content, Title, DialogId, Size, bShowSelectedUgc);
		if (!Window.IsValid())
		{
			Request->Finish({});
			return;
		}

		Window->GetOnWindowClosedEvent().AddLambda([Request](const TSharedRef<SWindow>&) {
			if (!Request->bSubmitting)
			{
				Request->Finish({});
			}
		});
	}

	/**
	 * Closes a dialog's window and finishes its request with Result. The window is closed first so a listener that
	 * reopens the dialog gets a new window, and while submitting so closing it doesn't finish the request with no result.
	 */
	template<typename RequestType, typename ResultType>
	void CompleteDialogRequest(TSharedRef<RequestType> Request, const FName& DialogId, const ResultType& Result)
	{
		Request->bSubmitting = true;
		WindowManager::Get().CloseWindow(DialogId);
		Request->bSubmitting = false;
		Request->Finish(Result);
	}

	using FLogInListeners = TArray<FOnErrorOnlyDelegateFast>;
	TWeakPtr<FLogInListeners> ActiveLogInListeners;

	/**
	 * Invokes OnReady with the Selected UGC's latest details from mod.io, as its profile may have changed elsewhere, e.g.
	 * on the website, or with its cached details if the latest can't be retrieved.
	 * @return False if the Selected UGC doesn't have a profile on mod.io, in which case OnReady isn't invoked.
	 */
	bool WithLatestSelectedUgcProfile(FModioEditor& EditorContext,
									  TFunction<void(FModioEditor&, const FModioModInfo&)> OnReady)
	{
		const FModioModInfo* SelectedProfile = EditorContext.GetUgcContext().GetSelectedUgcProfile();
		if (!SelectedProfile)
		{
			return false;
		}

		const FModioModInfo CachedProfile = *SelectedProfile;
		EditorContext.ModioSubsystem->GetModInfoAsync(
			CachedProfile.ModId,
			FOnGetModInfoDelegateFast::CreateLambda(
				[OnReady, CachedProfile](FModioErrorCode ErrorCode, TOptional<FModioModInfo> LatestInfo) {
					FModioEditor& Context = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
					if (ErrorCode || !LatestInfo.IsSet())
					{
						UE_LOG(ModioEditor, Warning,
							   TEXT("Could not retrieve the latest details of UGC %s, using its cached details: %s"),
							   *CachedProfile.ModId.ToString(), *ErrorCode.GetErrorMessage());
						OnReady(Context, CachedProfile);
						return;
					}

					Context.GetUgcContext().RefreshSelectedUgcProfile(LatestInfo.GetValue());
					OnReady(Context, LatestInfo.GetValue());
				}));
		return true;
	}

	void OpenUgcProfileDialogWindow(TSharedRef<FUgcProfileRequest> Request, FModioEditor& EditorContext,
									const FName& DialogId, const FText& Title, EModioUgcProfileFormMode Mode,
									const TOptional<FModioModInfo>& ModInfo,
									const FModioCreateUgcProfileOptions& Options)
	{
		TSharedRef<SModioEditorUgcProfileWidget> Form =
			SNew(SModioEditorUgcProfileWidget)
				.EditorContext(&EditorContext)
				.Mode(Mode)
				.ModInfo(ModInfo)
				.CreateOptions(Options)
				.OnSubmitStarted_Lambda([Request]() { Request->bSubmitting = true; })
				.OnSubmitted_Lambda([Request, DialogId](const FModioModInfo& SubmittedInfo) {
					CompleteDialogRequest(Request, DialogId, SubmittedInfo);
				})
				.OnSubmitFailed_Lambda([Request, DialogId](const FModioErrorCode&) {
					Request->bSubmitting = false;
					// The dialog stays open to try again, unless it was closed meanwhile
					if (!WindowManager::Get().IsWindowOpen(DialogId))
					{
						Request->Finish({});
					}
				});

		OpenDialogWindow(Request, EditorContext, DialogId, Title, Form, UgcProfileDialogSize);
	}

	/** Selects recent UGC, notifying the user if it can't be selected. */
	void SelectRecentUgcFromMenu(const FModioEditorRecentUgc& Recent)
	{
		FModioEditor& EditorContext = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");

		auto OnComplete = [Recent](const TOptional<FModioEditorSelectedUgc>& Selected, bool bSuperseded) {
			// Superseded by another selection rather than failing
			if (Selected.IsSet() || bSuperseded)
			{
				return;
			}

			FModioEditor& Context = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
			FNotificationInfo Info(FText::Format(Context.Localize("SelectRecentUgcFailure", "Could not select {0}."),
												 FText::FromString(Recent.Name)));
			if (Recent.IsLocal())
			{
				Info.SubText = Context.Localize(
					"SelectRecentLocalUgcFailure",
					"Its directory no longer contains a plugin, so it was removed from recent [UGC_NAME].");
			}
			FModioEditor::AddOutputLogHyperlink(Info);
			Context.ShowToastNotification(Info, SNotificationItem::CS_Fail);
		};

		EditorContext.GetUgcContext().SelectRecentUgc(Recent, FOnModioSelectUgcComplete::CreateLambda(OnComplete));
	}

	void OpenPublishUgcFilesDialogWindow(TSharedRef<FPublishUgcFilesRequest> Request, FModioEditor& EditorContext,
										 const FModioModInfo& ModInfo, const FModioPublishUgcFilesOptions& Options,
										 TOptional<bool> bIsGameTeamMember)
	{
		TSharedRef<SModioEditorPublishUgcFilesWidget> Form =
			SNew(SModioEditorPublishUgcFilesWidget)
				.EditorContext(&EditorContext)
				.ModInfo(ModInfo)
				.Options(Options)
				.IsGameTeamMember(bIsGameTeamMember)
				.OnSubmitStarted_Lambda([Request]() { Request->bSubmitting = true; })
				.OnSubmitted_Lambda([Request](const FModioPublishUgcFilesResult& Result) {
					CompleteDialogRequest(Request, PublishUgcFilesDialogId, Result);
				})
				.OnSubmitFailed_Lambda([Request](const FModioErrorCode&) {
					Request->bSubmitting = false;
					// The dialog stays open to try again, unless it was closed meanwhile
					if (!WindowManager::Get().IsWindowOpen(PublishUgcFilesDialogId))
					{
						Request->Finish({});
					}
				});

		// Shows the game, the Selected UGC and its root directory above the form
		OpenDialogWindow(Request, EditorContext, PublishUgcFilesDialogId,
						 EditorContext.Localize("PublishUgcFilesDialogTitle", "Publish [UGC_NAME] Files"), Form,
						 PublishUgcFilesDialogSize, /*bShowSelectedUgc*/ true);
	}

	/** Opens the Publish UGC Files dialog for the Selected UGC, with its latest details, e.g. whether it's hidden. */
	void OpenPublishUgcFilesForSelectedUgc(TSharedRef<FPublishUgcFilesRequest> Request, FModioEditor& EditorContext,
										   const FModioPublishUgcFilesOptions& Options)
	{
		const bool bHasProfile = WithLatestSelectedUgcProfile(
			EditorContext, [Request, Options](FModioEditor& Context, const FModioModInfo& Profile) {
				// Only the game's team can upload to locked platforms. mod.io lists the games whose team the user is on,
				// which is the same membership it checks before accepting uploads to them
				const FModioGameID GameId =
					Context.ModioGameInfo.IsSet() ? Context.ModioGameInfo->GameID : FModioGameID();
				Context.ModioSubsystem->ListUserGamesAsync(
					FModioFilterParams().IndexedResults(0, 100),
					FOnListUserGamesDelegateFast::CreateLambda([Request, Options, Profile,
																GameId](FModioErrorCode GamesError,
																		TOptional<FModioGameInfoList> UserGames) {
						FModioEditor& Ctx = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
						TOptional<bool> bIsGameTeamMember;
						if (GamesError || !UserGames.IsSet())
						{
							UE_LOG(ModioEditor, Warning,
								   TEXT("Could not determine whether you're on the game's team, so locked platforms "
										"are offered: %s"),
								   *GamesError.GetErrorMessage());
						}
						else
						{
							const bool bFoundGame = UserGames->GetRawList().ContainsByPredicate(
								[GameId](const FModioGameInfo& Game) { return Game.GameID == GameId; });
							// If the game isn't on an incomplete page, membership stays unknown and mod.io validates the
							// upload
							if (bFoundGame || UserGames->GetResultCount() >= UserGames->GetTotalResultCount())
							{
								bIsGameTeamMember = bFoundGame;
							}
							if (bIsGameTeamMember.IsSet() && !bIsGameTeamMember.GetValue())
							{
								UE_LOG(ModioEditor, Display,
									   TEXT("You're not on the game's team, so its locked platforms aren't offered"));
							}
						}
						OpenPublishUgcFilesDialogWindow(Request, Ctx, Profile, Options, bIsGameTeamMember);
					}));
			});

		if (!bHasProfile)
		{
			UE_LOG(ModioEditor, Warning,
				   TEXT("Cannot open the Publish UGC Files dialog: the Selected UGC doesn't have a profile on mod.io"));
			Request->Finish({});
		}
	}

	/** Opens the Upload Source Files dialog for the Selected UGC, with its latest details. */
	void OpenPublishSourceFilesForSelectedUgc(TSharedRef<FPublishSourceFilesRequest> Request, FModioEditor& EditorContext)
	{
		const bool bHasProfile =
			WithLatestSelectedUgcProfile(EditorContext, [Request](FModioEditor& Context, const FModioModInfo& Profile) {
				TSharedRef<SModioEditorPublishUgcFilesWidget> Form =
					SNew(SModioEditorPublishUgcFilesWidget)
						.EditorContext(&Context)
						.Mode(EModioPublishUgcFilesMode::SourceFiles)
						.ModInfo(Profile)
						.OnSubmitStarted_Lambda([Request]() { Request->bSubmitting = true; })
						.OnSubmitted_Lambda([Request](const FModioPublishUgcFilesResult& Result) {
							FModioPublishSourceFilesResult SourceResult;
							SourceResult.ModInfo = Result.ModInfo;
							CompleteDialogRequest(Request, PublishSourceFilesDialogId, SourceResult);
						})
						.OnSubmitFailed_Lambda([Request](const FModioErrorCode&) {
							Request->bSubmitting = false;
							// The dialog stays open to try again, unless it was closed meanwhile
							if (!WindowManager::Get().IsWindowOpen(PublishSourceFilesDialogId))
							{
								Request->Finish({});
							}
						});

				// Shows the game, the Selected UGC and its root directory above the form
				OpenDialogWindow(Request, Context, PublishSourceFilesDialogId,
								 Context.Localize("PublishSourceFilesDialogTitle", "Upload [UGC_NAME] Source Files"),
								 Form, PublishSourceFilesDialogSize, /*bShowSelectedUgc*/ true);
			});

		if (!bHasProfile)
		{
			UE_LOG(ModioEditor, Warning,
				   TEXT("Cannot open the Upload Source Files dialog: the Selected UGC doesn't have a profile on mod.io"));
			Request->Finish({});
		}
	}

	/** Opens the Cloud Cooking Results dialog for the Selected UGC, with its latest details. */
	void OpenCloudCookingResultsForSelectedUgc(TSharedRef<FCloudCookingResultsRequest> Request,
											   FModioEditor& EditorContext)
	{
		const bool bHasProfile =
			WithLatestSelectedUgcProfile(EditorContext, [Request](FModioEditor& Context, const FModioModInfo& Profile) {
				OpenDialogWindow(Request, Context, CloudCookingResultsDialogId,
								 Context.Localize("CloudCookingResultsDialogTitle", "Cloud Cooking Results"),
								 SNew(SModioEditorBrowseModFileCookWidget).EditorContext(&Context).ModInfo(Profile),
								 CloudCookingResultsDialogSize, /*bShowSelectedUgc*/ true);
			});

		if (!bHasProfile)
		{
			UE_LOG(ModioEditor, Warning,
				   TEXT("Cannot open the Cloud Cooking Results dialog: the Selected UGC doesn't have a profile on "
						"mod.io"));
			Request->Finish({});
		}
	}
} // namespace

bool UModioLogInToolMenuAction::CanExecute(FModioEditor* EditorContext) const
{
	return !IsUserLoggedIn(EditorContext);
}

void UModioLogInToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	OpenLogInDialog();
}

void UModioLogInToolMenuAction::OpenLogInDialog(FOnErrorOnlyDelegateFast OnLoggedIn)
{
	FModioEditor& EditorContext = FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
	if (EditorContext.ModioSubsystem == nullptr)
	{
		UE_LOG(ModioEditor, Warning, TEXT("Cannot open the mod.io log in dialog: ModioSubsystem is null"));
		return;
	}

	if (EditorContext.ModioSubsystem->QueryUserProfile().IsSet())
	{
		OnLoggedIn.ExecuteIfBound(FModioErrorCode());
		return;
	}

	static const FName LogInDialogId(TEXT("ModioEditorLogInDialog"));

	// Join the dialog if it's already open, including when it was opened from the menu with nothing waiting for it
	if (const TSharedPtr<FLogInListeners> OpenListeners = ActiveLogInListeners.Pin();
		OpenListeners.IsValid() && WindowManager::Get().IsWindowOpen(LogInDialogId))
	{
		if (OnLoggedIn.IsBound())
		{
			OpenListeners->Add(MoveTemp(OnLoggedIn));
		}
		WindowManager::Get().BringWindowToFront(LogInDialogId, true);
		return;
	}

	const TSharedRef<FLogInListeners> Listeners = MakeShared<FLogInListeners>();
	if (OnLoggedIn.IsBound())
	{
		Listeners->Add(MoveTemp(OnLoggedIn));
	}
	ActiveLogInListeners = Listeners;

	WindowManager::Get().OpenDialogWindow(
		&EditorContext,
		SNew(SModioEditorUserAuthWidget)
			.EditorContext(&EditorContext)
			.OnAuthenticationComplete_Lambda([Listeners](FModioErrorCode ErrorCode) {
				const FLogInListeners ToNotify = MoveTemp(*Listeners);
				WindowManager::Get().CloseWindow(LogInDialogId);
				if (!ErrorCode)
				{
					FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor").OnLoggedIn().Broadcast();
				}
				for (const FOnErrorOnlyDelegateFast& Listener : ToNotify)
				{
					Listener.ExecuteIfBound(ErrorCode);
				}
			}),
		LOCTEXT("LogInDialogTitle", "Log In"), LogInDialogId);
}

void UModioLogOutToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	EditorContext->ModioSubsystem->ClearUserDataAsync(
		FOnErrorOnlyDelegateFast::CreateLambda([EditorContext](const FModioErrorCode& ErrorCode) {
			SNotificationItem::ECompletionState NotificationState = SNotificationItem::ECompletionState::CS_Success;
			FNotificationInfo Info(LOCTEXT("LogOutSuccess", "Successfully logged out from mod.io."));
			if (ErrorCode)
			{
				Info.Text = LOCTEXT("LogOutFailure", "Failed to log out from mod.io.");
				Info.SubText = FText::Format(LOCTEXT("LogOutFailureError", "Error: {0}"),
											 FText::FromString(ErrorCode.GetErrorMessage()));
				NotificationState = SNotificationItem::ECompletionState::CS_Fail;
				UE_LOG(ModioEditor, Warning, TEXT("Failed to log out from mod.io: %s"), *ErrorCode.GetErrorMessage());
			}
			else
			{
				UE_LOG(ModioEditor, Display, TEXT("Successfully logged out from mod.io"));
			}
			FModioEditor::AddOutputLogHyperlink(Info);
			EditorContext->ShowToastNotification(Info, NotificationState);
		}));
}

TSharedPtr<SWidget> UModioAccountToolMenuFooter::CreateWidget(FModioEditor* EditorContext,
															  const FModioToolMenuSection& Section) const
{
	const TOptional<FModioUser> CurrentUser =
		EditorContext->ModioSubsystem ? EditorContext->ModioSubsystem->QueryUserProfile() : TOptional<FModioUser>();
	if (CurrentUser.IsSet())
	{
		return CreateFooterText(
			FText::Format(LOCTEXT("LoggedInAs", "Logged in as: {0}"), FText::FromString(CurrentUser->Username)));
	}

	// Pointing at "Log In above" only makes sense if the developer hasn't removed or disabled that entry
	const bool bOffersLogIn = Section.Entries.ContainsByPredicate([EditorContext](const FModioToolMenuEntry& Entry) {
		return Entry.Action && Entry.Action->IsChildOf<UModioLogInToolMenuAction>() && Entry.IsVisible(EditorContext);
	});
	if (!bOffersLogIn)
	{
		return nullptr;
	}

	return CreateFooterText(FText::FromString(EditorContext->SanitizeStringForUgcTerminology(
		LOCTEXT("LogInPrompt", "Log in above to begin creating [UGC_NAME].").ToString())));
}

void UModioSelectUgcToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	OpenSelectUgcDialog();
}

void UModioSelectUgcToolMenuAction::OpenSelectUgcDialog(FOnModioSelectUgcComplete OnClosed)
{
	TSharedPtr<FSelectUgcRequest> Request = BeginDialogRequest<FSelectUgcRequest>(
		SelectUgcDialogId,
		FSelectUgcDialogListener::CreateLambda([OnClosed](const TOptional<FModioEditorSelectedUgc>& Selected) {
			OnClosed.ExecuteIfBound(Selected, false);
		}));
	if (!Request.IsValid())
	{
		return;
	}

	WhenDialogReady(Request.ToSharedRef(), [Request](FModioEditor& EditorContext) {
		TSharedRef<SModioEditorSelectUgcWidget> Form =
			SNew(SModioEditorSelectUgcWidget)
				.EditorContext(&EditorContext)
				.OnUgcSelected_Lambda([Request](const FModioEditorSelectedUgc& Selected) {
					CompleteDialogRequest(Request.ToSharedRef(), SelectUgcDialogId, Selected);
				});

		OpenDialogWindow(Request.ToSharedRef(), EditorContext, SelectUgcDialogId,
						 EditorContext.Localize("SelectUgcDialogTitle", "Select [UGC_NAME]"), Form, SelectUgcDialogSize);
	});
}

bool UModioRecentUgcToolMenuAction::HasSubMenu(FModioEditor* EditorContext) const
{
	return true;
}

void UModioRecentUgcToolMenuAction::FillSubMenu(FModioEditor* EditorContext, FMenuBuilder& MenuBuilder) const
{
	const TArray<FModioEditorRecentUgc> RecentUgc = EditorContext->GetUgcContext().GetRecentUgc();
	const bool bLoggedIn = IsUserLoggedIn(EditorContext);
	const FCanExecuteAction CannotExecute = FCanExecuteAction::CreateLambda([]() { return false; });

	if (RecentUgc.Num() == 0)
	{
		MenuBuilder.AddMenuEntry(EditorContext->Localize("NoRecentUgc", "No recent [UGC_NAME]"), FText::GetEmpty(),
								 FSlateIcon(), FUIAction(FExecuteAction(), CannotExecute));
	}

	for (const FModioEditorRecentUgc& Recent : RecentUgc)
	{
		const FText Name = Recent.IsLocal() ? FText::Format(LOCTEXT("RecentLocalUgcName", "{0} (local)"),
															FText::FromString(Recent.Name))
											: FText::FromString(Recent.Name);
		const FText Directory = Recent.RootDirectory.IsEmpty()
									? LOCTEXT("RecentUgcNoRootDirectory", "No root directory")
									: FText::FromString(FModioUgcContext::GetDisplayDirectory(Recent.RootDirectory));
		const bool bCanSelect = Recent.IsLocal() || bLoggedIn;
		const FText ToolTip =
			bCanSelect ? Directory
					   : FText::Format(LOCTEXT("RecentUgcLogInToolTip", "{0}\nLog in to select it."), Directory);

		MenuBuilder.AddMenuEntry(
			Name, ToolTip, FSlateIcon(),
			FUIAction(FExecuteAction::CreateLambda([Recent]() { SelectRecentUgcFromMenu(Recent); }),
					  bCanSelect ? FCanExecuteAction() : CannotExecute));
	}

	MenuBuilder.AddSeparator();
	MenuBuilder.AddMenuEntry(
		EditorContext->Localize("ClearRecentUgc", "Clear Recent [UGC_NAME]"),
		EditorContext->Localize("ClearRecentUgcToolTip", "Clear the list of recently selected [UGC_NAME]"),
		FSlateIcon(), FUIAction(FExecuteAction::CreateLambda([]() {
									FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor")
										.GetUgcContext()
										.ClearRecentUgc();
								}),
								RecentUgc.Num() > 0 ? FCanExecuteAction() : CannotExecute));
}

TSharedPtr<SWidget> UModioSelectedUgcToolMenuFooter::CreateWidget(FModioEditor* EditorContext,
																	const FModioToolMenuSection& Section) const
{
	const TOptional<FModioEditorSelectedUgc>& Selected = EditorContext->GetUgcContext().GetSelectedUgc();
	if (!Selected.IsSet())
	{
		// Pointing at "Select or create above" only makes sense if the developer hasn't removed or disabled
		// those entries
		const bool bOffersSelection =
			Section.Entries.ContainsByPredicate([EditorContext](const FModioToolMenuEntry& Entry) {
				return Entry.Action &&
					   (Entry.Action->IsChildOf<UModioSelectUgcToolMenuAction>() ||
						Entry.Action->IsChildOf<UModioCreateUgcProfileToolMenuAction>()) &&
					   Entry.IsVisible(EditorContext);
			});
		return CreateFooterText(FText::FromString(EditorContext->SanitizeStringForUgcTerminology(
			bOffersSelection ? LOCTEXT("SelectUgcPrompt", "Select or create a [UGC_NAME] above to edit.").ToString()
							 : LOCTEXT("NoSelectedUgc", "No [UGC_NAME] selected.").ToString())));
	}

	const FText Name =
		Selected->Profile.IsSet()
			? FText::FromString(Selected->Name)
			: FText::Format(LOCTEXT("SelectedLocalUgcName", "{0} (local)"), FText::FromString(Selected->Name));
	TSharedRef<SWidget> Footer = CreateFooterText(FText::Format(
		FText::FromString(EditorContext->SanitizeStringForUgcTerminology(
			LOCTEXT("SelectedUgc", "Selected [UGC_NAME]: {0}").ToString())),
		Name));
	Footer->SetToolTipText(Selected->RootDirectory.IsEmpty()
							   ? LOCTEXT("SelectedUgcNoRootDirectory", "No root directory")
							   : FText::FromString(Selected->RootDirectory));
	return Footer;
}

void UModioCreateUgcProfileToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	// Selected local UGC is the likeliest to be added to mod.io next
	FModioCreateUgcProfileOptions Options;
	const TOptional<FModioEditorSelectedUgc>& Selected = EditorContext->GetUgcContext().GetSelectedUgc();
	if (Selected.IsSet() && !Selected->Profile.IsSet())
	{
		Options.RootDirectory = Selected->RootDirectory;
	}
	OpenCreateUgcProfileDialog(Options);
}

void UModioCreateUgcProfileToolMenuAction::OpenCreateUgcProfileDialog(const FModioCreateUgcProfileOptions& Options,
																	  FOnModioUgcProfileDialogClosed OnClosed)
{
	TSharedPtr<FUgcProfileRequest> Request =
		BeginDialogRequest<FUgcProfileRequest>(CreateUgcProfileDialogId, MoveTemp(OnClosed));
	if (!Request.IsValid())
	{
		return;
	}

	WhenDialogReady(Request.ToSharedRef(), [Request, Options](FModioEditor& EditorContext) {
		OpenUgcProfileDialogWindow(Request.ToSharedRef(), EditorContext, CreateUgcProfileDialogId,
								   EditorContext.Localize("NewUgcDialogTitle", "New [UGC_NAME]"),
								   EModioUgcProfileFormMode::Create, TOptional<FModioModInfo>(), Options);
	});
}

bool UModioEditUgcProfileToolMenuAction::CanExecute(FModioEditor* EditorContext) const
{
	return Super::CanExecute(EditorContext) && EditorContext->GetUgcContext().GetSelectedUgcProfile() != nullptr;
}

void UModioEditUgcProfileToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	OpenEditUgcProfileDialog();
}

void UModioEditUgcProfileToolMenuAction::OpenEditUgcProfileDialog(FOnModioUgcProfileDialogClosed OnClosed)
{
	TSharedPtr<FUgcProfileRequest> Request =
		BeginDialogRequest<FUgcProfileRequest>(EditUgcProfileDialogId, MoveTemp(OnClosed));
	if (!Request.IsValid())
	{
		return;
	}

	WhenDialogReady(Request.ToSharedRef(), [Request](FModioEditor& EditorContext) {
		const bool bHasProfile =
			WithLatestSelectedUgcProfile(EditorContext, [Request](FModioEditor& Context, const FModioModInfo& ModInfo) {
				OpenUgcProfileDialogWindow(Request.ToSharedRef(), Context, EditUgcProfileDialogId,
										   Context.Localize("EditUgcProfileDialogTitle", "Edit [UGC_NAME] Profile"),
										   EModioUgcProfileFormMode::Edit, ModInfo, FModioCreateUgcProfileOptions());
			});

		if (!bHasProfile)
		{
			UE_LOG(ModioEditor, Warning,
				   TEXT("Cannot open the Edit UGC Profile dialog: the Selected UGC doesn't have a profile on mod.io"));
			Request->Finish({});
		}
	});
}

void UModioPublishUgcFilesToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	OpenPublishUgcFilesDialog();
}

void UModioPublishUgcFilesToolMenuAction::OpenPublishUgcFilesDialog(const FModioPublishUgcFilesOptions& Options,
																	FOnModioPublishUgcFilesDialogClosed OnClosed)
{
	TSharedPtr<FPublishUgcFilesRequest> Request =
		BeginDialogRequest<FPublishUgcFilesRequest>(PublishUgcFilesDialogId, MoveTemp(OnClosed));
	if (!Request.IsValid())
	{
		return;
	}

	WhenDialogReady(Request.ToSharedRef(), [Request, Options](FModioEditor& EditorContext) {
		if (EditorContext.GetUgcContext().GetSelectedUgcProfile())
		{
			OpenPublishUgcFilesForSelectedUgc(Request.ToSharedRef(), EditorContext, Options);
			return;
		}

		// Files can only be published to UGC with a profile on mod.io, so it's selected first
		UModioSelectUgcToolMenuAction::OpenSelectUgcDialog(FOnModioSelectUgcComplete::CreateLambda(
			[Request, Options](const TOptional<FModioEditorSelectedUgc>& Selected, bool /*bSuperseded*/) {
				if (!Selected.IsSet() || !Selected->Profile.IsSet())
				{
					UE_LOG(ModioEditor, Display,
						   TEXT("Not publishing UGC files, as no UGC with a profile on mod.io was selected"));
					Request->Finish({});
					return;
				}
				OpenPublishUgcFilesForSelectedUgc(
					Request.ToSharedRef(), FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor"), Options);
			}));
	});
}

bool UModioCloudCookingToolMenuAction::IsVisible(FModioEditor* EditorContext) const
{
	return EditorContext->ModioGameInfo.IsSet() &&
		   EditorContext->ModioGameInfo->CloudCookingStatus != EModioGameCloudCookingStatus::Disabled;
}

bool UModioPublishSourceFilesToolMenuAction::CanExecute(FModioEditor* EditorContext) const
{
	// While cloud cooking is initializing or tearing down, publishing isn't allowed
	return Super::CanExecute(EditorContext) && EditorContext->ModioGameInfo.IsSet() &&
		   EditorContext->ModioGameInfo->CloudCookingStatus == EModioGameCloudCookingStatus::Enabled;
}

void UModioPublishSourceFilesToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	OpenPublishSourceFilesDialog();
}

void UModioPublishSourceFilesToolMenuAction::OpenPublishSourceFilesDialog(
	FOnModioPublishSourceFilesDialogClosed OnClosed)
{
	TSharedPtr<FPublishSourceFilesRequest> Request =
		BeginDialogRequest<FPublishSourceFilesRequest>(PublishSourceFilesDialogId, MoveTemp(OnClosed));
	if (!Request.IsValid())
	{
		return;
	}

	WhenDialogReady(Request.ToSharedRef(), [Request](FModioEditor& EditorContext) {
		if (EditorContext.GetUgcContext().GetSelectedUgcProfile())
		{
			OpenPublishSourceFilesForSelectedUgc(Request.ToSharedRef(), EditorContext);
			return;
		}

		// Source files can only be uploaded to UGC with a profile on mod.io, so it's selected first
		UModioSelectUgcToolMenuAction::OpenSelectUgcDialog(FOnModioSelectUgcComplete::CreateLambda(
			[Request](const TOptional<FModioEditorSelectedUgc>& Selected, bool /*bSuperseded*/) {
				if (!Selected.IsSet() || !Selected->Profile.IsSet())
				{
					UE_LOG(ModioEditor, Display,
						   TEXT("Not uploading UGC source files, as no UGC with a profile on mod.io was selected"));
					Request->Finish({});
					return;
				}
				OpenPublishSourceFilesForSelectedUgc(Request.ToSharedRef(),
													 FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor"));
			}));
	});
}

void UModioCloudCookingResultsToolMenuAction::Execute(FModioEditor* EditorContext) const
{
	OpenCloudCookingResultsDialog();
}

void UModioCloudCookingResultsToolMenuAction::OpenCloudCookingResultsDialog()
{
	TSharedPtr<FCloudCookingResultsRequest> Request = BeginDialogRequest<FCloudCookingResultsRequest>(
		CloudCookingResultsDialogId, FCloudCookingResultsDialogListener());
	if (!Request.IsValid())
	{
		return;
	}

	WhenDialogReady(Request.ToSharedRef(), [Request](FModioEditor& EditorContext) {
		if (EditorContext.GetUgcContext().GetSelectedUgcProfile())
		{
			OpenCloudCookingResultsForSelectedUgc(Request.ToSharedRef(), EditorContext);
			return;
		}

		// Cloud cooking results only exist for UGC with a profile on mod.io, so it's selected first
		UModioSelectUgcToolMenuAction::OpenSelectUgcDialog(FOnModioSelectUgcComplete::CreateLambda(
			[Request](const TOptional<FModioEditorSelectedUgc>& Selected, bool /*bSuperseded*/) {
				if (!Selected.IsSet() || !Selected->Profile.IsSet())
				{
					UE_LOG(ModioEditor, Display,
						   TEXT("Not showing cloud cooking results, as no UGC with a profile on mod.io was selected"));
					Request->Finish({});
					return;
				}
				OpenCloudCookingResultsForSelectedUgc(Request.ToSharedRef(),
													  FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor"));
			}));
	});
}

#undef LOCTEXT_NAMESPACE

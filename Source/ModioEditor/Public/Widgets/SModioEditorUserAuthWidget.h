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
#include "ModioEditor.h"

#include "ModioSubsystem.h"
#include "Templates/SharedPointer.h"
#include "Types/ModioErrorCode.h"
#include "Types/ModioGameInfo.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/SModioEditorWindowCompoundWidget.h"

/**
 *
 */
class MODIOEDITOR_API SModioEditorUserAuthWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SModioEditorUserAuthWidget) {}
	/** Optional; defaults to the loaded ModioEditor module. */
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	/** Invoked once the user has logged in. The widget doesn't close its own window, so the owner should here. */
	SLATE_EVENT(FOnErrorOnlyDelegateFast, OnAuthenticationComplete)
	SLATE_END_ARGS()

	FModioEditor* EditorContext;

	/** @brief Stored property to a ModioSubsystem pointer loaded by ModioSubsystem.cpp */
	UModioSubsystem* ModioSubsystem;

	TSharedPtr<SNotificationItem> ToastNotification;

	/** @brief Stored property to a vertical box container that will show other widgets, stored for easy clearing. */
	TSharedPtr<SVerticalBox> RootWidget;

	/** @brief Stored property to the email text box. */
	TSharedPtr<SEditableTextBox> ModioEmailEditableTextBox;

	/** @brief Stored property to the authentication code text box. */
	TSharedPtr<SEditableTextBox> ModioAuthenticationCodeEditableTextBox;

	/** @brief Final result of the authentication attempt. */
	FModioErrorCode AuthenticationResult;

	/** @brief Invoked once the user has logged in. Failures are reported to the user and they stay in the widget to
	 * retry, so this is not invoked for them. */
	FOnErrorOnlyDelegateFast OnAuthenticationComplete;

	void Construct(const FArguments& InArgs);

	virtual ~SModioEditorUserAuthWidget() override;

	/** @brief Unloads resources and other objects whenever a request for close window is called. */
	void UnloadResources();

	/** @brief Removes widgets from the window client. */
	void ClearAllWidgets();

	/** @brief Shows the 'circular throbber' widget over the current step until the next step is drawn. */
	void DrawThrobberWidget();

	EVisibility GetStepVisibility() const;
	EVisibility GetThrobberVisibility() const;

	/** @brief Draws the login with email widget, requesting the user enter their email for authentication. */
	void DrawLoginWidget();
	FReply OnLoginButtonClicked();
	FReply OnAlreadyHaveCodeClicked();
	FReply OnResendButtonClicked();

	/** @brief Pressing Enter in the email box sends the code, same as the Send Code button. */
	void OnEmailTextCommitted(const FText& InText, ETextCommit::Type CommitType);
	/** @brief Requests an authentication code be sent to the given email, remembering it so the code can be resent. */
	void RequestEmailAuthCode(const FString& Email);

	/**
	 * @brief Determines if an authentication code is sent successfully.
	 * @param ErrorCode An error code with a value of 0 if an authentication code is sent.
	 */
	void OnRequestEmailAuthCodeCompleted(FModioErrorCode ErrorCode);

	/** @brief Draws the 'authentication widget' on the window client. */
	void DrawAuthenticateWidget();
	FReply OnAuthenticateButtonClicked();

	/** @brief Returns to the email step, pre-filled with the last email, e.g. to correct a mistyped address. */
	void OnChangeEmailClicked();

	void OnAuthCodeTextChanged(const FText& InText) const;

	/** @brief Pressing Enter in the code box verifies the code, same as the Verify button. */
	void OnAuthCodeTextCommitted(const FText& InText, ETextCommit::Type CommitType);

	/**
	 * @brief Determines if the authentication completed successfully.OnAuthCodeTextChanged
	 * @param ErrorCode An error code with a value of 0 if the authentication completed successfully.
	 */
	void OnAuthCodeCompleted(FModioErrorCode ErrorCode);

	TSharedRef<SWidget> CreateTermsAndPrivacyLinks();

	void LaunchTermsUrl();
	void LaunchPrivacyUrl();

private:
	/** @brief A label on the left with an input taking the middle of the row, matching the dialog's form layout. */
	TSharedRef<SWidget> CreateLabelledInputRow(const FText& Label, const TSharedRef<SWidget>& Input);

	TSharedRef<class SButton> CreateActionButton(const FText& Label, FName ButtonStyleName, FOnClicked OnClicked,
												 TAttribute<bool> IsEnabled = true);

	/** @brief Send Code and Verify are disabled until their input is valid, rather than reporting errors after the fact. */
	bool CanSendCode() const;
	static bool IsPlausibleEmail(const FString& Email);
	bool CanVerifyCode() const;

	/** @brief Shows the logged-in toast, reusing the in-progress toast if any, and invokes OnAuthenticationComplete. */
	void FinishLogIn();

	/** @brief Shows a toast that stays up until the request finishes, so it can be updated with the result. */
	void ShowPendingToast(const FText& Title);

	/** @brief Updates the in-progress toast, or raises a new one, with the result. */
	void ShowResultToast(const FText& Title, const FText& SubText, bool bSuccess);

	/** @brief The email the last authentication code was requested for, used to resend the code. */
	FString PendingEmail;

	bool bIsLoading = false;
};

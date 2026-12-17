/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */
#include "Widgets/SModioEditorUserAuthWidget.h"
#include "Engine/Engine.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Framework/Text/SlateHyperlinkRun.h"
#include "Libraries/ModioErrorConditionLibrary.h"
#include "ModioEditor.h"
#include "ModioEditorWindowStyle.h"
#include "Styling/AppStyle.h"
#include "ToolMenusEditor.h"
#include "Widgets/Images/SThrobber.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/SRichTextBlock.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ModioEditorUserAuthWidget"

namespace
{
	constexpr float DialogWidth = 700.0f;
	constexpr int32 AuthCodeLength = 5;

	// Every log in toast links to the output log
	FSimpleDelegate MakeOpenOutputLogDelegate()
	{
		return FSimpleDelegate::CreateLambda([]() { FGlobalTabmanager::Get()->TryInvokeTab(FName(TEXT("OutputLog"))); });
	}
} // namespace

void SModioEditorUserAuthWidget::Construct(const FArguments& InArgs)
{
	ModioSubsystem = GEngine->GetEngineSubsystem<UModioSubsystem>();
	// Optional so that the widget can be embedded in a developer's own UI without knowing about the editor module
	EditorContext = InArgs._EditorContext ? InArgs._EditorContext
										  : &FModuleManager::LoadModuleChecked<FModioEditor>("ModioEditor");
	OnAuthenticationComplete = InArgs._OnAuthenticationComplete;

	// clang-format off
	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(DialogWidth)
		.Padding(FMargin(12.f))
		[
			// The throbber is drawn over the current step rather than in place of it, so a dialog that sizes itself
			// to its content doesn't shrink and regrow around each request
			SNew(SOverlay)

			+ SOverlay::Slot()
			[
				SAssignNew(RootWidget, SVerticalBox)
				.Visibility(this, &SModioEditorUserAuthWidget::GetStepVisibility)
			]

			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.Padding(FMargin(15.f, 15.f, 15.f, 15.f))
				.Visibility(this, &SModioEditorUserAuthWidget::GetThrobberVisibility)
				[
					SNew(SCircularThrobber)
					.Radius(50.f)
				]
			]
		]
	];
	// clang-format on

	DrawLoginWidget();
}

SModioEditorUserAuthWidget::~SModioEditorUserAuthWidget()
{
	// Closing the dialog mid-request means the result callback never runs, so we dismiss pending toasts here
	if (ToastNotification.IsValid() && ToastNotification->GetCompletionState() == SNotificationItem::CS_Pending)
	{
		ToastNotification->SetCompletionState(SNotificationItem::CS_None);
		ToastNotification->ExpireAndFadeout();
	}
}

void SModioEditorUserAuthWidget::UnloadResources()
{
	RootWidget = nullptr;
	ModioEmailEditableTextBox = nullptr;
	ModioAuthenticationCodeEditableTextBox = nullptr;
}

void SModioEditorUserAuthWidget::ClearAllWidgets()
{
	bIsLoading = false;

	if (RootWidget.IsValid())
	{
		if (RootWidget->GetAllChildren()->Num() > 0)
		{
			RootWidget->ClearChildren();
		}
	}
}

void SModioEditorUserAuthWidget::DrawThrobberWidget()
{
	bIsLoading = true;
}

EVisibility SModioEditorUserAuthWidget::GetStepVisibility() const
{
	// Hidden rather than collapsed so the step still takes up its space while the throbber is shown
	return bIsLoading ? EVisibility::Hidden : EVisibility::Visible;
}

EVisibility SModioEditorUserAuthWidget::GetThrobberVisibility() const
{
	return bIsLoading ? EVisibility::Visible : EVisibility::Collapsed;
}

void SModioEditorUserAuthWidget::DrawLoginWidget()
{
	ClearAllWidgets();

	// clang-format off
	RootWidget->AddSlot()
	.AutoHeight()
	.HAlign(HAlign_Fill)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_HeaderBackground))
			.Padding(FMargin(8.f, 4.f))
			[
				CreateLabelledInputRow(LOCTEXT("EmailAddress", "Email Address"),
					SAssignNew(ModioEmailEditableTextBox, SEditableTextBox)
					.Text(FText::FromString(PendingEmail))
					.OnTextCommitted(this, &SModioEditorUserAuthWidget::OnEmailTextCommitted))
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 12.f, 0.f, 0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Center)
			[
				CreateTermsAndPrivacyLinks()
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(12.f, 0.f, 0.f, 0.f))
			[
				CreateActionButton(LOCTEXT("HaveCode", "I have a code"),
								   FModioEditorWindowStyle::ButtonStyleName_NavigationButton,
								   FOnClicked::CreateSP(this, &SModioEditorUserAuthWidget::OnAlreadyHaveCodeClicked))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(6.f, 0.f, 0.f, 0.f))
			[
				CreateActionButton(LOCTEXT("SendCode", "Send Code"),
								   FModioEditorWindowStyle::ButtonStyleName_NavigationButtonProminent,
								   FOnClicked::CreateSP(this, &SModioEditorUserAuthWidget::OnLoginButtonClicked),
								   TAttribute<bool>::CreateSP(this, &SModioEditorUserAuthWidget::CanSendCode))
			]
		]
	];
	// clang-format on
}

TSharedRef<SWidget> SModioEditorUserAuthWidget::CreateLabelledInputRow(const FText& Label,
																	   const TSharedRef<SWidget>& Input)
{
	// clang-format off
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(0.3f)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
		[
			SNew(STextBlock)
			.Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_Normal))
			.Text(Label)
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.55f)
		.VAlign(VAlign_Center)
		[
			Input
		]
		+ SHorizontalBox::Slot()
		.FillWidth(0.15f)
		[
			SNullWidget::NullWidget
		];
	// clang-format on
}

TSharedRef<SButton> SModioEditorUserAuthWidget::CreateActionButton(const FText& Label, FName ButtonStyleName,
																   FOnClicked OnClicked, TAttribute<bool> IsEnabled)
{
	// clang-format off
	return SNew(SButton)
		.ButtonStyle(&FModioEditorWindowStyle::Get().GetWidgetStyle<FButtonStyle>(ButtonStyleName))
		.ContentPadding(FMargin(10.f, 4.f))
		.IsEnabled(IsEnabled)
		.OnClicked(OnClicked)
		[
			SNew(STextBlock)
			.Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_Button))
			.Text(Label)
		];
	// clang-format on
}

FReply SModioEditorUserAuthWidget::OnAlreadyHaveCodeClicked()
{
	// Remember a typed-in email so the code step can offer to resend to it
	PendingEmail = ModioEmailEditableTextBox->GetText().ToString().TrimStartAndEnd();
	DrawAuthenticateWidget();
	return FReply::Handled();
}

bool SModioEditorUserAuthWidget::CanSendCode() const
{
	return ModioEmailEditableTextBox.IsValid() &&
		   IsPlausibleEmail(ModioEmailEditableTextBox->GetText().ToString().TrimStartAndEnd());
}

bool SModioEditorUserAuthWidget::IsPlausibleEmail(const FString& Email)
{
	// Deliberately basic test to catch typos like a missing @ or domain
	int32 AtIndex = INDEX_NONE;
	if (Email.Contains(TEXT(" ")) || !Email.FindLastChar(TEXT('@'), AtIndex) || AtIndex == 0)
	{
		return false;
	}

	const FString Domain = Email.RightChop(AtIndex + 1);
	int32 DotIndex = INDEX_NONE;
	return Domain.FindLastChar(TEXT('.'), DotIndex) && DotIndex > 0 && DotIndex < Domain.Len() - 1;
}

FReply SModioEditorUserAuthWidget::OnLoginButtonClicked()
{
	if (CanSendCode())
	{
		RequestEmailAuthCode(ModioEmailEditableTextBox->GetText().ToString().TrimStartAndEnd());
	}
	return FReply::Handled();
}

void SModioEditorUserAuthWidget::OnEmailTextCommitted(const FText& InText, ETextCommit::Type CommitType)
{
	// Enter behaves like the button, including doing nothing while it is disabled
	if (CommitType == ETextCommit::OnEnter)
	{
		OnLoginButtonClicked();
	}
}

FReply SModioEditorUserAuthWidget::OnResendButtonClicked()
{
	RequestEmailAuthCode(PendingEmail);
	return FReply::Handled();
}

void SModioEditorUserAuthWidget::RequestEmailAuthCode(const FString& Email)
{
	// The hidden step's text box can keep keyboard focus, so Enter could otherwise start a second request
	if (bIsLoading)
	{
		return;
	}

	PendingEmail = Email;
	DrawThrobberWidget();
	UE_LOG(ModioEditor, Display, TEXT("Log In - Requesting one-time passcode for %s"), *Email);
	ShowPendingToast(LOCTEXT("SendingPasscode", "Sending passcode..."));

	ModioSubsystem->RequestEmailAuthCodeAsync(
		FModioEmailAddress(Email),
		FOnErrorOnlyDelegateFast::CreateSP(this, &SModioEditorUserAuthWidget::OnRequestEmailAuthCodeCompleted));
}

void SModioEditorUserAuthWidget::OnRequestEmailAuthCodeCompleted(FModioErrorCode ErrorCode)
{
	if (ErrorCode.GetValue() == 0)
	{
		UE_LOG(ModioEditor, Display, TEXT("Log In - One-time passcode sent to %s"), *PendingEmail);
		ShowResultToast(LOCTEXT("PasscodeSentToast", "Passcode sent"),
						FText::Format(LOCTEXT("PasscodeSentToastDetail", "Check {0} for your one-time passcode."),
									  FText::FromString(PendingEmail)),
						true);
		DrawAuthenticateWidget();
	}
	else if (UModioErrorConditionLibrary::ErrorCodeMatches(ErrorCode, EModioErrorCondition::UserAlreadyAuthenticatedError))
	{
		UE_LOG(ModioEditor, Display, TEXT("Log In - A user is already logged in"));
		FinishLogIn();
	}
	else
	{
		DrawLoginWidget();

		UE_LOG(ModioEditor, Error, TEXT("Log In - Failed to send one-time passcode: %s"), *ErrorCode.GetErrorMessage());
		ShowResultToast(LOCTEXT("SendPasscodeFailed", "Couldn't send passcode"), FText::GetEmpty(), false);
	}
}

void SModioEditorUserAuthWidget::ShowPendingToast(const FText& Title)
{
	if (ToastNotification.IsValid())
	{
		ToastNotification->SetText(Title);
		return;
	}

	// Not fire-and-forget: it must stay up until the result arrives so it can be updated to success or failure
	FNotificationInfo Info(Title);
	Info.bFireAndForget = false;
	Info.Hyperlink = MakeOpenOutputLogDelegate();
	Info.HyperlinkText = LOCTEXT("ShowOutputLog", "Show Output Log");
	ToastNotification = EditorContext->ShowToastNotification(Info, SNotificationItem::CS_Pending);
}

void SModioEditorUserAuthWidget::ShowResultToast(const FText& Title, const FText& SubText, bool bSuccess)
{
	// Links to the output log for details instead of interrupting with a modal dialog
	const FText LinkText = LOCTEXT("ShowOutputLog", "Show Output Log");
	const FSimpleDelegate OpenOutputLog = MakeOpenOutputLogDelegate();
	const SNotificationItem::ECompletionState CompletionState =
		bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail;
	const float ExpireDuration = bSuccess ? 3.0f : 8.0f;

	// Reuse the in-progress toast if there is one, otherwise raise a new one
	if (ToastNotification.IsValid())
	{
		ToastNotification->SetText(Title);
		ToastNotification->SetSubText(SubText);
		ToastNotification->SetHyperlink(OpenOutputLog, LinkText);
		ToastNotification->SetCompletionState(CompletionState);
		ToastNotification->SetExpireDuration(ExpireDuration);
		ToastNotification->ExpireAndFadeout();
	}
	else
	{
		FNotificationInfo Info(Title);
		Info.SubText = SubText;
		Info.Hyperlink = OpenOutputLog;
		Info.HyperlinkText = LinkText;
		Info.ExpireDuration = ExpireDuration;
		Info.bUseSuccessFailIcons = true;
		EditorContext->ShowToastNotification(Info, CompletionState);
	}

	ToastNotification.Reset();
}

void SModioEditorUserAuthWidget::DrawAuthenticateWidget()
{
	ClearAllWidgets();

	// Arriving via "I have a code" without an email means we didn't send anything and have nowhere to resend to
	const bool bCanResend = !PendingEmail.IsEmpty();
	// Naming the address makes a mistyped email obvious, and "Change email" below gets back to fix it
	const FText Prompt =
		bCanResend
			? FText::Format(LOCTEXT("PasscodeSent", "We sent a One-Time Passcode to {0}. Please enter it to continue."),
							FText::FromString(PendingEmail))
			: LOCTEXT("PasscodeEnter", "Enter the One-Time Passcode from your email to continue.");

	// clang-format off
	RootWidget->AddSlot()
	.AutoHeight()
	.HAlign(HAlign_Fill)
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_HeaderBackground))
			.Padding(FMargin(8.f, 8.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.f, 0.f, 0.f, 8.f))
				[
					SNew(STextBlock)
					.Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_Normal))
					.Text(Prompt)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					CreateLabelledInputRow(LOCTEXT("OneTimePasscode", "One-Time Passcode"),
						SAssignNew(ModioAuthenticationCodeEditableTextBox, SEditableTextBox)
						.OnTextChanged(this, &SModioEditorUserAuthWidget::OnAuthCodeTextChanged)
						.OnTextCommitted(this, &SModioEditorUserAuthWidget::OnAuthCodeTextCommitted))
				]
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 12.f, 0.f, 0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			[
				SNew(SHyperlink)
				.Text(LOCTEXT("ChangeEmail", "Change email"))
				.OnNavigate(this, &SModioEditorUserAuthWidget::OnChangeEmailClicked)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				CreateActionButton(LOCTEXT("Resend", "Resend"),
								   FModioEditorWindowStyle::ButtonStyleName_NavigationButton,
								   FOnClicked::CreateSP(this, &SModioEditorUserAuthWidget::OnResendButtonClicked),
								   bCanResend)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(6.f, 0.f, 0.f, 0.f))
			[
				CreateActionButton(LOCTEXT("Verify", "Verify"),
								   FModioEditorWindowStyle::ButtonStyleName_NavigationButtonProminent,
								   FOnClicked::CreateSP(this, &SModioEditorUserAuthWidget::OnAuthenticateButtonClicked),
								   TAttribute<bool>::CreateSP(this, &SModioEditorUserAuthWidget::CanVerifyCode))
			]
		]
	];
	// clang-format on
}

void SModioEditorUserAuthWidget::OnChangeEmailClicked()
{
	// The email step is pre-filled with PendingEmail, so a typo can be fixed in place
	DrawLoginWidget();
}

bool SModioEditorUserAuthWidget::CanVerifyCode() const
{
	return ModioAuthenticationCodeEditableTextBox.IsValid() &&
		   ModioAuthenticationCodeEditableTextBox->GetText().ToString().Len() == AuthCodeLength;
}

FReply SModioEditorUserAuthWidget::OnAuthenticateButtonClicked()
{
	if (bIsLoading || !CanVerifyCode())
	{
		return FReply::Handled();
	}

	DrawThrobberWidget();

	UE_LOG(ModioEditor, Display, TEXT("Log In - Verifying one-time passcode"));
	ShowPendingToast(LOCTEXT("LoggingIn", "Logging in..."));

	ModioSubsystem->AuthenticateUserEmailAsync(
		FModioEmailAuthCode(ModioAuthenticationCodeEditableTextBox->GetText().ToString()),
		FOnErrorOnlyDelegateFast::CreateSP(this, &SModioEditorUserAuthWidget::OnAuthCodeCompleted));
	return FReply::Handled();
}

void SModioEditorUserAuthWidget::OnAuthCodeTextCommitted(const FText& InText, ETextCommit::Type CommitType)
{
	if (CommitType == ETextCommit::OnEnter)
	{
		OnAuthenticateButtonClicked();
	}
}

void SModioEditorUserAuthWidget::OnAuthCodeTextChanged(const FText& InText) const
{
	ModioAuthenticationCodeEditableTextBox->SetText(
		FText::FromString(InText.ToString().Left(AuthCodeLength).ToUpper()));
}

void SModioEditorUserAuthWidget::FinishLogIn()
{
	const TOptional<FModioUser> CurrentUser = ModioSubsystem->QueryUserProfile();
	UE_LOG(ModioEditor, Display, TEXT("Log In - Logged in as %s"),
		   CurrentUser.IsSet() ? *CurrentUser->Username : TEXT("<unknown user>"));
	const FText SubText = CurrentUser.IsSet() ? FText::Format(LOCTEXT("LoggedInAs", "Logged in as {0}"),
															  FText::FromString(CurrentUser->Username))
											  : FText::GetEmpty();
	ShowResultToast(LOCTEXT("LogInSucceeded", "Log in successful"), SubText, true);

	OnAuthenticationComplete.ExecuteIfBound(FModioErrorCode());
}

void SModioEditorUserAuthWidget::OnAuthCodeCompleted(FModioErrorCode ErrorCode)
{
	AuthenticationResult = ErrorCode;
	if (ErrorCode == 0)
	{
		FinishLogIn();
	}
	else
	{
		// Keep the user on the passcode step with what they entered, so a typo can be corrected rather than retyped
		const FText EnteredCode = ModioAuthenticationCodeEditableTextBox->GetText();
		DrawAuthenticateWidget();
		ModioAuthenticationCodeEditableTextBox->SetText(EnteredCode);

		UE_LOG(ModioEditor, Error, TEXT("Log In - Failed to authenticate with one-time passcode: %s"),
			   *ErrorCode.GetErrorMessage());
		ShowResultToast(LOCTEXT("LogInFailed", "Log in failed"), FText::GetEmpty(), false);
	}
}

TSharedRef<SWidget> SModioEditorUserAuthWidget::CreateTermsAndPrivacyLinks()
{
	FTextBlockStyle LegalTextStyle = FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("NormalText");
	LegalTextStyle.SetFont(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_SubText));

	// Kept as a single rich text string so translators can reorder the sentence around the links
	// clang-format off
	return SNew(SRichTextBlock)
		.TextStyle(&LegalTextStyle)
		.Text(LOCTEXT("ModioTermsAgreement",
					  "By continuing you agree to the <a id=\"terms\">Terms of Use</> and <a id=\"privacy\">Privacy Policy</>."))
		+ SRichTextBlock::HyperlinkDecorator(TEXT("terms"), FSlateHyperlinkRun::FOnClick::CreateSPLambda(this,
			[this](const FSlateHyperlinkRun::FMetadata&) { LaunchTermsUrl(); }))
		+ SRichTextBlock::HyperlinkDecorator(TEXT("privacy"), FSlateHyperlinkRun::FOnClick::CreateSPLambda(this,
			[this](const FSlateHyperlinkRun::FMetadata&) { LaunchPrivacyUrl(); }));
	// clang-format on
}

void SModioEditorUserAuthWidget::LaunchTermsUrl()
{
	ModioSubsystem->GetTermsOfUseAsync(
		FOnGetTermsOfUseDelegateFast::CreateLambda([](FModioErrorCode ec, TOptional<FModioTerms> Terms) {
			if (ec)
			{
				UE_LOG(ModioEditor, Error, TEXT("Failed to fetch terms and conditions: %s"), *ec.GetErrorMessage())
				return;
			}

			if (!Terms.IsSet())
			{
				UE_LOG(ModioEditor, Error, TEXT("Terms were not set when fetching terms and conditions"))
				return;
			}

			FPlatformProcess::LaunchURL(*Terms.GetValue().TermsLink.URL, nullptr, nullptr);
		}));
}

void SModioEditorUserAuthWidget::LaunchPrivacyUrl()
{
	ModioSubsystem->GetTermsOfUseAsync(
		FOnGetTermsOfUseDelegateFast::CreateLambda([](FModioErrorCode ec, TOptional<FModioTerms> Terms) {
			if (ec)
			{
				UE_LOG(ModioEditor, Error, TEXT("Failed to fetch terms of use: %s"), *ec.GetErrorMessage())
				return;
			}

			if (!Terms.IsSet())
			{
				UE_LOG(ModioEditor, Error, TEXT("Terms were not set when fetching terms of use"))
				return;
			}

			FPlatformProcess::LaunchURL(*Terms.GetValue().PrivacyLink.URL, nullptr, nullptr);
		}));
}

#undef LOCTEXT_NAMESPACE

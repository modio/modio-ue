/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/SModioEditorPublishUgcFilesWidget.h"

#include "DetailCustomizations/ModioPublishUgcFilesDetails.h"
#include "HAL/PlatformProcess.h"
#include "IDetailsView.h"
#include "Misc/Paths.h"
#include "ModioEditor.h"
#include "ModioSubsystem.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "UObject/Package.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SHyperlink.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SModioEditorPublishUgcFilesWidget"

namespace
{
	// Used until the game's own links are retrieved
	const TCHAR* const DefaultModioTermsUrl = TEXT("https://mod.io/terms");
	const TCHAR* const DefaultModioPrivacyUrl = TEXT("https://mod.io/privacy");
} // namespace

void SModioEditorPublishUgcFilesWidget::Construct(const FArguments& InArgs)
{
	EditorContext = InArgs._EditorContext;
	ModInfo = InArgs._ModInfo;
	OnSubmitStarted = InArgs._OnSubmitStarted;
	OnSubmitted = InArgs._OnSubmitted;
	OnSubmitFailed = InArgs._OnSubmitFailed;
	TermsUrl = DefaultModioTermsUrl;
	PrivacyUrl = DefaultModioPrivacyUrl;
	check(EditorContext);
	SelectedRootDirectory = EditorContext->GetUgcContext().GetSelectedUgcRootDirectory();

	FModioPublishUgcFilesOptions Options = InArgs._Options;
	if (Options.RootDirectory.IsEmpty())
	{
		Options.RootDirectory = SelectedRootDirectory;
	}

	Params.Reset(NewObject<UModioPublishUgcFilesParamsObject>(GetTransientPackage()));
	Params->Initialize(EditorContext->ModioGameInfo.Get(FModioGameInfo()), Options, InArgs._IsGameTeamMember,
					   InArgs._Mode);

	FDetailsViewArgs DetailsViewArgs;
	DetailsViewArgs.bAllowSearch = false;
	DetailsViewArgs.bHideSelectionTip = true;
	DetailsViewArgs.bLockable = false;
	DetailsViewArgs.bShowOptions = false;
	DetailsViewArgs.bShowObjectLabel = false;
	DetailsViewArgs.bShowPropertyMatrixButton = false;
	DetailsViewArgs.bAllowFavoriteSystem = false;
	DetailsViewArgs.bUpdatesFromSelection = false;
	DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	DetailsViewArgs.ColumnWidth = 0.4f;

	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	DetailsView = PropertyEditor.CreateDetailView(DetailsViewArgs);

	TWeakPtr<SModioEditorPublishUgcFilesWidget> WeakSelf = SharedThis(this);
	auto IsEnabled = TAttribute<bool>::CreateLambda([WeakSelf]() {
		TSharedPtr<SModioEditorPublishUgcFilesWidget> This = WeakSelf.Pin();
		return This.IsValid() && This->IsFormEnabled();
	});
	DetailsView->RegisterInstancedCustomPropertyLayout(
		UModioPublishUgcFilesParamsObject::StaticClass(),
		FOnGetDetailCustomizationInstance::CreateLambda([Context = EditorContext, IsEnabled]() {
			return FModioPublishUgcFilesDetails::MakeInstance(Context, IsEnabled);
		}));
	DetailsView->SetObject(Params.Get());

	// clang-format off
	ChildSlot
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		.Padding(FMargin(12.f, 12.f, 12.f, 0.f))
		[
			DetailsView.ToSharedRef()
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(12.f, 8.f, 12.f, 0.f))
		[
			SNew(STextBlock)
			.Text(this, &SModioEditorPublishUgcFilesWidget::GetFooterText)
			.Visibility_Lambda([this]() {
				return GetFooterText().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
			})
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.AutoWrapText(true)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(12.f, 8.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				MakeTermsWidget()
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				SNew(SButton)
				.Visibility(Params->IsSourceFilesMode() ? EVisibility::Collapsed : EVisibility::Visible)
				.Text(LOCTEXT("UploadAsDraftButton", "Upload & keep as draft"))
				.ToolTipText(this, &SModioEditorPublishUgcFilesWidget::GetSubmitToolTip, false)
				.IsEnabled(this, &SModioEditorPublishUgcFilesWidget::CanSubmit)
				.OnClicked_Lambda([this]() {
					Submit(false);
					return FReply::Handled();
				})
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				SNew(SButton)
				.ButtonStyle(&FAppStyle::Get().GetWidgetStyle<FButtonStyle>("PrimaryButton"))
				.TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("PrimaryButtonText"))
				.Text(Params->IsSourceFilesMode() ? LOCTEXT("UploadAndCookButton", "Upload & Cook")
												  : LOCTEXT("UploadAndPublishButton", "Upload & Publish"))
				.ToolTipText(this, &SModioEditorPublishUgcFilesWidget::GetSubmitToolTip, true)
				.IsEnabled(this, &SModioEditorPublishUgcFilesWidget::CanSubmit)
				.OnClicked_Lambda([this]() {
					Submit(true);
					return FReply::Handled();
				})
			]
		]
	];
	// clang-format on

	LoadTermsLinks();
}

TSharedRef<SWidget> SModioEditorPublishUgcFilesWidget::MakeTermsWidget()
{
	TWeakObjectPtr<UModioPublishUgcFilesParamsObject> WeakParams = Params.Get();
	const FText ToolTip = EditorContext->Localize(
		"UgcFileTermsToolTip", "You must agree to mod.io's terms and privacy policy to upload your [UGC_NAME]'s files.");

	// clang-format off
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SCheckBox)
			.ToolTipText(ToolTip)
			.IsEnabled(this, &SModioEditorPublishUgcFilesWidget::IsFormEnabled)
			.IsChecked_Lambda([WeakParams]() {
				return WeakParams.IsValid() && WeakParams->bAgreedToTerms ? ECheckBoxState::Checked
																		  : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakParams](ECheckBoxState NewState) {
				if (UModioPublishUgcFilesParamsObject* ParamsObject = WeakParams.Get())
				{
					ParamsObject->bAgreedToTerms = NewState == ECheckBoxState::Checked;
					ParamsObject->MarkFieldTouched(
						GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, bAgreedToTerms));
				}
			})
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(6.f, 0.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("TermsPrefix", "I agree to the"))
			.ToolTipText(ToolTip)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(4.f, 0.f, 0.f, 0.f))
		[
			SNew(SHyperlink)
			.Text(LOCTEXT("TermsLink", "terms"))
			.ToolTipText_Lambda([this]() { return FText::FromString(TermsUrl); })
			.OnNavigate_Lambda([this]() { FPlatformProcess::LaunchURL(*TermsUrl, nullptr, nullptr); })
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(4.f, 0.f, 0.f, 0.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("TermsConjunction", "and"))
			.ToolTipText(ToolTip)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(4.f, 0.f, 0.f, 0.f))
		[
			SNew(SHyperlink)
			.Text(LOCTEXT("PrivacyLink", "privacy policy"))
			.ToolTipText_Lambda([this]() { return FText::FromString(PrivacyUrl); })
			.OnNavigate_Lambda([this]() { FPlatformProcess::LaunchURL(*PrivacyUrl, nullptr, nullptr); })
		];
	// clang-format on
}

void SModioEditorPublishUgcFilesWidget::LoadTermsLinks()
{
	if (!EditorContext->ModioSubsystem)
	{
		return;
	}

	TWeakPtr<SModioEditorPublishUgcFilesWidget> WeakSelf = SharedThis(this);
	EditorContext->ModioSubsystem->GetTermsOfUseAsync(
		FOnGetTermsOfUseDelegateFast::CreateLambda([WeakSelf](FModioErrorCode ErrorCode, TOptional<FModioTerms> Terms) {
			if (ErrorCode || !Terms.IsSet())
			{
				UE_LOG(ModioEditor, Warning, TEXT("Could not retrieve mod.io's terms links, using the defaults: %s"),
					   *ErrorCode.GetErrorMessage());
				return;
			}

			TSharedPtr<SModioEditorPublishUgcFilesWidget> This = WeakSelf.Pin();
			if (!This.IsValid())
			{
				return;
			}
			if (!Terms->TermsLink.URL.IsEmpty())
			{
				This->TermsUrl = Terms->TermsLink.URL;
			}
			if (!Terms->PrivacyLink.URL.IsEmpty())
			{
				This->PrivacyUrl = Terms->PrivacyLink.URL;
			}
		}));
}

bool SModioEditorPublishUgcFilesWidget::IsFormEnabled() const
{ return !bIsSubmitting; }

TArray<FText> SModioEditorPublishUgcFilesWidget::GetBlockingReasons() const
{
	TArray<FText> Reasons;
	const FModioModInfo* SelectedProfile = EditorContext->GetUgcContext().GetSelectedUgcProfile();
	// Selecting the same UGC with another root directory also updates the form
	if (!SelectedProfile || SelectedProfile->ModId != ModInfo.ModId ||
		!FPaths::IsSamePath(EditorContext->GetUgcContext().GetSelectedUgcRootDirectory(), SelectedRootDirectory))
	{
		Reasons.Add(EditorContext->Localize(
			"PublishSelectionChanged",
			"The Selected [UGC_NAME] has changed. Close this window and publish again to upload files for it."));
	}
	if (EditorContext->IsUploadInProgress())
	{
		Reasons.Add(EditorContext->Localize("PublishUploadInProgress",
											"Wait for the current upload of [UGC_NAME] files to finish."));
	}
	return Reasons;
}

bool SModioEditorPublishUgcFilesWidget::CanSubmit() const
{
	return !bIsSubmitting && EditorContext->ModioSubsystem && GetBlockingReasons().Num() == 0 && Params->CanSubmit();
}

FText SModioEditorPublishUgcFilesWidget::GetSubmitToolTip(bool bPublish) const
{
	if (bIsSubmitting)
	{
		return EditorContext->Localize("PublishingUgcFilesToolTip",
									   "Uploading the [UGC_NAME]'s files. Follow its progress in the notification.");
	}

	TArray<FText> Reasons = GetBlockingReasons();
	Reasons.Append(Params->GetErrors());
	if (Reasons.Num() > 0)
	{
		FString ToolTip = LOCTEXT("SubmitBlockedHeader", "Before continuing:").ToString();
		for (const FText& Reason : Reasons)
		{
			ToolTip += TEXT("\n• ") + Reason.ToString();
		}
		return FText::FromString(ToolTip);
	}

	if (Params->IsMeasuringRootDirectory())
	{
		return LOCTEXT("MeasuringRootDirectoryToolTip", "Checking the root directory's files...");
	}

	if (Params->IsSourceFilesMode())
	{
		return EditorContext->Localize(
			"UploadAndCookToolTip",
			"Upload the [UGC_NAME]'s source files to be cooked by mod.io. Follow the cook in Cloud Cooking Results.");
	}

	if (!bPublish)
	{
		return EditorContext->Localize(
			"UploadAsDraftToolTip",
			"Upload the files without making them the [UGC_NAME]'s current release, so players keep receiving the "
			"current release, e.g. to save work in progress.");
	}

	FText ToolTip =
		EditorContext->Localize("UploadAndPublishToolTip",
								"Upload the files and make them the [UGC_NAME]'s current release, so players receive "
								"them.");
	if (ModInfo.Visibility == EModioObjectVisibilityFlags::Hidden)
	{
		ToolTip = FText::Format(
			LOCTEXT("UploadAndPublishHiddenToolTip", "{0}\n{1}"), ToolTip,
			EditorContext->Localize("UploadAndPublishMakesPublic",
									"The [UGC_NAME] is hidden, so it will also be made public for everyone to find."));
	}
	return ToolTip;
}

FText SModioEditorPublishUgcFilesWidget::GetFooterText() const
{
	const FText Warning = Params->GetRootDirectoryWarning();
	if (!Warning.IsEmpty())
	{
		return Warning;
	}

	// The root directory isn't a field, so its problems are shown here
	if (Params->RootDirectory.IsEmpty())
	{
		return EditorContext->Localize("PublishRootDirectoryRequired",
									   "Choose the [UGC_NAME]'s root directory in Select [UGC_NAME] to publish its "
									   "files.");
	}
	const FText RootDirectoryError =
		Params->GetFieldError(GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, RootDirectory));
	if (!RootDirectoryError.IsEmpty())
	{
		return RootDirectoryError;
	}

	return Params->IsMeasuringRootDirectory()
			   ? LOCTEXT("MeasuringRootDirectoryFooter", "Checking the root directory's files...")
		   : Params->IsSourceFilesMode()
			   ? EditorContext->Localize("PublishSourceFooter",
										 "The files in the [UGC_NAME]'s root directory are zipped for you and "
										 "uploaded for cloud cooking. They must be a plugin, with its .uplugin file "
										 "at the top level.")
			   : EditorContext->Localize("PublishFooter",
										 "The files in the [UGC_NAME]'s root directory are zipped for you and "
										 "uploaded.");
}

void SModioEditorPublishUgcFilesWidget::Submit(bool bPublish)
{
	if (!CanSubmit())
	{
		return;
	}

	bIsSubmitting = true;
	OnSubmitStarted.ExecuteIfBound();

	// Captured by value, so the upload completes even if the form is closed meanwhile
	TWeakPtr<SModioEditorPublishUgcFilesWidget> WeakSelf = SharedThis(this);
	const FModioModInfo SubmittedModInfo = ModInfo;
	const FOnModioPublishUgcFilesSubmitted OnSucceeded = OnSubmitted;
	const FOnModioPublishUgcFilesSubmitFailed OnFailed = OnSubmitFailed;

	const bool bPublishRelease = bPublish && !Params->IsSourceFilesMode();
	FOnModioUgcFilesSubmitted Callback = FOnModioUgcFilesSubmitted::CreateLambda(
		[WeakSelf, SubmittedModInfo, bPublishRelease, OnSucceeded, OnFailed](
			FModioErrorCode ErrorCode, const TOptional<FModioModInfo>& UpdatedInfo) {
			if (TSharedPtr<SModioEditorPublishUgcFilesWidget> This = WeakSelf.Pin())
			{
				This->bIsSubmitting = false;
			}

			if (ErrorCode)
			{
				OnFailed.ExecuteIfBound(ErrorCode);
				return;
			}

			FModioPublishUgcFilesResult Result;
			Result.ModInfo = UpdatedInfo.Get(SubmittedModInfo);
			Result.bPublished = bPublishRelease;
			OnSucceeded.ExecuteIfBound(Result);
		});

	if (Params->IsSourceFilesMode())
	{
		EditorContext->SubmitSourceFilesAsync(ModInfo, Params->ToCreateSourceFileParams(), MoveTemp(Callback));
	}
	else
	{
		EditorContext->SubmitUgcFilesAsync(ModInfo, Params->ToCreateModFileParams(bPublish), /*bMakePublic*/ bPublish,
										   MoveTemp(Callback));
	}
}

#undef LOCTEXT_NAMESPACE

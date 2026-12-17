/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Widgets/SModioEditorUgcProfileWidget.h"

#include "DetailCustomizations/ModioUgcProfileDetails.h"
#include "IDetailsView.h"
#include "Misc/Paths.h"
#include "ModioEditor.h"
#include "ModioEditorWindowStyle.h"
#include "ModioSubsystem.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "Styling/AppStyle.h"
#include "UObject/Package.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "SModioEditorUgcProfileWidget"

namespace
{
	TSharedPtr<SNotificationItem> ShowInProgressNotification(FModioEditor* EditorContext, const FText& Text)
	{
		FNotificationInfo Info(Text);
		Info.bFireAndForget = false;
		Info.bUseSuccessFailIcons = true;
		Info.Image = FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_WhiteCog);
		FModioEditor::AddOutputLogHyperlink(Info);
		return EditorContext->ShowToastNotification(Info, SNotificationItem::CS_Pending);
	}

	void CompleteNotification(const TSharedPtr<SNotificationItem>& Notification, const FModioErrorCode& ErrorCode,
							  const FText& Text)
	{
		if (!Notification.IsValid())
		{
			return;
		}

		const bool bSucceeded = !ErrorCode;
		Notification->SetText(Text);
		Notification->SetSubText(bSucceeded ? FText::GetEmpty() : FText::FromString(ErrorCode.GetErrorMessage()));
		Notification->SetCompletionState(bSucceeded ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
		// Failures stay up longer, to give time to follow the link to the Output Log
		Notification->SetExpireDuration(bSucceeded ? 4.f : 10.f);
		Notification->ExpireAndFadeout();
	}

} // namespace

void SModioEditorUgcProfileWidget::Construct(const FArguments& InArgs)
{
	EditorContext = InArgs._EditorContext;
	OnSubmitStarted = InArgs._OnSubmitStarted;
	OnSubmitted = InArgs._OnSubmitted;
	OnSubmitFailed = InArgs._OnSubmitFailed;
	check(EditorContext);

	Params.Reset(NewObject<UModioUgcProfileParamsObject>(GetTransientPackage()));
	const FModioGameInfo GameInfo = EditorContext->ModioGameInfo.Get(FModioGameInfo());
	if (InArgs._Mode == EModioUgcProfileFormMode::Edit && InArgs._ModInfo.IsSet())
	{
		Params->InitializeForEdit(GameInfo, InArgs._ModInfo.GetValue());
	}
	else
	{
		ensureMsgf(InArgs._Mode == EModioUgcProfileFormMode::Create,
				   TEXT("Editing a UGC profile requires its ModInfo"));
		Params->InitializeForCreate(GameInfo, InArgs._CreateOptions);
	}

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

	TWeakPtr<SModioEditorUgcProfileWidget> WeakSelf = SharedThis(this);
	auto IsEnabled = TAttribute<bool>::CreateLambda([WeakSelf]() {
		TSharedPtr<SModioEditorUgcProfileWidget> This = WeakSelf.Pin();
		return This.IsValid() && This->IsFormEnabled();
	});
	DetailsView->RegisterInstancedCustomPropertyLayout(
		UModioUgcProfileParamsObject::StaticClass(),
		FOnGetDetailCustomizationInstance::CreateLambda([Context = EditorContext, IsEnabled]() {
			return FModioUgcProfileDetails::MakeInstance(Context, IsEnabled);
		}));
	DetailsView->OnFinishedChangingProperties().AddSP(this,
													  &SModioEditorUgcProfileWidget::OnFinishedChangingProperties);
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
		.Padding(FMargin(12.f, 8.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(this, &SModioEditorUgcProfileWidget::GetFooterText)
				.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				.AutoWrapText(true)
				.Justification(ETextJustify::Right)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				SNew(SButton)
				.ButtonStyle(&FAppStyle::Get().GetWidgetStyle<FButtonStyle>("PrimaryButton"))
				.TextStyle(&FAppStyle::Get().GetWidgetStyle<FTextBlockStyle>("PrimaryButtonText"))
				.Text(this, &SModioEditorUgcProfileWidget::GetSubmitButtonText)
				.ToolTipText(this, &SModioEditorUgcProfileWidget::GetSubmitToolTip)
				.IsEnabled(this, &SModioEditorUgcProfileWidget::CanSubmit)
				.OnClicked(this, &SModioEditorUgcProfileWidget::OnSubmitClicked)
			]
		]
	];
	// clang-format on

	LoadCurrentListingImage();
}

void SModioEditorUgcProfileWidget::LoadCurrentListingImage()
{
	const TOptional<FModioModInfo>& ModInfo = Params->GetModInfo();
	if (!ModInfo.IsSet() || !EditorContext->ModioSubsystem)
	{
		return;
	}

	TWeakObjectPtr<UModioUgcProfileParamsObject> WeakParams = Params.Get();
	EditorContext->ModioSubsystem->GetModMediaAsync(
		ModInfo->ModId, EModioLogoSize::Thumb320,
		FOnGetMediaDelegateFast::CreateLambda(
			[WeakParams](FModioErrorCode ErrorCode, TOptional<FModioImageWrapper> Image) {
				UModioUgcProfileParamsObject* ParamsObject = WeakParams.Get();
				if (ErrorCode || !Image.IsSet())
				{
					UE_LOG(ModioEditor, Warning, TEXT("Could not load the current UGC listing image: %s"),
						   *ErrorCode.GetErrorMessage());
					return;
				}

				if (ParamsObject)
				{
					ParamsObject->CurrentLogoPath = Image->ImagePath;
				}
			}));
}

void SModioEditorUgcProfileWidget::OnFinishedChangingProperties(const FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetMemberPropertyName();
	Params->MarkFieldTouched(PropertyName);
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, RootDirectory))
	{
		Params->PrefillFromRootDirectory();
	}
}

bool SModioEditorUgcProfileWidget::IsFormEnabled() const
{ return !bIsSubmitting; }

bool SModioEditorUgcProfileWidget::CanSubmit() const
{ return !bIsSubmitting && EditorContext->ModioSubsystem && Params->CanSubmit(); }

FText SModioEditorUgcProfileWidget::GetSubmitButtonText() const
{
	return Params->GetMode() == EModioUgcProfileFormMode::Create
			   ? EditorContext->Localize("CreateUgcButton", "Create [UGC_NAME]")
			   : EditorContext->Localize("EditUgcButton", "Edit [UGC_NAME]");
}

FText SModioEditorUgcProfileWidget::GetSubmitToolTip() const
{
	if (bIsSubmitting)
	{
		return Params->GetMode() == EModioUgcProfileFormMode::Create
				   ? EditorContext->Localize("CreatingUgcToolTip", "Creating the [UGC_NAME]...")
				   : EditorContext->Localize("EditingUgcToolTip", "Saving the [UGC_NAME]'s changes...");
	}

	const TArray<FText> Errors = Params->GetErrors();
	if (Errors.Num() > 0)
	{
		FString ToolTip = LOCTEXT("SubmitBlockedHeader", "Before continuing:").ToString();
		for (const FText& Error : Errors)
		{
			ToolTip += TEXT("\n• ") + Error.ToString();
		}
		return FText::FromString(ToolTip);
	}

	if (!Params->HasChanges())
	{
		return EditorContext->Localize("NoUgcChangesToolTip", "Change the [UGC_NAME]'s profile to save it.");
	}

	return Params->GetMode() == EModioUgcProfileFormMode::Create
			   ? EditorContext->Localize("CreateUgcToolTip", "Create the [UGC_NAME] on mod.io.")
			   : EditorContext->Localize("EditUgcToolTip", "Save the changes to the [UGC_NAME]'s profile on mod.io.");
}

FText SModioEditorUgcProfileWidget::GetFooterText() const
{
	if (Params->GetMode() == EModioUgcProfileFormMode::Create)
	{
		return Params->GetErrors().Num() > 0
				   ? EditorContext->Localize("CreateUgcRequirementsFooter",
											 "Complete the required fields (*) to create the [UGC_NAME].")
				   : EditorContext->Localize("CreateUgcFooter",
											 "You will be able to make changes to the [UGC_NAME] after it has been "
											 "created.");
	}

	return Params->GetErrors().Num() > 0 ? EditorContext->Localize("EditUgcRequirementsFooter",
																   "Fix the highlighted fields to save your changes.")
										 : FText::GetEmpty();
}

FReply SModioEditorUgcProfileWidget::OnSubmitClicked()
{
	if (!CanSubmit())
	{
		return FReply::Handled();
	}

	if (Params->GetMode() == EModioUgcProfileFormMode::Create)
	{
		SubmitCreate();
	}
	else
	{
		SubmitEdit();
	}
	return FReply::Handled();
}

void SModioEditorUgcProfileWidget::SubmitCreate()
{
	bIsSubmitting = true;
	OnSubmitStarted.ExecuteIfBound();

	// Captured by value, so the request completes even if the form is closed meanwhile
	FModioEditor* Context = EditorContext;
	TWeakPtr<SModioEditorUgcProfileWidget> WeakSelf = SharedThis(this);
	const FModioCreateModParams CreateParams = Params->ToCreateModParams();
	const FString RootDirectory = Params->GetRootDirectoryPath();
	const FOnModioUgcProfileSubmitted OnSucceeded = OnSubmitted;
	const FOnModioUgcProfileSubmitFailed OnFailed = OnSubmitFailed;
	const TSharedPtr<SNotificationItem> Notification =
		ShowInProgressNotification(Context, Context->Localize("CreatingUgcProfile", "Creating [UGC_NAME] Profile"));

	UE_LOG(ModioEditor, Display, TEXT("Creating UGC profile '%s' for root directory '%s'"), *CreateParams.Name,
		   *RootDirectory);

	auto Finish = [WeakSelf, Notification](const FModioErrorCode& ErrorCode, const FText& Text) {
		CompleteNotification(Notification, ErrorCode, Text);
		if (TSharedPtr<SModioEditorUgcProfileWidget> This = WeakSelf.Pin())
		{
			This->bIsSubmitting = false;
		}
	};

	auto Succeed = [Context, Finish, OnSucceeded, RootDirectory](const FModioModInfo& ModInfo) {
		UE_LOG(ModioEditor, Display, TEXT("Created UGC profile '%s' (ID %s)"), *ModInfo.ProfileName,
			   *ModInfo.ModId.ToString());
		FModioUgcContext::ShowInContentBrowser(RootDirectory);
		Finish(FModioErrorCode(), Context->Localize("CreatedUgc", "Created [UGC_NAME]!"));
		OnSucceeded.ExecuteIfBound(ModInfo);
	};

	Context->ModioSubsystem->SubmitNewModAsync(
		Context->ModioSubsystem->GetModCreationHandle(), CreateParams,
		FOnSubmitNewModDelegateFast::CreateLambda([Context, CreateParams, RootDirectory, Finish, OnFailed,
												   Succeed](FModioErrorCode ErrorCode, TOptional<FModioModID> ModId) {
			if (ErrorCode || !ModId.IsSet())
			{
				UE_LOG(ModioEditor, Error, TEXT("Failed to create UGC profile: %s (error %d)"),
					   *ErrorCode.GetErrorMessage(), ErrorCode.GetValue());
				Finish(ErrorCode, Context->Localize("CreateUgcProfileFailed", "Creating [UGC_NAME] Profile Failed!"));
				OnFailed.ExecuteIfBound(ErrorCode);
				return;
			}

			FModioModInfo SubmittedInfo;
			SubmittedInfo.ModId = ModId.GetValue();
			SubmittedInfo.ProfileName = CreateParams.Name;
			SubmittedInfo.ProfileSummary = CreateParams.Summary;

			// The directory belongs to the new UGC even if another selection supersedes selecting it
			Context->GetUgcContext().AssignUgcRootDirectory(ModId.GetValue(), RootDirectory);

			// New UGC becomes the Selected UGC, which retrieves its full details such as its profile URL, or else is
			// selected with the details that were submitted
			Context->GetUgcContext().SelectUgcById(
				ModId.GetValue(), FString(),
				FOnModioSelectUgcComplete::CreateLambda(
					[SubmittedInfo, Succeed](const TOptional<FModioEditorSelectedUgc>& Selected, bool) {
						// Unset only if another selection superseded it, which is kept, but it was still created
						Succeed(Selected.IsSet() && Selected->Profile.IsSet() ? Selected->Profile.GetValue()
																			  : SubmittedInfo);
					}),
				SubmittedInfo);
		}));
}

void SModioEditorUgcProfileWidget::SubmitEdit()
{
	const TOptional<FModioModInfo>& ModInfo = Params->GetModInfo();
	if (!ModInfo.IsSet())
	{
		return;
	}

	bIsSubmitting = true;
	OnSubmitStarted.ExecuteIfBound();

	FModioEditor* Context = EditorContext;
	TWeakPtr<SModioEditorUgcProfileWidget> WeakSelf = SharedThis(this);
	const FModioModID ModId = ModInfo->ModId;
	const FOnModioUgcProfileSubmitted OnSucceeded = OnSubmitted;
	const FOnModioUgcProfileSubmitFailed OnFailed = OnSubmitFailed;
	const TSharedPtr<SNotificationItem> Notification =
		ShowInProgressNotification(Context, Context->Localize("EditingUgcProfile", "Editing [UGC_NAME] Profile"));

	UE_LOG(ModioEditor, Display, TEXT("Editing UGC profile '%s' (ID %s)"), *ModInfo->ProfileName, *ModId.ToString());

	Context->ModioSubsystem->SubmitModChangesAsync(
		ModId, Params->ToEditModParams(),
		FOnGetModInfoDelegateFast::CreateLambda([Context, WeakSelf, ModId, OnSucceeded, OnFailed, Notification](
													FModioErrorCode ErrorCode, TOptional<FModioModInfo> UpdatedInfo) {
			TSharedPtr<SModioEditorUgcProfileWidget> This = WeakSelf.Pin();
			if (This.IsValid())
			{
				This->bIsSubmitting = false;
			}

			if (ErrorCode || !UpdatedInfo.IsSet())
			{
				UE_LOG(ModioEditor, Error, TEXT("Failed to edit UGC profile %s: %s (error %d)"), *ModId.ToString(),
					   *ErrorCode.GetErrorMessage(), ErrorCode.GetValue());
				CompleteNotification(Notification, ErrorCode,
									 Context->Localize("EditUgcProfileFailed", "Editing [UGC_NAME] Profile Failed!"));
				OnFailed.ExecuteIfBound(ErrorCode);
				return;
			}

			UE_LOG(ModioEditor, Display, TEXT("Edited UGC profile '%s' (ID %s)"), *UpdatedInfo->ProfileName,
				   *ModId.ToString());
			Context->GetUgcContext().RefreshSelectedUgcProfile(UpdatedInfo.GetValue());

			CompleteNotification(Notification, FModioErrorCode(),
								 Context->Localize("EditedUgcProfile", "Successfully Edited [UGC_NAME] Profile"));
			OnSucceeded.ExecuteIfBound(UpdatedInfo.GetValue());
		}));
}

#undef LOCTEXT_NAMESPACE

/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#pragma once

#include "CoreMinimal.h"
#include "Objects/ModioPublishUgcFilesParamsObject.h"
#include "Types/ModioModInfo.h"
#include "Types/ModioPublishUgcFilesTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class FModioEditor;
class IDetailsView;

/**
 * The form for uploading a new release of a UGC's files, used by the Publish UGC Files dialog. The files can be
 * published as the UGC's current release, or kept as a draft.
 */
class MODIOEDITOR_API SModioEditorPublishUgcFilesWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SModioEditorPublishUgcFilesWidget) : _EditorContext(nullptr), _Mode(EModioPublishUgcFilesMode::Files) {}
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	SLATE_ARGUMENT(EModioPublishUgcFilesMode, Mode)
	/** The UGC to upload files for, which must have a profile on mod.io. */
	SLATE_ARGUMENT(FModioModInfo, ModInfo)
	/** Values to prefill. Empty RootDirectory uses the Selected UGC's root directory when the form is built. */
	SLATE_ARGUMENT(FModioPublishUgcFilesOptions, Options)
	/** Whether the user is on the game's team, so can upload to locked platforms, or unset if unknown. */
	SLATE_ARGUMENT(TOptional<bool>, IsGameTeamMember)
	SLATE_EVENT(FOnModioPublishUgcFilesSubmitStarted, OnSubmitStarted)
	/** OnSubmitted and OnSubmitFailed are invoked even if the widget has been destroyed by then. */
	SLATE_EVENT(FOnModioPublishUgcFilesSubmitted, OnSubmitted)
	SLATE_EVENT(FOnModioPublishUgcFilesSubmitFailed, OnSubmitFailed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> MakeTermsWidget();
	void LoadTermsLinks();

	void Submit(bool bPublish);

	bool IsFormEnabled() const;
	bool CanSubmit() const;
	/** Reasons the form can't be submitted that aren't about its fields. */
	TArray<FText> GetBlockingReasons() const;
	FText GetSubmitToolTip(bool bPublish) const;
	FText GetFooterText() const;

	FModioEditor* EditorContext = nullptr;
	FModioModInfo ModInfo;
	/** The Selected UGC's root directory when the form was opened, which Options.RootDirectory may override. */
	FString SelectedRootDirectory;
	TStrongObjectPtr<UModioPublishUgcFilesParamsObject> Params;
	TSharedPtr<IDetailsView> DetailsView;

	FString TermsUrl;
	FString PrivacyUrl;

	FOnModioPublishUgcFilesSubmitStarted OnSubmitStarted;
	FOnModioPublishUgcFilesSubmitted OnSubmitted;
	FOnModioPublishUgcFilesSubmitFailed OnSubmitFailed;

	bool bIsSubmitting = false;
};

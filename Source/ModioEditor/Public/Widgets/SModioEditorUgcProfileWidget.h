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
#include "Objects/ModioUgcProfileParamsObject.h"
#include "Types/ModioUgcProfileTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class FModioEditor;
class IDetailsView;
struct FPropertyChangedEvent;

/**
 * The form for creating new UGC or editing a UGC's profile, used by the New UGC and Edit UGC Profile dialogs. Created
 * UGC becomes the Selected UGC.
 */
class MODIOEDITOR_API SModioEditorUgcProfileWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SModioEditorUgcProfileWidget) : _EditorContext(nullptr), _Mode(EModioUgcProfileFormMode::Create) {}
	SLATE_ARGUMENT(FModioEditor*, EditorContext)
	SLATE_ARGUMENT(EModioUgcProfileFormMode, Mode)
	/** The UGC to edit. Required in Edit mode. */
	SLATE_ARGUMENT(TOptional<FModioModInfo>, ModInfo)
	/** Values to prefill in Create mode. */
	SLATE_ARGUMENT(FModioCreateUgcProfileOptions, CreateOptions)
	SLATE_EVENT(FOnModioUgcProfileSubmitStarted, OnSubmitStarted)
	/** OnSubmitted and OnSubmitFailed are invoked even if the widget has been destroyed by then. */
	SLATE_EVENT(FOnModioUgcProfileSubmitted, OnSubmitted)
	SLATE_EVENT(FOnModioUgcProfileSubmitFailed, OnSubmitFailed)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void LoadCurrentListingImage();
	void OnFinishedChangingProperties(const FPropertyChangedEvent& PropertyChangedEvent);

	FReply OnSubmitClicked();
	void SubmitCreate();
	void SubmitEdit();

	bool IsFormEnabled() const;
	bool CanSubmit() const;
	FText GetSubmitButtonText() const;
	FText GetSubmitToolTip() const;
	FText GetFooterText() const;

	FModioEditor* EditorContext = nullptr;
	TStrongObjectPtr<UModioUgcProfileParamsObject> Params;
	TSharedPtr<IDetailsView> DetailsView;

	FOnModioUgcProfileSubmitStarted OnSubmitStarted;
	FOnModioUgcProfileSubmitted OnSubmitted;
	FOnModioUgcProfileSubmitFailed OnSubmitFailed;

	bool bIsSubmitting = false;
};

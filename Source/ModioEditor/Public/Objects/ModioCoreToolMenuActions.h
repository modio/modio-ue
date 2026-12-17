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
#include "ModioSubsystem.h"
#include "Objects/ModioToolMenuAction.h"
#include "Types/ModioEditorSelectedUgc.h"
#include "Types/ModioPublishUgcFilesTypes.h"
#include "Types/ModioUgcProfileTypes.h"
#include "ModioCoreToolMenuActions.generated.h"

/** Opens the log in dialog. Only available while logged out. */
UCLASS()
class MODIOEDITOR_API UModioLogInToolMenuAction : public UModioToolMenuAction
{
	GENERATED_BODY()

public:
	virtual bool CanExecute(FModioEditor* EditorContext) const override;
	virtual void Execute(FModioEditor* EditorContext) const override;

	/**
	 * @brief Opens the mod.io log in dialog, e.g. from your own editor tooling. If the user is already logged in, the
	 * dialog isn't opened and OnLoggedIn is invoked immediately.
	 * @param OnLoggedIn Invoked once the user has logged in and the dialog has closed. Not invoked if the dialog is
	 * closed without logging in, or if the dialog was already open.
	 */
	static void OpenLogInDialog(FOnErrorOnlyDelegateFast OnLoggedIn = FOnErrorOnlyDelegateFast());
};

/** Logs the current user out of mod.io. */
UCLASS()
class MODIOEDITOR_API UModioLogOutToolMenuAction : public UModioAuthenticatedToolMenuAction
{
	GENERATED_BODY()

public:
	virtual void Execute(FModioEditor* EditorContext) const override;
};

/** Shows who is logged in, or prompts to log in if the section offers it. */
UCLASS()
class MODIOEDITOR_API UModioAccountToolMenuFooter : public UModioToolMenuFooter
{
	GENERATED_BODY()

public:
	virtual TSharedPtr<SWidget> CreateWidget(FModioEditor* EditorContext,
											 const FModioToolMenuSection& Section) const override;
};

// OpenSelectUgcDialog(), OpenCreateUgcProfileDialog(), OpenEditUgcProfileDialog() and OpenPublishUgcFilesDialog() can
// also be called from your own editor tooling. They prompt the user to log in first if needed, and invoke OnClosed
// exactly once with the result, or unset if the dialog was cancelled. If the dialog is already open, it's brought to
// the front and OnClosed is invoked with its result.

/** Opens the Select UGC dialog. Only available while logged in. To select UGC directly, see FModioUgcContext. */
UCLASS()
class MODIOEDITOR_API UModioSelectUgcToolMenuAction : public UModioAuthenticatedToolMenuAction
{
	GENERATED_BODY()

public:
	virtual void Execute(FModioEditor* EditorContext) const override;

	/** @brief Opens the Select UGC dialog. @param OnClosed Invoked with the Selected UGC. */
	static void OpenSelectUgcDialog(FOnModioSelectUgcComplete OnClosed = FOnModioSelectUgcComplete());
};

/**
 * A submenu of the recently selected UGC, to select one again, and to clear them. Local UGC can be selected while
 * logged out, while UGC with a profile on mod.io needs the user to be logged in. To select recent UGC directly, see
 * FModioUgcContext::SelectRecentUgc(). UModioEditorSettings::MaxRecentUgc sets how many are listed.
 */
UCLASS()
class MODIOEDITOR_API UModioRecentUgcToolMenuAction : public UModioToolMenuAction
{
	GENERATED_BODY()

public:
	virtual bool HasSubMenu(FModioEditor* EditorContext) const override;
	virtual void FillSubMenu(FModioEditor* EditorContext, FMenuBuilder& MenuBuilder) const override;
};

/** Shows which UGC is selected, i.e. what the UGC tools act on. */
UCLASS()
class MODIOEDITOR_API UModioSelectedUgcToolMenuFooter : public UModioToolMenuFooter
{
	GENERATED_BODY()

public:
	virtual TSharedPtr<SWidget> CreateWidget(FModioEditor* EditorContext,
											 const FModioToolMenuSection& Section) const override;
};

/** Opens the New UGC dialog, prefilled from the Selected UGC if it's local UGC. Only available while logged in. */
UCLASS()
class MODIOEDITOR_API UModioCreateUgcProfileToolMenuAction : public UModioAuthenticatedToolMenuAction
{
	GENERATED_BODY()

public:
	virtual void Execute(FModioEditor* EditorContext) const override;

	/**
	 * @brief Opens the New UGC dialog. Created UGC becomes the Selected UGC.
	 * @param Options Values to prefill the form with.
	 * @param OnClosed Invoked with the created UGC's details.
	 */
	static void OpenCreateUgcProfileDialog(
		const FModioCreateUgcProfileOptions& Options = FModioCreateUgcProfileOptions(),
		FOnModioUgcProfileDialogClosed OnClosed = FOnModioUgcProfileDialogClosed());
};

/**
 * Opens the Edit UGC Profile dialog for the Selected UGC. Only available while logged in with UGC that has a profile on
 * mod.io selected.
 */
UCLASS()
class MODIOEDITOR_API UModioEditUgcProfileToolMenuAction : public UModioAuthenticatedToolMenuAction
{
	GENERATED_BODY()

public:
	virtual bool CanExecute(FModioEditor* EditorContext) const override;
	virtual void Execute(FModioEditor* EditorContext) const override;

	/**
	 * @brief Opens the Edit UGC Profile dialog for the Selected UGC, filled with its latest details from mod.io.
	 * @param OnClosed Invoked with the edited UGC's updated details.
	 */
	static void OpenEditUgcProfileDialog(FOnModioUgcProfileDialogClosed OnClosed = FOnModioUgcProfileDialogClosed());
};

/**
 * Opens the Publish UGC Files dialog for the Selected UGC. Only available while logged in. If no UGC with a profile on
 * mod.io is selected, the Select UGC dialog is opened first. To hide it, e.g. if you have your own publishing flow,
 * disable its entry in Project Settings > Plugins > mod.io Editor.
 */
UCLASS()
class MODIOEDITOR_API UModioPublishUgcFilesToolMenuAction : public UModioAuthenticatedToolMenuAction
{
	GENERATED_BODY()

public:
	virtual void Execute(FModioEditor* EditorContext) const override;

	/**
	 * @brief Opens the Publish UGC Files dialog for the Selected UGC, to upload its root directory's files as a new
	 * release, either published or kept as a draft. If no UGC with a profile on mod.io is selected, the Select UGC
	 * dialog is opened first.
	 * @param Options Values to prefill the form with, e.g. a directory of packaged files to upload instead of the
	 * Selected UGC's root directory.
	 * @param OnClosed Invoked with the published files' outcome, once they've been uploaded.
	 */
	static void OpenPublishUgcFilesDialog(
		const FModioPublishUgcFilesOptions& Options = FModioPublishUgcFilesOptions(),
		FOnModioPublishUgcFilesDialogClosed OnClosed = FOnModioPublishUgcFilesDialogClosed());
};

/** Base for cloud cooking tools, which are hidden if cloud cooking is disabled for this game. */
UCLASS(Abstract)
class MODIOEDITOR_API UModioCloudCookingToolMenuAction : public UModioAuthenticatedToolMenuAction
{
	GENERATED_BODY()

public:
	virtual bool IsVisible(FModioEditor* EditorContext) const override;
};

/**
 * Opens the Upload Source Files dialog for the Selected UGC, to upload its source files for cloud cooking. If no UGC
 * with a profile on mod.io is selected, the Select UGC dialog is opened first.
 */
UCLASS()
class MODIOEDITOR_API UModioPublishSourceFilesToolMenuAction : public UModioCloudCookingToolMenuAction
{
	GENERATED_BODY()

public:
	virtual bool CanExecute(FModioEditor* EditorContext) const override;
	virtual void Execute(FModioEditor* EditorContext) const override;

	/**
	 * @brief Opens the Upload Source Files dialog for the Selected UGC. If no UGC with a profile on mod.io is selected,
	 * the Select UGC dialog is opened first.
	 * @param OnClosed Invoked with the uploaded source files' outcome, once they've been uploaded.
	 */
	static void OpenPublishSourceFilesDialog(
		FOnModioPublishSourceFilesDialogClosed OnClosed = FOnModioPublishSourceFilesDialogClosed());
};

/**
 * Opens the Cloud Cooking Results dialog for the Selected UGC. If no UGC with a profile on mod.io is selected, the
 * Select UGC dialog is opened first.
 */
UCLASS()
class MODIOEDITOR_API UModioCloudCookingResultsToolMenuAction : public UModioCloudCookingToolMenuAction
{
	GENERATED_BODY()

public:
	virtual void Execute(FModioEditor* EditorContext) const override;

	/**
	 * @brief Opens the Cloud Cooking Results dialog for the Selected UGC, e.g. after uploading its source files. If no
	 * UGC with a profile on mod.io is selected, the Select UGC dialog is opened first.
	 */
	static void OpenCloudCookingResultsDialog();
};

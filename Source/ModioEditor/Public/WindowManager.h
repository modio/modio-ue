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
#include "PropertyEditorModule.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

const FName PROPERTY_EDITOR("PropertyEditor");

class SModioEditorWindowCompoundWidget;

/**
* @brief A manager class used to register classes for detail customization, to create a window client and to show folders and files selection dialog.
*/
class MODIOEDITOR_API WindowManager
{
public:

	static WindowManager& Get()
	{
		static WindowManager INSTANCE;
		return INSTANCE;
	}
	WindowManager(WindowManager const&) = delete;
	void operator=(WindowManager const&) = delete;

private:
	WindowManager() {}

   /** @brief Tracked windows keyed by window id. */
	TMap<FName, TSharedPtr<class SWindow>> Windows;

	/** @brief Tracked root widgets for standard mod.io windows keyed by window id. */
	TMap<FName, TSharedPtr<class SModioEditorWindowCompoundWidget>> RootWidgets;

	/** @brief Tracked editor contexts for standard mod.io windows keyed by window id. */
	TMap<FName, FModioEditor*> WindowEditorContexts;

	/** @brief Counter used to generate unique ids for anonymous windows. */
	int32 AnonymousWindowCounter = 0;

	TSharedPtr<class SWindow> OpenWindowInternal(bool bIsEditorWindow, FModioEditor* EditorContext, TSharedPtr<SWidget> Widget,
										 const FText& WindowTitle = FText::FromString("mod.io - Editor"),
										 const FName& WindowId = FName(TEXT("ModioEditorMainWindow")),
										 bool bAutosize = false, TOptional<FVector2D> ClientSize = TOptional<FVector2D>());

public:

    /** @brief Last opened standard mod.io root widget (kept for compatibility). */
	TSharedPtr<class SModioEditorWindowCompoundWidget> RootWidget;

    /** @brief Creates/opens a standard mod.io window that wraps content in SModioEditorWindowCompoundWidget. */
	TSharedPtr<class SWindow> OpenEditorWindow(FModioEditor* EditorContext,
                                       TSharedPtr<SWidget> Widget,
										 const FText& WindowTitle = FText::FromString("mod.io - Editor"),
											   const FName& WindowId = FName(TEXT("ModioEditorMainWindow")))
	{
		return OpenWindowInternal(true, EditorContext, Widget, WindowTitle, WindowId);
	}

	/** @brief Creates/opens a styled mod.io window with direct content (no standard wrapper). */
	TSharedPtr<class SWindow> OpenWindow(FModioEditor* EditorContext, TSharedPtr<SWidget> Widget,
										 const FText& WindowTitle = FText::FromString("mod.io - Window"),
										 const FName& WindowId = NAME_None)
	{
		return OpenWindowInternal(false, EditorContext, Widget, WindowTitle, WindowId);
	}

	/**
	 * @brief Creates/opens a compact mod.io dialog that sizes itself to its content (no standard wrapper).
	 * @param ClientSize If set, the dialog opens at this size instead, and can be resized.
	 * @param bShowModInfo Whether to show the Selected UGC and its root directory beneath the game's details.
	 */
	TSharedPtr<class SWindow> OpenDialogWindow(FModioEditor* EditorContext, TSharedPtr<SWidget> Widget,
											   const FText& WindowTitle = FText::FromString("mod.io - Dialog"),
											   const FName& WindowId = NAME_None,
											   TOptional<FVector2D> ClientSize = TOptional<FVector2D>(),
											   bool bShowModInfo = false);

	/** @brief Whether a tracked window with this id is currently open. */
	bool IsWindowOpen(const FName& WindowId) const;

	/** @brief Brings the main window to the front if it has been opened. */
	void BringWindowToFront(bool bForce = false);

	/** @brief Brings a specific tracked window to the front if it has been opened. */
	void BringWindowToFront(const FName& WindowId, bool bForce = false);

	/** @brief Brings the window that owns the provided widget to the front. */
	void BringOwningWindowToFront(const TSharedRef<SWidget>& Widget, bool bForce = false);

	/** @brief Gets the property editor module for detail customization. */
	FPropertyEditorModule& GetPropertyModule();

	/**
	 * @brief Opens a folder picker in DefaultPath, or else the last directory a picker was used in.
	 * @returns The chosen folder's absolute path, or an empty string if cancelled.
	 */
	FString OpenFolderDialog(const FString& Title, const FString& DefaultPath = FString());

	/** @brief Opens a file picker like OpenFolderDialog(). @returns The chosen files' absolute paths, if any. */
	TArray<FString> OpenFileDialog(const FString& Title, const FString& Filters, bool bAllowMultipleSelection = false,
								   const FString& DefaultPath = FString());

    /** @brief Closes the main window client. */
	void CloseWindow();

	/** @brief Closes a specific tracked window client by id. */
	void CloseWindow(const FName& WindowId);

	/** @brief Registers all classes in RegisterClassNames stored property for detail customization. */
	void RegisterObjectCustomizations();

	/** @brief Unregisters all classes in RegisterClassNames stored property from detail customization. */
	void UnregisterObjectCustomizations();

private:
   FName ResolveWindowId(const FName& RequestedWindowId);
	TSharedPtr<class SWindow> OpenTrackedWindow(const FName& ResolvedWindowId, TSharedRef<SWidget> ContentWidget,
												const FText& WindowTitle, bool bStandardWindow,
												FModioEditor* EditorContext = nullptr, bool bAutosize = false,
												TOptional<FVector2D> ClientSize = TOptional<FVector2D>());
	/** @brief Stops tracking Window under WindowId, unless the id has since been reused by another window. */
	void UntrackWindow(const FName& WindowId, const TSharedRef<class SWindow>& Window);
	TSharedPtr<class SWindow> GetWindowById(const FName& WindowId) const;
	TSharedPtr<class SWindow> GetDialogParentWindow() const;

	/** @brief Stored property to registered classes for detail customization. */
	TSet<FName> RegisteredClassNames;

	/** @brief Adds a class in RegisterClassNames for detail customization. */
	void RegisterCustomClassLayout(FName ClassName, FOnGetDetailCustomizationInstance DetailLayoutDelegate);
};
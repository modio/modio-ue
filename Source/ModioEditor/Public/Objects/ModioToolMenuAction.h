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
#include "UObject/Object.h"
#include "Widgets/SWidget.h"
#include "ModioToolMenuAction.generated.h"

class FMenuBuilder;
class FModioEditor;
struct FModioToolMenuSection;

/** The behaviour of an entry in the mod.io tool menu.
 *		Entries reference a class rather than binding delegates so they can be saved to config, letting developers
 *		remove or reorder tools in the project settings. Inherit from this and override Execute() and/or
 *		CreateWindowContent() to implement a new tool. Only the class default object is used, so actions are stateless.
 */
UCLASS(Abstract)
class MODIOEDITOR_API UModioToolMenuAction : public UObject
{
	GENERATED_BODY()

public:
	/** @brief If false, the entry is hidden, e.g. when the feature it uses is unavailable for this game. */
	virtual bool IsVisible(FModioEditor* EditorContext) const;

	/** @brief If false, the entry is shown greyed out, e.g. while the user is logged out. */
	virtual bool CanExecute(FModioEditor* EditorContext) const;

	/** @brief Runs the tool when its entry is selected. */
	virtual void Execute(FModioEditor* EditorContext) const;

	/** @brief If a widget is returned, it is opened in the mod.io editor window when the entry is selected. */
	virtual TSharedPtr<SWidget> CreateWindowContent(FModioEditor* EditorContext) const;

	/**
	 * @brief If true, the entry opens a submenu filled by FillSubMenu() instead of running Execute() and
	 * CreateWindowContent(). CanExecute() still decides whether the submenu can be opened.
	 */
	virtual bool HasSubMenu(FModioEditor* EditorContext) const;

	/** @brief Fills the entry's submenu each time it's opened, if HasSubMenu() is true. */
	virtual void FillSubMenu(FModioEditor* EditorContext, FMenuBuilder& MenuBuilder) const;

protected:
	static bool IsUserLoggedIn(const FModioEditor* EditorContext);
};

/** A tool menu action that is only available while the user is logged in to mod.io. */
UCLASS(Abstract)
class MODIOEDITOR_API UModioAuthenticatedToolMenuAction : public UModioToolMenuAction
{
	GENERATED_BODY()

public:
	virtual bool CanExecute(FModioEditor* EditorContext) const override;
};

/** A widget displayed beneath the entries of a tool menu section.
 *		Inherit from this and override CreateWidget() to implement a new footer.
 */
UCLASS(Abstract)
class MODIOEDITOR_API UModioToolMenuFooter : public UObject
{
	GENERATED_BODY()

public:
	/** @brief Creates the footer widget, or returns nullptr to show no footer. */
	virtual TSharedPtr<SWidget> CreateWidget(FModioEditor* EditorContext, const FModioToolMenuSection& Section) const;
};

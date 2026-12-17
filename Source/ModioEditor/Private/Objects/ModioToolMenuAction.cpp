/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Objects/ModioToolMenuAction.h"

#include "ModioEditor.h"
#include "ModioSubsystem.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioToolMenuAction)

bool UModioToolMenuAction::IsVisible(FModioEditor* EditorContext) const
{
	return true;
}

bool UModioToolMenuAction::CanExecute(FModioEditor* EditorContext) const
{
	return true;
}

void UModioToolMenuAction::Execute(FModioEditor* EditorContext) const {}

TSharedPtr<SWidget> UModioToolMenuAction::CreateWindowContent(FModioEditor* EditorContext) const
{
	return nullptr;
}

bool UModioToolMenuAction::HasSubMenu(FModioEditor* EditorContext) const
{
	return false;
}

void UModioToolMenuAction::FillSubMenu(FModioEditor* EditorContext, FMenuBuilder& MenuBuilder) const {}

bool UModioToolMenuAction::IsUserLoggedIn(const FModioEditor* EditorContext)
{
	return EditorContext && EditorContext->ModioSubsystem && EditorContext->ModioSubsystem->QueryUserProfile().IsSet();
}

bool UModioAuthenticatedToolMenuAction::CanExecute(FModioEditor* EditorContext) const
{
	return IsUserLoggedIn(EditorContext);
}

TSharedPtr<SWidget> UModioToolMenuFooter::CreateWidget(FModioEditor* EditorContext,
													   const FModioToolMenuSection& Section) const
{
	return nullptr;
}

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
#include "IDetailCustomization.h"
#include "Misc/Attribute.h"
#include "UObject/WeakObjectPtr.h"

class FModioEditor;
class UModioPublishUgcFilesParamsObject;

/** Lays out the Publish UGC Files form like the mod.io website, in the game's UGC terminology. */
class MODIOEDITOR_API FModioPublishUgcFilesDetails : public IDetailCustomization
{
public:
	/** @param IsEnabled Whether the fields can be edited, e.g. false while the files are being uploaded. */
	static TSharedRef<IDetailCustomization> MakeInstance(FModioEditor* EditorContext, TAttribute<bool> IsEnabled);

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	void AddPlatforms(IDetailLayoutBuilder& DetailBuilder);

	FModioEditor* EditorContext = nullptr;
	TAttribute<bool> IsEnabled;
	TWeakObjectPtr<UModioPublishUgcFilesParamsObject> Params;
};

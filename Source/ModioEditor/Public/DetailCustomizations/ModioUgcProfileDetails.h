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
#include "Types/ModioTagInfo.h"
#include "UObject/WeakObjectPtr.h"

class FModioEditor;
class SWidget;
struct FSlateBrush;
struct FSlateDynamicImageBrush;
class IDetailCategoryBuilder;
class IPropertyHandle;
class UModioUgcProfileParamsObject;

/** Lays out a UGC profile form like the mod.io website, in the game's UGC terminology. */
class MODIOEDITOR_API FModioUgcProfileDetails : public IDetailCustomization
{
public:
	/** @param IsEnabled Whether the fields can be edited, e.g. false while the profile is being submitted. */
	static TSharedRef<IDetailCustomization> MakeInstance(FModioEditor* EditorContext, TAttribute<bool> IsEnabled);

	virtual void CustomizeDetails(IDetailLayoutBuilder& DetailBuilder) override;

private:
	struct FTagCategoryRow
	{
		FModioTagInfo Category;
		/** The display name of each of the category's tags, in the same order as Category.TagGroupValues. */
		TArray<FText> DisplayNames;
		/** Options for categories that allow a single selection. Index 0 is "None". */
		TArray<TSharedPtr<FString>> ComboOptions;
	};

	/**
	 * Adds a property with a custom label and tooltip, and its error shown beneath its value.
	 * @param HintText Shown beneath the value while it isn't empty.
	 */
	void AddProperty(IDetailCategoryBuilder& Category, const TSharedRef<IPropertyHandle>& Property, const FText& Label,
					 const FText& ToolTip, TSharedPtr<SWidget> ValueWidget = nullptr,
					 TAttribute<FText> HintText = TAttribute<FText>(), bool bHintIsWarning = false);

	/** A text box that updates the field as it's typed in, so validation responds immediately. */
	TSharedRef<SWidget> MakeTextBox(FString UModioUgcProfileParamsObject::* Field, FName PropertyName,
									TAttribute<FText> HintText, bool bMultiLine = false);
	TSharedRef<SWidget> MakeListingImageWidget();
	void AddTagCategories(IDetailLayoutBuilder& DetailBuilder);
	TSharedRef<SWidget> MakeSingleSelectionTagWidget(TSharedRef<FTagCategoryRow> Row);
	TSharedRef<SWidget> MakeMultipleSelectionTagWidget(TSharedRef<FTagCategoryRow> Row);

	void BrowseForListingImage();
	const FSlateBrush* GetListingImageBrush() const;

	FModioEditor* EditorContext = nullptr;
	TAttribute<bool> IsEnabled;
	TWeakObjectPtr<UModioUgcProfileParamsObject> Params;
	TArray<TSharedRef<FTagCategoryRow>> TagCategoryRows;

	/** Mutable so it can follow the previewed image. */
	mutable TSharedPtr<FSlateDynamicImageBrush> ListingImageBrush;
};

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

#include "Containers/Array.h"
#include "Containers/UnrealString.h"
#include "Types/ModioTagInfo.h"

#include "ModioModTagInfo.generated.h"

/**
 * @docpublic
 * @brief Metadata about a group of tags that can be used for filtering mods
 * @deprecated 2026.7 Use [`FModioTagInfo`](#modiotaginfo) instead. The underlying SDK type `Modio::ModTagInfo` is now
 * an alias for `Modio::TagInfo`, which is used for both mod and collection tags. Unreal cannot express that alias, so
 * this struct is retained only so existing code continues to compile, nothing in the plugin produces it any more.
 * Convert between the two with the constructor below, the implicit conversion operator, or the
 * [`UModioModTagOptionsLibrary`](#umodiomodtagoptionslibrary) autocast nodes in Blueprint.
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioModTagInfo
{
	GENERATED_BODY()

	/**
	 * @docpublic
	 * @brief Raw unlocalized tag group name
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo|Unlocalized")
	FString TagGroupName;

	/**
	 * @docpublic
	 * @brief Valid raw unlocalized tag values this group contains
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo|Unlocalized")
	TArray<FString> TagGroupValues;

	/**
	 * @docpublic
	 * @brief Culture code -> localized tag category name mapping for all configured languages
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo|Localization Data")
	TMap<FString, FText> TagGroupNameLocalizationData; //-> TagGroupNameLocData

	/**
	 * @docpublic
	 * @brief Localization data for this tag category's values in all configured languages
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo|Localization Data")
	TArray<FModioModTagLocalizationData> TagGroupValueLocalizationData;

	/**
	 * @docpublic
	 * @brief True if multiple tags from the group can be used simultaneously
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo")
	bool bAllowMultipleSelection {};

	/**
	 * @docpublic
	 * @brief True if only visible by admins
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo")
	bool bHidden {};

	/**
	 * @docpublic
	 * @brief True if only editable by admins
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo")
	bool bLocked {};

	/**
	 * @docpublic
	 * @brief The culture code for the mod.io locale at the time the mod.io API returned this data
	 */
	UPROPERTY()
	FString Locale;

	/**
	 * @docpublic
	 * @brief Localized display string for this tag category and its values in the current mod.io locale set at the time
	 * this data was requested from the API
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "mod.io|ModTagInfo|Localized")
	FModioLocalizedTagCategory LocalizedTagCategoryDataCurrentLocale;

	/**
	 * @docpublic
	 * @brief Default constructor
	 */
	FModioModTagInfo() = default;

	/**
	 * @docpublic
	 * @brief Constructs a deprecated tag info from the tag info type that replaces it
	 * @param In The tag info to copy the fields from
	 */
	explicit FModioModTagInfo(const FModioTagInfo& In)
		: TagGroupName(In.TagGroupName),
		  TagGroupValues(In.TagGroupValues),
		  TagGroupNameLocalizationData(In.TagGroupNameLocalizationData),
		  TagGroupValueLocalizationData(In.TagGroupValueLocalizationData),
		  bAllowMultipleSelection(In.bAllowMultipleSelection),
		  bHidden(In.bHidden),
		  bLocked(In.bLocked),
		  Locale(In.Locale),
		  LocalizedTagCategoryDataCurrentLocale(In.LocalizedTagCategoryDataCurrentLocale)
	{}

	/**
	 * @docpublic
	 * @brief Implicit conversion to the tag info type that replaces this one, so that existing code holding a
	 * deprecated tag info can be passed to APIs expecting an [`FModioTagInfo`](#modiotaginfo)
	 */
	operator FModioTagInfo() const
	{
		FModioTagInfo Out;
		Out.TagGroupName = TagGroupName;
		Out.TagGroupValues = TagGroupValues;
		Out.TagGroupNameLocalizationData = TagGroupNameLocalizationData;
		Out.TagGroupValueLocalizationData = TagGroupValueLocalizationData;
		Out.bAllowMultipleSelection = bAllowMultipleSelection;
		Out.bHidden = bHidden;
		Out.bLocked = bLocked;
		Out.Locale = Locale;
		Out.LocalizedTagCategoryDataCurrentLocale = LocalizedTagCategoryDataCurrentLocale;
		return Out;
	}
};

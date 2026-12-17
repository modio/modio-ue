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

#include "Misc/DateTime.h"
#include "Types/ModioCommonTypes.h"
#include "Types/ModioLogo.h"
#include "Types/ModioUser.h"

#include "ModioGuideInfo.generated.h"

namespace Modio
{
	struct GuideInfo;
}

/**
 * @docpublic
 * @brief Metadata about a Guide
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioGuideInfo
{
	GENERATED_BODY()

	/**
	 * @docpublic
	 * @brief Unique Guide ID
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FModioGuideID GuideID;

	/**
	 * @docpublic
	 * @brief Associated Game ID
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FModioGameID GameID;

	/**
	 * @docpublic
	 * @brief Unix timestamp of date the Guide was registered
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FDateTime DateAdded;

	/**
	 * @docpublic
	 * @brief Unix timestamp of date the guide was updated
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FDateTime DateUpdated;

	/**
	 * @docpublic
	 * @brief Unix timestamp of date the guide was set live
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FDateTime DateLive;

	/**
	 * @docpublic
	 * @brief Contains media URLs to the logo for the guide
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FModioLogo Logo = {};


	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FModioUser GuideSubmittedBy = {};
	/**
	 * @docpublic
	 * @brief Name of the guide
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FString Name;

	/**
	 * @docpublic
	 * @brief URL for accessing the guide
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FString URL;

	/**
	 * @docpublic
	 * @brief Summary of the guide's content
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FString Summary;

	/**
	 * @docpublic
	 * @brief Description of the guide. Contains HTML.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "mod.io|GuideInfo")
	FString GuideDescription;




	friend struct FModioGuideInfo ToUnreal(const struct Modio::GuideInfo& In);
};

/**
 * @docpublic
 * @brief Strong type struct to store an optional GuideInfo parameter
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioOptionalGuideInfo
{
	GENERATED_BODY()

	/**
	 * @docpublic
	 * @brief Stored property to an optional GuideInfo
	 */
	TOptional<FModioGuideInfo> Internal;
};

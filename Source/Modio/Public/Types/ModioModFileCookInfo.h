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

#include "Types/ModioCommonTypes.h"
#include "Types/ModioGamePlatform.h"
#include "Types/ModioModFileCookMetadata.h"
#include "Types/ModioModFileCookLog.h"
#include "Types/ModioUnsigned64.h"

#include "ModioModFileCookInfo.generated.h"

namespace Modio
{
	struct ModFileCookInfo;
}

/**
 * @docpublic
 * @brief Enum Possible status as received from the server
 */
UENUM(BlueprintType)
enum class EModioModFileCookStatus : uint8
{
	Queued = 0 UMETA(DisplayName = "Queued"),
	Cooking = 1 UMETA(DisplayName = "Cooking"),
	Successful = 3 UMETA(DisplayName = "Successful"),
	Failed = 4 UMETA(DisplayName = "Failed"),
	ModerationPending = 5 UMETA(DisplayName = "Moderation Pending"),
	ModerationRejected = 6 UMETA(DisplayName = "Moderation Rejected")
};

/**
 * @docpublic
 * @brief Full mod file cook data including the platform it's cooked for, the current status and logs
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioModFileCookInfo
{
	GENERATED_BODY()

	/** 
	 * @docpublic
	 * @brief The UUID of a cook.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	FModioCookUuid CookUuid;

	/**
	 * @docpublic
	 * @brief Unique modfile id.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	FModioFileMetadataID Modfile;

	/**
	 * @docpublic
	 * @brief The platform being cooked for
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	TArray<FModioGamePlatform> Platform = {};

	/**
	 * @docpublic
	 * @brief The platform being cooked for
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	EModioModFileCookStatus Status = {};

	/**
	 * @docpublic
	 * @brief Unix timestamp the cook was started.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	FDateTime DateAdded;

	/**
	 * @docpublic
	 * @brief Unix timestamp the cook was last updated.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	FDateTime DateUpdated;

	/**
	 * @docpublic
	 * @brief The metadata of the cook.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	FModioModFileCookMetadata Metadata = {};

	/**
	 * @docpublic
	 * @brief The logs of the cook.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "ModFileCook")
	TArray<FModioModFileCookLog> Logs = {};

	/**
	 * @docpublic
	 * @brief Filename including extension.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "Profile")
	FString Filename;

	/**
	 * @docpublic
	 * @brief Size of the file in bytes.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "Profile")
	FModioUnsigned64 Filesize;

	/**
	 * @docpublic
	 * @brief Release version this file represents.
	 */
	UPROPERTY(BlueprintReadOnly, EditInstanceOnly, Category = "Profile")
	FString Version;

	friend struct FModioModFileCookInfo ToUnreal(const struct Modio::ModFileCookInfo& In);
};

/**
 * @docpublic
 * @brief Strong type struct to store an optional ModFileCook parameter
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioOptionalModFileCook
{
	GENERATED_BODY()

	/**
	 * @docpublic
	 * @brief Stored property to an optional ModFileCook
	 */
	TOptional<FModioModFileCookInfo> Internal;
};

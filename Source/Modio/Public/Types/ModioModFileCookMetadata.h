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

#include "Containers/UnrealString.h"
#include "Types/ModioUnsigned64.h"

#include "ModioModFileCookMetadata.generated.h"

/**
 * @docpublic
 * @brief Strong type struct to represent metadata information for a mod file cook
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioModFileCookMetadata
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Metadata")
	FModioUnsigned64 CookTimeSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "Metadata")
	FModioUnsigned64 DownloadTimeSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "Metadata")
	FModioUnsigned64 FileCompressionTimeSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "Metadata")
	FModioUnsigned64 FileDecompressionTimeSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "Metadata")
	FModioUnsigned64 TotalJobTimeSeconds;

	UPROPERTY(BlueprintReadOnly, Category = "Metadata")
	FModioUnsigned64 UploadTimeSeconds;
};
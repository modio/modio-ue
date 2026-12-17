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

#include "ModioModFileCookLog.generated.h"

/**
 * @docpublic
 * @brief Log level of mod file cook log entries
 */
UENUM(BlueprintType)
enum class EModioModFileCookLogSeverity : uint8
{
	Trace = 0 UMETA(DisplayName = "Trace"),
	Debug = 1 UMETA(DisplayName = "Debug"),
	Information = 2 UMETA(DisplayName = "Information"),
	Warning = 3 UMETA(DisplayName = "Warning"),
	Error = 4 UMETA(DisplayName = "Error"),
	Critical = 5 UMETA(DisplayName = "Critical"),
	None = 6 UMETA(DisplayName = "None"),
};

/**
 * @docpublic
 * @brief Strong type struct to represent information about mod file cook log entries
 */
USTRUCT(BlueprintType)
struct MODIO_API FModioModFileCookLog
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "ModFileCookLogEntry")
	bool bIsPrivate = false;

	UPROPERTY(BlueprintReadOnly, Category = "ModFileCookLogEntry")
	EModioModFileCookLogSeverity Level = EModioModFileCookLogSeverity::None;

	UPROPERTY(BlueprintReadOnly, Category = "ModFileCookLogEntry")
	FString Message;
};
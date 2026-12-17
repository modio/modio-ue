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
#include "Types/ModioErrorCode.h"
#include "Types/ModioModInfo.h"

/** Values to prefill the New UGC form with. Empty fields are prefilled from the plugin in RootDirectory, if any. */
struct MODIOEDITOR_API FModioCreateUgcProfileOptions
{
	/** The local directory containing the UGC's files. */
	FString RootDirectory;

	FString Name;

	FString Summary;
};

/**
 * Invoked exactly once when a New UGC or Edit UGC Profile dialog finishes.
 * @param ModInfo The created or edited UGC's details, or unset if nothing was created or changed.
 */
DECLARE_DELEGATE_OneParam(FOnModioUgcProfileDialogClosed, const TOptional<FModioModInfo>& /*ModInfo*/);

/** Invoked when a UGC profile form starts submitting to mod.io. */
DECLARE_DELEGATE(FOnModioUgcProfileSubmitStarted);

/** Invoked when a UGC profile has been created or edited, with the UGC's updated details. */
DECLARE_DELEGATE_OneParam(FOnModioUgcProfileSubmitted, const FModioModInfo& /*ModInfo*/);

/** Invoked when creating or editing a UGC profile fails. The form keeps its values to try again. */
DECLARE_DELEGATE_OneParam(FOnModioUgcProfileSubmitFailed, const FModioErrorCode& /*ErrorCode*/);

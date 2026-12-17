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
#include "Internal/Convert/FileMetadata.h"
#include "Internal/Convert/Metadata.h"
#include "Internal/Convert/ModMonetizationSKU.h"
#include "Internal/Convert/ModStats.h"
#include "Internal/Convert/ModTag.h"
#include "Internal/Convert/URLList.h"
#include "Internal/Convert/User.h"
#include "Internal/ModioConvert.h"
#include "ModioSDK.h"
#include "Types/ModioModFileCookInfo.h"
#include "Types/ModioUnsigned64.h"

MODIO_BEGIN_CONVERT_SWITCHES
FORCEINLINE EModioModFileCookStatus ToUnreal(const Modio::ModFileCookStatus& In)
{
	switch (In)
	{
		case Modio::ModFileCookStatus::Queued:
			return EModioModFileCookStatus::Queued;
		case Modio::ModFileCookStatus::Cooking:
			return EModioModFileCookStatus::Cooking;
		case Modio::ModFileCookStatus::Successful:
			return EModioModFileCookStatus::Successful;
		case Modio::ModFileCookStatus::Failed:
			return EModioModFileCookStatus::Failed;
		case Modio::ModFileCookStatus::ModerationPending:
			return EModioModFileCookStatus::ModerationPending;
		case Modio::ModFileCookStatus::ModerationRejected:
			return EModioModFileCookStatus::ModerationRejected;
	}
	checkf(false, TEXT("Missed a case in ToUnreal(const Modio::ModFileCookStatus& In)"));
	return EModioModFileCookStatus::Queued;
}

FORCEINLINE EModioModFileCookLogSeverity ToUnreal(const Modio::ModFileCookLogSeverity& In)
{
	switch (In)
	{
		case Modio::ModFileCookLogSeverity::Trace:
			return EModioModFileCookLogSeverity::Trace;
		case Modio::ModFileCookLogSeverity::Debug:
			return EModioModFileCookLogSeverity::Debug;
		case Modio::ModFileCookLogSeverity::Information:
			return EModioModFileCookLogSeverity::Information;
		case Modio::ModFileCookLogSeverity::Warning:
			return EModioModFileCookLogSeverity::Warning;
		case Modio::ModFileCookLogSeverity::Error:
			return EModioModFileCookLogSeverity::Error;
		case Modio::ModFileCookLogSeverity::Critical:
			return EModioModFileCookLogSeverity::Critical;
		case Modio::ModFileCookLogSeverity::None:
			return EModioModFileCookLogSeverity::None;
	}
	checkf(false, TEXT("Missed a case in ToUnreal(const Modio::ModFileCookLogSeverity& In)"));
	return EModioModFileCookLogSeverity::None;
}
MODIO_END_CONVERT_SWITCHES

FORCEINLINE FModioModFileCookInfo ToUnreal(const Modio::ModFileCookInfo& In)
{
	FModioModFileCookInfo Out;
	Out.CookUuid = ToUnreal(In.CookUuid);
	Out.Modfile = ToUnreal(In.Modfile);
	Out.Platform = ToUnreal<FModioGamePlatform>(In.Platform);
	Out.Status = ToUnreal(In.Status);
	Out.DateAdded = ToUnrealDateTime(In.DateAdded);
	Out.DateUpdated = ToUnrealDateTime(In.DateUpdated);
	Out.Metadata = ToUnreal(In.Metadata);
	Out.Logs = ToUnreal<FModioModFileCookLog>(In.Logs);
	Out.Filename = ToUnreal(In.Filename);
	Out.Filesize = FModioUnsigned64(In.Filesize);
	Out.Version = ToUnreal(In.Version);

	return Out;
}

FORCEINLINE FModioModFileCookLog ToUnreal(const Modio::ModFileCookLog& In)
{
	FModioModFileCookLog Out;
	Out.bIsPrivate = In.IsPrivate;
	Out.Level = ToUnreal(In.Level);
	Out.Message = ToUnreal(In.Message);
	return Out;
}

FORCEINLINE FModioModFileCookMetadata ToUnreal(const Modio::ModFileCookMetadata& In)
{
	FModioModFileCookMetadata Out;
	Out.CookTimeSeconds = static_cast<FModioUnsigned64>(In.CookTimeSeconds);
	Out.DownloadTimeSeconds = static_cast<FModioUnsigned64>(In.DownloadTimeSeconds);
	Out.FileCompressionTimeSeconds = static_cast<FModioUnsigned64>(In.FileCompressionTimeSeconds);
	Out.FileDecompressionTimeSeconds = static_cast<FModioUnsigned64>(In.FileDecompressionTimeSeconds);
	Out.TotalJobTimeSeconds = static_cast<FModioUnsigned64>(In.TotalJobTimeSeconds);
	Out.UploadTimeSeconds = static_cast<FModioUnsigned64>(In.UploadTimeSeconds);

	return Out;
}
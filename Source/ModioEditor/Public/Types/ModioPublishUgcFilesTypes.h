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
#include "Types/ModioCommonTypes.h"
#include "Types/ModioErrorCode.h"
#include "Types/ModioModInfo.h"

/** What the Publish UGC Files form uploads. */
enum class EModioPublishUgcFilesMode : uint8
{
	Files,
	SourceFiles
};

/**
 * Values to prefill the Publish UGC Files form with, e.g. from your own tooling that has just packaged the UGC. Empty
 * fields use the Selected UGC's values.
 */
struct MODIOEDITOR_API FModioPublishUgcFilesOptions
{
	/** The local directory whose files are uploaded. Empty uses the Selected UGC's root directory. */
	FString RootDirectory;

	/** The platforms to preselect. Ignored unless the game has per-platform files, and filtered to its platforms. */
	TArray<EModioModfilePlatform> Platforms;

	FString Version;

	FString Changelog;

	FString MetadataBlob;
};

/** The outcome of publishing UGC files. */
struct MODIOEDITOR_API FModioPublishUgcFilesResult
{
	/**
	 * The UGC's details after publishing, including its new release and its visibility if it was made public. If they
	 * couldn't be retrieved from mod.io, these are its details from before publishing.
	 */
	FModioModInfo ModInfo;

	/** True if the files were published as the UGC's active release, false if they were kept as a draft. */
	bool bPublished = false;
};

/**
 * Invoked exactly once when a Publish UGC Files dialog finishes.
 * @param Result The published files' outcome, or unset if nothing was published.
 */
DECLARE_DELEGATE_OneParam(FOnModioPublishUgcFilesDialogClosed, const TOptional<FModioPublishUgcFilesResult>& /*Result*/);

/** Invoked when the Publish UGC Files form starts uploading. */
DECLARE_DELEGATE(FOnModioPublishUgcFilesSubmitStarted);

/** Invoked when UGC files have been uploaded, and the UGC made public if requested. */
DECLARE_DELEGATE_OneParam(FOnModioPublishUgcFilesSubmitted, const FModioPublishUgcFilesResult& /*Result*/);

/** Invoked when publishing UGC files fails. The form keeps its values to try again. */
DECLARE_DELEGATE_OneParam(FOnModioPublishUgcFilesSubmitFailed, const FModioErrorCode& /*ErrorCode*/);

/** The outcome of uploading UGC source files for cloud cooking. */
struct MODIOEDITOR_API FModioPublishSourceFilesResult
{
	/**
	 * The UGC's details after uploading. If they couldn't be retrieved from mod.io, these are its details from before
	 * uploading.
	 */
	FModioModInfo ModInfo;
};

/**
 * Invoked exactly once when an Upload Source Files dialog finishes.
 * @param Result The uploaded source files' outcome, or unset if nothing was uploaded.
 */
DECLARE_DELEGATE_OneParam(FOnModioPublishSourceFilesDialogClosed,
						  const TOptional<FModioPublishSourceFilesResult>& /*Result*/);

/** Invoked when the Upload Source Files form starts uploading. */
DECLARE_DELEGATE(FOnModioPublishSourceFilesSubmitStarted);

/** Invoked when UGC source files have been uploaded. */
DECLARE_DELEGATE_OneParam(FOnModioPublishSourceFilesSubmitted, const FModioPublishSourceFilesResult& /*Result*/);

/** Invoked when uploading UGC source files fails. The form keeps its values to try again. */
DECLARE_DELEGATE_OneParam(FOnModioPublishSourceFilesSubmitFailed, const FModioErrorCode& /*ErrorCode*/);

/**
 * Invoked once when an upload of UGC files started by FModioEditor::SubmitUgcFilesAsync finishes.
 * @param ErrorCode Empty if it succeeded.
 * @param ModInfo The UGC's latest details if it succeeded, e.g. with its new release and its visibility changed, or
 * its details from before the upload if they couldn't be retrieved from mod.io.
 */
DECLARE_DELEGATE_TwoParams(FOnModioUgcFilesSubmitted, FModioErrorCode /*ErrorCode*/,
						   const TOptional<FModioModInfo>& /*ModInfo*/);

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

#include "Async/Future.h"
#include "CoreMinimal.h"
#include "Types/ModioCommonTypes.h"
#include "Types/ModioCreateModFileParams.h"
#include "Types/ModioCreateSourceFileParams.h"
#include "Types/ModioGameInfo.h"
#include "Types/ModioPublishUgcFilesTypes.h"
#include "UObject/Object.h"

#include "ModioPublishUgcFilesParamsObject.generated.h"

/**
 * The fields of a new UGC file, with the mod.io website's requirements. Edited by the Publish UGC Files form, which
 * FModioPublishUgcFilesDetails lays out.
 */
UCLASS(Transient)
class MODIOEDITOR_API UModioPublishUgcFilesParamsObject : public UObject
{
	GENERATED_BODY()

public:
	/** The largest zip mod.io accepts, through its multipart uploads. */
	static constexpr int32 MaxSizeGigabytes = 20;
	static constexpr int64 MaxSizeBytes = int64(MaxSizeGigabytes) * 1024 * 1024 * 1024;

	/** The local directory whose files are zipped and uploaded. Comes from the Selected UGC, so isn't edited here. */
	UPROPERTY()
	FString RootDirectory;

	UPROPERTY(EditAnywhere, Category = "Basics")
	FString Version;

	UPROPERTY(EditAnywhere, Category = "Basics", meta = (MultiLine = true))
	FString Changelog;

	UPROPERTY(EditAnywhere, Category = "Basics", meta = (MultiLine = true))
	FString MetadataBlob;

	/** The platforms the files are for. Only submitted if the game has per-platform files. */
	UPROPERTY(EditAnywhere, Category = "Platforms")
	TArray<EModioModfilePlatform> Platforms;

	UPROPERTY()
	bool bAgreedToTerms = false;

	/**
	 * @brief Prefills the form, and starts measuring the root directory's files.
	 * @param bInIsGameTeamMember Whether the user is on the game's team, so can upload to locked platforms, or unset if
	 * that couldn't be determined.
	 * @param InMode Whether the files are UGC files, or source files for cloud cooking.
	 */
	void Initialize(const FModioGameInfo& InGameInfo, const FModioPublishUgcFilesOptions& Options,
					TOptional<bool> bInIsGameTeamMember,
					EModioPublishUgcFilesMode InMode = EModioPublishUgcFilesMode::Files);

	/** @brief Whether the files are source files for cloud cooking. */
	bool IsSourceFilesMode() const
	{ return Mode == EModioPublishUgcFilesMode::SourceFiles; }

	/** @brief Whether the user is on the game's team, or unset if that couldn't be determined. */
	TOptional<bool> IsGameTeamMember() const
	{ return bIsGameTeamMember; }

	/**
	 * @brief Whether the game accepts files for specific platforms, so Creators must choose which. Source files always
	 * need the platforms to cook for.
	 */
	bool HasPerPlatformFiles() const
	{ return IsSourceFilesMode() || GameInfo.PlatformSupport.Num() > 0; }

	/**
	 * @brief The platforms the user can submit files for. Locked platforms are only included if the user is on the
	 * game's team, or if that couldn't be determined, in which case uploading to them may fail. For source files, all
	 * the game's platforms, as cloud cooking can produce files for any of them.
	 */
	TArray<EModioModfilePlatform> GetPlatformOptions() const;

	/** @brief Whether only the game's team can upload files for a platform. */
	bool IsPlatformLocked(EModioModfilePlatform Platform) const;

	/** @brief Whether files for a platform need a moderator's approval before they're live on it. */
	bool IsPlatformModerated(EModioModfilePlatform Platform) const;

	bool IsPlatformSelected(EModioModfilePlatform Platform) const
	{ return Platforms.Contains(Platform); }

	void SetPlatformSelected(EModioModfilePlatform Platform, bool bSelected);

	/** @brief Whether the root directory's files are still being measured, so it can't be validated yet. */
	bool IsMeasuringRootDirectory() const;

	/** @brief The total size of the root directory's files, or unset while they're being measured. */
	TOptional<int64> GetRootDirectorySize() const;

	/** @brief A problem with the root directory that may make the upload fail, but doesn't block it, or empty. */
	FText GetRootDirectoryWarning() const;

	/** @brief Why a field is invalid, or empty if it's valid. */
	FText GetFieldError(FName PropertyName) const;

	void MarkFieldTouched(FName PropertyName)
	{ TouchedFields.Add(PropertyName); }

	/** @brief Whether to show a field's error: always for the root directory, otherwise once it's been edited. */
	bool ShouldShowFieldError(FName PropertyName) const;

	/** @brief Every reason the form can't be submitted. */
	TArray<FText> GetErrors() const;

	bool CanSubmit() const
	{ return !IsMeasuringRootDirectory() && GetErrors().Num() == 0; }

	/**
	 * @param bSetAsActiveRelease True to publish the files as the UGC's current release, false to keep them as a
	 * draft that players don't receive.
	 */
	FModioCreateModFileParams ToCreateModFileParams(bool bSetAsActiveRelease) const;

	FModioCreateSourceFileParams ToCreateSourceFileParams() const;

private:
	struct FDirectoryMeasurement
	{
		int64 TotalBytes = 0;
		int32 FileCount = 0;
	};

	void MeasureRootDirectory();

	FModioGameInfo GameInfo;
	TOptional<bool> bIsGameTeamMember;
	EModioPublishUgcFilesMode Mode = EModioPublishUgcFilesMode::Files;
	TSet<FName> TouchedFields;

	/** Measured off the game thread, as a UGC's files can be large. */
	TFuture<FDirectoryMeasurement> RootDirectoryMeasurement;
};

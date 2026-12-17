/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Objects/ModioPublishUgcFilesParamsObject.h"

#include "Async/Async.h"
#include "GenericPlatform/GenericPlatformFile.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/Paths.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioPublishUgcFilesParamsObject)

#define LOCTEXT_NAMESPACE "ModioPublishUgcFilesParams"

void UModioPublishUgcFilesParamsObject::Initialize(const FModioGameInfo& InGameInfo,
												   const FModioPublishUgcFilesOptions& Options,
												   TOptional<bool> bInIsGameTeamMember, EModioPublishUgcFilesMode InMode)
{
	GameInfo = InGameInfo;
	bIsGameTeamMember = bInIsGameTeamMember;
	Mode = InMode;
	TouchedFields.Reset();
	RootDirectory = Options.RootDirectory.IsEmpty() ? FString() : FPaths::ConvertRelativePathToFull(Options.RootDirectory);
	Version = Options.Version;
	Changelog = Options.Changelog;
	MetadataBlob = Options.MetadataBlob;
	bAgreedToTerms = false;

	Platforms.Reset();
	const TArray<EModioModfilePlatform> PlatformOptions = GetPlatformOptions();
	for (EModioModfilePlatform Platform : Options.Platforms)
	{
		if (PlatformOptions.Contains(Platform))
		{
			Platforms.AddUnique(Platform);
		}
	}
	// With only one option there's nothing to choose
	if (Platforms.Num() == 0 && PlatformOptions.Num() == 1)
	{
		Platforms.Add(PlatformOptions[0]);
	}

	MeasureRootDirectory();
}

TArray<EModioModfilePlatform> UModioPublishUgcFilesParamsObject::GetPlatformOptions() const
{
	// Only the game's team can upload to locked platforms. If it's unknown whether the user is on the team, they're
	// offered, and mod.io rejects the upload if they can't use them
	const bool bCanUseLockedPlatforms = bIsGameTeamMember.Get(true);
	TArray<EModioModfilePlatform> Options;
	for (const FModioGamePlatform& GamePlatform : GameInfo.PlatformSupport)
	{
		if (IsSourceFilesMode() || !GamePlatform.Locked || bCanUseLockedPlatforms)
		{
			Options.AddUnique(GamePlatform.Platform);
		}
	}
	return Options;
}

bool UModioPublishUgcFilesParamsObject::IsPlatformLocked(EModioModfilePlatform Platform) const
{
	return GameInfo.PlatformSupport.ContainsByPredicate([Platform](const FModioGamePlatform& GamePlatform) {
		return GamePlatform.Platform == Platform && GamePlatform.Locked;
	});
}

bool UModioPublishUgcFilesParamsObject::IsPlatformModerated(EModioModfilePlatform Platform) const
{
	return GameInfo.PlatformSupport.ContainsByPredicate([Platform](const FModioGamePlatform& GamePlatform) {
		return GamePlatform.Platform == Platform && GamePlatform.Moderated;
	});
}

void UModioPublishUgcFilesParamsObject::SetPlatformSelected(EModioModfilePlatform Platform, bool bSelected)
{
	if (bSelected)
	{
		Platforms.AddUnique(Platform);
	}
	else
	{
		Platforms.Remove(Platform);
	}
	MarkFieldTouched(GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, Platforms));
}

void UModioPublishUgcFilesParamsObject::MeasureRootDirectory()
{
	const FString Directory = RootDirectory;
	if (Directory.IsEmpty() || !FPaths::DirectoryExists(Directory))
	{
		RootDirectoryMeasurement = TFuture<FDirectoryMeasurement>();
		return;
	}

	RootDirectoryMeasurement = Async(EAsyncExecution::ThreadPool, [Directory]() {
		FDirectoryMeasurement Measurement;
		FPlatformFileManager::Get().GetPlatformFile().IterateDirectoryStatRecursively(
			*Directory, [&Measurement](const TCHAR*, const FFileStatData& StatData) {
				if (!StatData.bIsDirectory)
				{
					Measurement.TotalBytes += FMath::Max<int64>(StatData.FileSize, 0);
					++Measurement.FileCount;
				}
				return true;
			});
		return Measurement;
	});
}

bool UModioPublishUgcFilesParamsObject::IsMeasuringRootDirectory() const
{ return RootDirectoryMeasurement.IsValid() && !RootDirectoryMeasurement.IsReady(); }

TOptional<int64> UModioPublishUgcFilesParamsObject::GetRootDirectorySize() const
{
	if (!RootDirectoryMeasurement.IsValid() || !RootDirectoryMeasurement.IsReady())
	{
		return {};
	}
	return RootDirectoryMeasurement.Get().TotalBytes;
}

FText UModioPublishUgcFilesParamsObject::GetFieldError(FName PropertyName) const
{
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, RootDirectory))
	{
		if (RootDirectory.IsEmpty())
		{
			return LOCTEXT("RootDirectoryRequired", "A root directory is required.");
		}
		if (!FPaths::DirectoryExists(RootDirectory))
		{
			return LOCTEXT("RootDirectoryMissing", "The root directory doesn't exist.");
		}
		if (RootDirectoryMeasurement.IsValid() && RootDirectoryMeasurement.IsReady() &&
			RootDirectoryMeasurement.Get().FileCount == 0)
		{
			return LOCTEXT("RootDirectoryEmpty", "The root directory doesn't contain any files.");
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, Platforms))
	{
		if (HasPerPlatformFiles())
		{
			if (GetPlatformOptions().Num() == 0)
			{
				return IsSourceFilesMode()
						   ? LOCTEXT("NoCookPlatformsAvailable", "The game doesn't support any platforms to cook for.")
						   : LOCTEXT("NoPlatformsAvailable",
									 "The game's platforms are all locked, so only the game's team can upload files.");
			}
			if (Platforms.Num() == 0)
			{
				return LOCTEXT("PlatformsRequired", "Select at least one platform.");
			}
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, bAgreedToTerms))
	{
		if (!bAgreedToTerms)
		{
			return LOCTEXT("TermsRequired", "Agree to the terms and privacy policy.");
		}
	}

	return FText::GetEmpty();
}

FText UModioPublishUgcFilesParamsObject::GetRootDirectoryWarning() const
{
	// Only the zip's size is limited, which can't be known until the files are zipped, so this doesn't block uploading
	const TOptional<int64> Size = GetRootDirectorySize();
	if (Size.IsSet() && Size.GetValue() > MaxSizeBytes)
	{
		return FText::Format(LOCTEXT("RootDirectoryLarge",
									 "The root directory's files are {0} before zipping. The upload will fail if they're "
									 "still over {1} GB once zipped."),
							 FText::AsMemory(Size.GetValue()), FText::AsNumber(MaxSizeGigabytes));
	}
	return FText::GetEmpty();
}

bool UModioPublishUgcFilesParamsObject::ShouldShowFieldError(FName PropertyName) const
{
	return PropertyName == GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, RootDirectory) ||
		   TouchedFields.Contains(PropertyName);
}

TArray<FText> UModioPublishUgcFilesParamsObject::GetErrors() const
{
	static const FName ValidatedProperties[] = {
		GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, RootDirectory),
		GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, Platforms),
		GET_MEMBER_NAME_CHECKED(UModioPublishUgcFilesParamsObject, bAgreedToTerms)};

	TArray<FText> Errors;
	for (const FName& PropertyName : ValidatedProperties)
	{
		FText Error = GetFieldError(PropertyName);
		if (!Error.IsEmpty())
		{
			Errors.Add(MoveTemp(Error));
		}
	}
	return Errors;
}

FModioCreateModFileParams UModioPublishUgcFilesParamsObject::ToCreateModFileParams(bool bSetAsActiveRelease) const
{
	FModioCreateModFileParams Params;
	Params.PathToModRootDirectory = RootDirectory;
	Params.bSetAsActiveRelease = bSetAsActiveRelease;

	// Whitespace at either end isn't submitted, and empty fields are left for mod.io to default
	auto SetIfNotEmpty = [](TOptional<FString>& Field, const FString& Value) {
		const FString Trimmed = Value.TrimStartAndEnd();
		if (!Trimmed.IsEmpty())
		{
			Field = Trimmed;
		}
	};
	SetIfNotEmpty(Params.VersionString, Version);
	SetIfNotEmpty(Params.Changelog, Changelog);
	SetIfNotEmpty(Params.MetadataBlob, MetadataBlob);

	// Platforms can only be selected if the game has per-platform files, as other games reject them
	if (Platforms.Num() > 0)
	{
		Params.ModfilePlatforms = Platforms;
	}
	return Params;
}

FModioCreateSourceFileParams UModioPublishUgcFilesParamsObject::ToCreateSourceFileParams() const
{
	const FModioCreateModFileParams FileParams = ToCreateModFileParams(false);
	FModioCreateSourceFileParams Params;
	Params.PathToModRootDirectory = FileParams.PathToModRootDirectory;
	Params.VersionString = FileParams.VersionString;
	Params.Changelog = FileParams.Changelog;
	Params.MetadataBlob = FileParams.MetadataBlob;
	Params.ModfilePlatforms = FileParams.ModfilePlatforms;
	return Params;
}

#undef LOCTEXT_NAMESPACE

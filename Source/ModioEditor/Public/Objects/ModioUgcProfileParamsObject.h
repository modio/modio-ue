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
#include "Engine/EngineTypes.h"
#include "Types/ModioCreateModParams.h"
#include "Types/ModioEditModParams.h"
#include "Types/ModioGameInfo.h"
#include "Types/ModioModInfo.h"
#include "Types/ModioUgcProfileTypes.h"
#include "UObject/Object.h"

#include "ModioUgcProfileParamsObject.generated.h"

/** Whether a UGC profile form creates new UGC or edits the Selected UGC. */
UENUM()
enum class EModioUgcProfileFormMode : uint8
{
	Create,
	Edit
};

/**
 * The fields of a UGC profile, with the mod.io website's requirements. Edited by the New UGC and Edit UGC Profile
 * forms, which FModioUgcProfileDetails lays out.
 */
UCLASS(Transient)
class MODIOEDITOR_API UModioUgcProfileParamsObject : public UObject
{
	GENERATED_BODY()

public:
	/** The limits mod.io enforces for UGC profiles. */
	static constexpr int32 SummaryMinLength = 10;
	static constexpr int32 SummaryMaxLength = 250;
	static constexpr int32 ListingImageMaxMegabytes = 8;
	static constexpr int64 ListingImageMaxBytes = int64(ListingImageMaxMegabytes) * 1024 * 1024;
	static constexpr int32 ListingImageMinWidth = 512;
	static constexpr int32 ListingImageMinHeight = 288;

	/** The listing image file extensions mod.io accepts. */
	static const TArray<FString> ListingImageExtensions;

	/** The local directory containing the UGC's files. */
	UPROPERTY(EditAnywhere, Category = "Directory")
	FDirectoryPath RootDirectory;

	UPROPERTY(EditAnywhere, Category = "Details")
	FString Name;

	UPROPERTY(EditAnywhere, Category = "Details", meta = (MultiLine = true))
	FString Summary;

	/** The image to upload as the UGC's logo. When editing, empty keeps the current logo. */
	UPROPERTY(EditAnywhere, Category = "Details")
	FFilePath ListingImage;

	UPROPERTY(EditAnywhere, Category = "Details", meta = (MultiLine = true))
	FString Description;

	UPROPERTY(EditAnywhere, Category = "Links")
	FString Homepage;

	/** The UGC's address on mod.io, e.g. https://mod.io/g/game/m/my-ugc. Only its last part is submitted. */
	UPROPERTY(EditAnywhere, Category = "Links")
	FString ProfileUrl;

	UPROPERTY(EditAnywhere, Category = "Settings")
	EModioObjectVisibilityFlags Visibility = EModioObjectVisibilityFlags::Public;

	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bAllowComments = true;

	UPROPERTY(EditAnywhere, Category = "Settings")
	bool bAllowDependencies = true;

	UPROPERTY(EditAnywhere, Category = "Mature Content",
			  meta = (Bitmask, BitmaskEnum = "/Script/Modio.EModioMaturityFlags"))
	int32 MatureContent = 0;

	/** The selected tags, including those in hidden and locked categories. */
	UPROPERTY()
	TArray<FString> Tags;

	/** The downloaded image of the current logo when editing, previewed until a replacement is chosen. */
	FString CurrentLogoPath;

	void InitializeForCreate(const FModioGameInfo& InGameInfo, const FModioCreateUgcProfileOptions& Options);
	void InitializeForEdit(const FModioGameInfo& InGameInfo, const FModioModInfo& InModInfo);

	/** @brief Fills an empty name and summary from the plugin in RootDirectory, if there is one. */
	void PrefillFromRootDirectory();

	EModioUgcProfileFormMode GetMode() const
	{ return Mode; }

	/** @brief The UGC being edited. Only set in Edit mode. */
	const TOptional<FModioModInfo>& GetModInfo() const
	{ return OriginalModInfo; }

	bool IsMatureContentAvailable() const;

	/** @brief The tag categories Creators can choose from, i.e. not hidden or locked. */
	TArray<const FModioTagInfo*> GetEditableTagCategories() const;

	/** @brief The last part of ProfileUrl, which is the part mod.io lets Creators choose. */
	FString GetProfileUrlName() const
	{ return ExtractProfileUrlName(ProfileUrl.TrimStartAndEnd()); }

	/** @brief Selects or deselects a tag, deselecting the rest of its category if it only allows one selection. */
	void SetTagSelected(const FModioTagInfo& Category, const FString& Tag, bool bSelected);

	/** @brief The selected tag in a category, or an empty string if none is selected. */
	FString GetSelectedTag(const FModioTagInfo& Category) const;

	bool IsTagSelected(const FString& Tag) const
	{ return Tags.Contains(Tag); }

	/** @brief Reads the size of the image at ListingImage, which must be called after it changes. */
	void RefreshListingImage();

	/** @brief The size of the image at ListingImage, or zero if it couldn't be read. */
	FIntPoint GetListingImageSize() const
	{ return ListingImageSize; }

	void ClearListingImage();

	static FText GetListingImageRequirementsText();

	/** @brief Whether the current description has formatting from the website, which is lost if it's edited here. */
	bool HasFormattedDescription() const
	{ return bOriginalDescriptionFormatted; }

	bool HasDescriptionChanged() const
	{ return Description != OriginalDescription; }

	bool HasHomepageChanged() const
	{ return Homepage.TrimStartAndEnd() != OriginalHomepage; }

	/** @brief Why a field is invalid, or empty if it's valid. */
	FText GetFieldError(FName PropertyName) const;

	void MarkFieldTouched(FName PropertyName)
	{ TouchedFields.Add(PropertyName); }

	/** @brief Whether to show a field's error: once it's been edited, or always when editing existing UGC. */
	bool ShouldShowFieldError(FName PropertyName) const
	{ return Mode == EModioUgcProfileFormMode::Edit || TouchedFields.Contains(PropertyName); }

	/** @brief Every reason the form can't be submitted. */
	TArray<FText> GetErrors() const;

	/** @brief Whether anything differs from the UGC's current profile. Always true in Create mode. */
	bool HasChanges() const;

	bool CanSubmit() const
	{ return HasChanges() && GetErrors().Num() == 0; }

	FModioCreateModParams ToCreateModParams() const;

	/** @brief Only the fields that have changed, so nothing else is overwritten. */
	FModioEditModParams ToEditModParams() const;

	/** @brief The absolute path of RootDirectory, or an empty string if it isn't set. */
	FString GetRootDirectoryPath() const;

	/** @brief The absolute path of ListingImage, or an empty string if it isn't set. */
	FString GetListingImagePath() const;

private:
	bool IsCategoryEditable(const FModioTagInfo& Category) const;
	bool HaveTagsChanged() const;
	EModioModCommunityOptionsFlags GetCommunityOptions() const;
	static FString ExtractProfileUrlName(const FString& FullProfileUrl);
	static bool ContainsFormattingMarkup(const FString& Html);
	static bool IsSupportedImageFile(const FString& Path);

	EModioUgcProfileFormMode Mode = EModioUgcProfileFormMode::Create;
	FModioGameInfo GameInfo;
	TOptional<FModioModInfo> OriginalModInfo;

	/** The editable fields as they were when the form was initialized, to tell what changed. */
	FString OriginalProfileUrlName;
	FString OriginalHomepage;
	FString OriginalDescription;
	TArray<FString> OriginalTags;
	bool bOriginalDescriptionFormatted = false;

	TSet<FName> TouchedFields;
	FIntPoint ListingImageSize = FIntPoint::ZeroValue;
};

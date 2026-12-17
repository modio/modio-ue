/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "Objects/ModioUgcProfileParamsObject.h"

#include "HAL/FileManager.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "ModioUgcContext.h"
#include "PluginDescriptor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(ModioUgcProfileParamsObject)

#define LOCTEXT_NAMESPACE "ModioUgcProfileParams"

namespace
{
	/** Images larger than this aren't read, as they can't be uploaded anyway. */
	constexpr int64 MaxReadableImageBytes = 4 * UModioUgcProfileParamsObject::ListingImageMaxBytes;

	bool IsProfileUrlCharacter(TCHAR Character)
	{ return FChar::IsAlnum(Character) || Character == TEXT('-') || Character == TEXT('_'); }
} // namespace

const TArray<FString> UModioUgcProfileParamsObject::ListingImageExtensions = {TEXT("png"), TEXT("jpg"), TEXT("jpeg")};

void UModioUgcProfileParamsObject::InitializeForCreate(const FModioGameInfo& InGameInfo,
													   const FModioCreateUgcProfileOptions& Options)
{
	Mode = EModioUgcProfileFormMode::Create;
	GameInfo = InGameInfo;
	OriginalModInfo.Reset();
	ProfileUrl = TEXT("https://");
	RootDirectory.Path = Options.RootDirectory;
	Name = Options.Name;
	Summary = Options.Summary;
	PrefillFromRootDirectory();
}

void UModioUgcProfileParamsObject::PrefillFromRootDirectory()
{
	const FString Directory = GetRootDirectoryPath();
	const TOptional<FPluginDescriptor> Descriptor = FModioUgcContext::FindUgcPluginDescriptor(Directory);
	if (!Descriptor.IsSet())
	{
		return;
	}

	if (Name.TrimStartAndEnd().IsEmpty())
	{
		Name = FModioUgcContext::GetLocalUgcName(Directory);
	}
	if (Summary.TrimStartAndEnd().IsEmpty())
	{
		Summary = Descriptor->Description;
	}
}

void UModioUgcProfileParamsObject::InitializeForEdit(const FModioGameInfo& InGameInfo, const FModioModInfo& InModInfo)
{
	Mode = EModioUgcProfileFormMode::Edit;
	GameInfo = InGameInfo;
	OriginalModInfo = InModInfo;

	Name = InModInfo.ProfileName;
	Summary = InModInfo.ProfileSummary;
	// The mod.io backend stores descriptions as HTML (it also accepts plain text) and returns a copy with the tags
	// stripped. Only that plain text can be edited here, which is lossy, so the description is only submitted if it's
	// changed. Otherwise saving any other field would remove formatting added on the mod.io website.
	Description = InModInfo.ProfileDescriptionPlaintext;
	ProfileUrl = InModInfo.ProfileURL;
	Homepage = InModInfo.HomepageURL;
	bOriginalDescriptionFormatted = ContainsFormattingMarkup(InModInfo.ProfileDescription);
	Visibility = InModInfo.Visibility;
	MatureContent = static_cast<int32>(InModInfo.ProfileMaturityOption);
	bAllowComments = EnumHasAnyFlags(InModInfo.CommunityOptions, EModioModCommunityOptionsFlags::EnableComments);
	bAllowDependencies = EnumHasAnyFlags(InModInfo.CommunityOptions, EModioModCommunityOptionsFlags::AllowDependencies);

	// Includes tags from hidden and locked categories, so they're kept when the tags are submitted
	Tags.Reset();
	for (const FModioModTag& ModTag : InModInfo.Tags)
	{
		Tags.AddUnique(ModTag.Tag);
	}

	OriginalProfileUrlName = GetProfileUrlName();
	OriginalHomepage = Homepage.TrimStartAndEnd();
	OriginalDescription = Description;
	OriginalTags = Tags;
}

bool UModioUgcProfileParamsObject::IsMatureContentAvailable() const
{ return EnumHasAnyFlags(GameInfo.GameMaturityOptions, EGameMaturityFlags::MatureModsAllowed); }

bool UModioUgcProfileParamsObject::IsCategoryEditable(const FModioTagInfo& Category) const
{ return !Category.bHidden && !Category.bLocked && Category.TagGroupValues.Num() > 0; }

TArray<const FModioTagInfo*> UModioUgcProfileParamsObject::GetEditableTagCategories() const
{
	TArray<const FModioTagInfo*> Categories;
	for (const FModioTagInfo& Category : GameInfo.TagOptions)
	{
		if (IsCategoryEditable(Category))
		{
			Categories.Add(&Category);
		}
	}
	return Categories;
}

void UModioUgcProfileParamsObject::SetTagSelected(const FModioTagInfo& Category, const FString& Tag, bool bSelected)
{
	if (!bSelected)
	{
		Tags.Remove(Tag);
		return;
	}

	if (!Category.bAllowMultipleSelection)
	{
		Tags.RemoveAll([&Category](const FString& Selected) { return Category.TagGroupValues.Contains(Selected); });
	}
	Tags.AddUnique(Tag);
}

FString UModioUgcProfileParamsObject::GetSelectedTag(const FModioTagInfo& Category) const
{
	for (const FString& Tag : Category.TagGroupValues)
	{
		if (Tags.Contains(Tag))
		{
			return Tag;
		}
	}
	return FString();
}

bool UModioUgcProfileParamsObject::IsSupportedImageFile(const FString& Path)
{ return ListingImageExtensions.Contains(FPaths::GetExtension(Path).ToLower()); }

void UModioUgcProfileParamsObject::RefreshListingImage()
{
	ListingImageSize = FIntPoint::ZeroValue;
	const FString Path = GetListingImagePath();
	const int64 FileSize = Path.IsEmpty() ? 0 : IFileManager::Get().FileSize(*Path);
	FImage Image;
	if (FileSize > 0 && FileSize <= MaxReadableImageBytes && IsSupportedImageFile(Path) &&
		FImageUtils::LoadImage(*Path, Image))
	{
		ListingImageSize = FIntPoint(Image.SizeX, Image.SizeY);
	}
}

void UModioUgcProfileParamsObject::ClearListingImage()
{
	ListingImage.FilePath.Reset();
	RefreshListingImage();
}

FText UModioUgcProfileParamsObject::GetListingImageRequirementsText()
{
	return FText::Format(
		LOCTEXT("ListingImageRequirements", "PNG or JPG, at least {0}x{1} pixels, max {2} MB. 16:9 recommended."),
		FText::AsNumber(ListingImageMinWidth, &FNumberFormattingOptions::DefaultNoGrouping()),
		FText::AsNumber(ListingImageMinHeight, &FNumberFormattingOptions::DefaultNoGrouping()),
		FText::AsNumber(ListingImageMaxMegabytes));
}

bool UModioUgcProfileParamsObject::ContainsFormattingMarkup(const FString& Html)
{
	// The mod.io backend wraps plain text descriptions in paragraphs and line breaks, so only other tags count as
	// formatting
	int32 TagStart = Html.Find(TEXT("<"));
	while (TagStart != INDEX_NONE)
	{
		int32 NameStart = TagStart + 1;
		if (NameStart < Html.Len() && Html[NameStart] == TEXT('/'))
		{
			++NameStart;
		}
		int32 NameEnd = NameStart;
		while (NameEnd < Html.Len() && FChar::IsAlnum(Html[NameEnd]))
		{
			++NameEnd;
		}

		const FString TagName = Html.Mid(NameStart, NameEnd - NameStart).ToLower();
		if (!TagName.IsEmpty() && TagName != TEXT("p") && TagName != TEXT("br"))
		{
			return true;
		}
		TagStart = Html.Find(TEXT("<"), ESearchCase::CaseSensitive, ESearchDir::FromStart, NameEnd);
	}
	return false;
}

FText UModioUgcProfileParamsObject::GetFieldError(FName PropertyName) const
{
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, RootDirectory))
	{
		if (Mode != EModioUgcProfileFormMode::Create)
		{
			return FText::GetEmpty();
		}

		const FString Path = GetRootDirectoryPath();
		if (Path.IsEmpty())
		{
			return LOCTEXT("RootDirectoryRequired", "A root directory is required.");
		}
		if (!FPaths::DirectoryExists(Path))
		{
			return LOCTEXT("RootDirectoryMissing", "The root directory doesn't exist.");
		}
		if (!FModioUgcContext::IsUgcPluginDirectory(Path))
		{
			return LOCTEXT("RootDirectoryNotPlugin", "The root directory must contain a plugin (one .uplugin file).");
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, Name))
	{
		if (Name.TrimStartAndEnd().IsEmpty())
		{
			return LOCTEXT("NameRequired", "A name is required.");
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, Summary))
	{
		// Whitespace at either end isn't submitted
		const int32 Length = Summary.TrimStartAndEnd().Len();
		if (Length == 0)
		{
			return LOCTEXT("SummaryRequired", "A summary is required.");
		}
		if (Length < SummaryMinLength)
		{
			return FText::Format(
				LOCTEXT("SummaryTooShort", "The summary must be at least {0} characters ({1} more required)."),
				FText::AsNumber(SummaryMinLength), FText::AsNumber(SummaryMinLength - Length));
		}
		if (Length > SummaryMaxLength)
		{
			return FText::Format(LOCTEXT("SummaryTooLong", "The summary can't exceed {0} characters ({1} too many)."),
								 FText::AsNumber(SummaryMaxLength), FText::AsNumber(Length - SummaryMaxLength));
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, ListingImage))
	{
		const FString Path = GetListingImagePath();
		if (Path.IsEmpty())
		{
			// When editing, the existing logo is kept unless a replacement is chosen
			return Mode == EModioUgcProfileFormMode::Create
					   ? LOCTEXT("ListingImageRequired", "A listing image is required.")
					   : FText::GetEmpty();
		}
		if (!FPaths::FileExists(Path))
		{
			return LOCTEXT("ListingImageMissing", "The listing image file doesn't exist.");
		}
		if (!IsSupportedImageFile(Path))
		{
			return LOCTEXT("ListingImageFormat", "The listing image must be a PNG or JPG file.");
		}
		if (IFileManager::Get().FileSize(*Path) > ListingImageMaxBytes)
		{
			return FText::Format(LOCTEXT("ListingImageTooLarge", "The listing image can't exceed {0} MB."),
								 FText::AsNumber(ListingImageMaxMegabytes));
		}
		if (ListingImageSize == FIntPoint::ZeroValue)
		{
			return LOCTEXT("ListingImageUnreadable", "The listing image couldn't be read.");
		}
		if (ListingImageSize.X < ListingImageMinWidth || ListingImageSize.Y < ListingImageMinHeight)
		{
			return FText::Format(
				LOCTEXT("ListingImageTooSmall", "The listing image must be at least {0}x{1} pixels (it's {2}x{3})."),
				FText::AsNumber(ListingImageMinWidth), FText::AsNumber(ListingImageMinHeight),
				FText::AsNumber(ListingImageSize.X), FText::AsNumber(ListingImageSize.Y));
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, Homepage))
	{
		const FString Url = Homepage.TrimStartAndEnd();
		const bool bHasScheme = Url.StartsWith(TEXT("https://")) || Url.StartsWith(TEXT("http://"));
		if (!Url.IsEmpty() && (!bHasScheme || Url.Contains(TEXT(" ")) || Url.EndsWith(TEXT("://"))))
		{
			return LOCTEXT("HomepageInvalid", "The homepage must be a valid URL starting with https:// or http://");
		}
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, ProfileUrl))
	{
		// An existing profile always has a URL. Only new UGC can leave it for mod.io to generate from the name
		const FString UrlName = GetProfileUrlName();
		if (Mode == EModioUgcProfileFormMode::Edit && UrlName.IsEmpty())
		{
			return LOCTEXT("ProfileUrlRequired", "A profile URL is required.");
		}
		for (TCHAR Character : UrlName)
		{
			if (!IsProfileUrlCharacter(Character))
			{
				return LOCTEXT("ProfileUrlInvalid", "The end of the profile URL can only contain letters, numbers, "
													"hyphens and underscores.");
			}
		}
	}

	return FText::GetEmpty();
}

TArray<FText> UModioUgcProfileParamsObject::GetErrors() const
{
	static const FName ValidatedProperties[] = {GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, RootDirectory),
												GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, Name),
												GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, Summary),
												GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, ListingImage),
												GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, Homepage),
												GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, ProfileUrl)};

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

bool UModioUgcProfileParamsObject::HaveTagsChanged() const
{
	return Tags.Num() != OriginalTags.Num() ||
		   Tags.ContainsByPredicate([this](const FString& Tag) { return !OriginalTags.Contains(Tag); });
}

EModioModCommunityOptionsFlags UModioUgcProfileParamsObject::GetCommunityOptions() const
{
	EModioModCommunityOptionsFlags Options =
		OriginalModInfo.IsSet() ? OriginalModInfo->CommunityOptions : EModioModCommunityOptionsFlags::None;

	auto SetFlag = [&Options](EModioModCommunityOptionsFlags Flag, bool bEnabled) {
		bEnabled ? EnumAddFlags(Options, Flag) : EnumRemoveFlags(Options, Flag);
	};
	SetFlag(EModioModCommunityOptionsFlags::EnableComments, bAllowComments);
	SetFlag(EModioModCommunityOptionsFlags::AllowDependencies, bAllowDependencies);
	return Options;
}

bool UModioUgcProfileParamsObject::HasChanges() const
{
	if (Mode == EModioUgcProfileFormMode::Create || !OriginalModInfo.IsSet())
	{
		return true;
	}

	return Name.TrimStartAndEnd() != OriginalModInfo->ProfileName ||
		   Summary.TrimStartAndEnd() != OriginalModInfo->ProfileSummary || !GetListingImagePath().IsEmpty() ||
		   HasHomepageChanged() || GetProfileUrlName() != OriginalProfileUrlName || HasDescriptionChanged() ||
		   Visibility != OriginalModInfo->Visibility ||
		   (IsMatureContentAvailable() &&
			MatureContent != static_cast<int32>(OriginalModInfo->ProfileMaturityOption)) ||
		   GetCommunityOptions() != OriginalModInfo->CommunityOptions || HaveTagsChanged();
}

FModioCreateModParams UModioUgcProfileParamsObject::ToCreateModParams() const
{
	FModioCreateModParams Params;
	Params.Name = Name.TrimStartAndEnd();
	Params.Summary = Summary.TrimStartAndEnd();
	Params.PathToLogoFile = GetListingImagePath();
	Params.CommunityOptionsFlags = GetCommunityOptions();
	Params.Visibility = static_cast<uint8>(Visibility);

	// Without one, mod.io generates the URL from the name
	const FString UrlName = GetProfileUrlName();
	if (!UrlName.IsEmpty())
	{
		Params.NamePath = UrlName;
	}
	if (!Description.TrimStartAndEnd().IsEmpty())
	{
		Params.Description = Description;
	}
	if (!Homepage.TrimStartAndEnd().IsEmpty())
	{
		Params.HomepageURL = Homepage.TrimStartAndEnd();
	}
	if (IsMatureContentAvailable() && MatureContent != 0)
	{
		Params.MaturityFlags = static_cast<EModioMaturityFlags>(MatureContent);
	}
	if (Tags.Num() > 0)
	{
		Params.Tags = Tags;
	}
	return Params;
}

FModioEditModParams UModioUgcProfileParamsObject::ToEditModParams() const
{
	FModioEditModParams Params;
	if (!OriginalModInfo.IsSet())
	{
		return Params;
	}

	const FString TrimmedName = Name.TrimStartAndEnd();
	if (TrimmedName != OriginalModInfo->ProfileName)
	{
		Params.Name = TrimmedName;
	}
	const FString TrimmedSummary = Summary.TrimStartAndEnd();
	if (TrimmedSummary != OriginalModInfo->ProfileSummary)
	{
		Params.Summary = TrimmedSummary;
	}
	if (!GetListingImagePath().IsEmpty())
	{
		Params.LogoPath = GetListingImagePath();
	}
	// Submitted even if empty, which removes the homepage
	if (HasHomepageChanged())
	{
		Params.HomepageURL = Homepage.TrimStartAndEnd();
	}
	const FString UrlName = GetProfileUrlName();
	if (UrlName != OriginalProfileUrlName && !UrlName.IsEmpty())
	{
		Params.NamePath = UrlName;
	}
	if (HasDescriptionChanged())
	{
		Params.Description = Description;
	}
	if (Visibility != OriginalModInfo->Visibility)
	{
		Params.Visibility = Visibility;
	}
	if (IsMatureContentAvailable() && MatureContent != static_cast<int32>(OriginalModInfo->ProfileMaturityOption))
	{
		Params.MaturityFlags = static_cast<EModioMaturityFlags>(MatureContent);
	}
	if (GetCommunityOptions() != OriginalModInfo->CommunityOptions)
	{
		Params.CommunityOptionsFlags = GetCommunityOptions();
	}
	if (HaveTagsChanged())
	{
		// Tags are replaced rather than merged, so this includes the tags from hidden and locked categories
		Params.Tags = Tags;
	}
	return Params;
}

FString UModioUgcProfileParamsObject::GetRootDirectoryPath() const
{ return RootDirectory.Path.IsEmpty() ? FString() : FPaths::ConvertRelativePathToFull(RootDirectory.Path); }

FString UModioUgcProfileParamsObject::GetListingImagePath() const
{ return ListingImage.FilePath.IsEmpty() ? FString() : FPaths::ConvertRelativePathToFull(ListingImage.FilePath); }

FString UModioUgcProfileParamsObject::ExtractProfileUrlName(const FString& FullProfileUrl)
{
	FString Url = FullProfileUrl;
	Url.RemoveFromEnd(TEXT("/"));

	// Just a scheme such as "https://" means no URL has been entered yet
	int32 LastSlash = INDEX_NONE;
	return Url.FindLastChar(TEXT('/'), LastSlash) ? Url.RightChop(LastSlash + 1) : Url;
}

#undef LOCTEXT_NAMESPACE

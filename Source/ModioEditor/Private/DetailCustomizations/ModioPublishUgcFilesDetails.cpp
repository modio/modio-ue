/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "DetailCustomizations/ModioPublishUgcFilesDetails.h"

#include "DetailCustomizations/ModioFormDetailsHelpers.h"

#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "ModioEditor.h"
#include "Objects/ModioPublishUgcFilesParamsObject.h"
#include "PropertyHandle.h"
#include "Styling/StyleColors.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ModioPublishUgcFilesDetails"

TSharedRef<IDetailCustomization> FModioPublishUgcFilesDetails::MakeInstance(FModioEditor* EditorContext,
																			TAttribute<bool> IsEnabled)
{
	check(EditorContext);
	TSharedRef<FModioPublishUgcFilesDetails> Instance = MakeShared<FModioPublishUgcFilesDetails>();
	Instance->EditorContext = EditorContext;
	Instance->IsEnabled = MoveTemp(IsEnabled);
	return Instance;
}

void FModioPublishUgcFilesDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	Params = Objects.Num() == 1 ? Cast<UModioPublishUgcFilesParamsObject>(Objects[0].Get()) : nullptr;
	if (!Params.IsValid())
	{
		return;
	}

	using UParams = UModioPublishUgcFilesParamsObject;
	IDetailCategoryBuilder& BasicsCategory = DetailBuilder.EditCategory("Basics", LOCTEXT("BasicsCategory", "Basics"));

	const FName VersionProperty = GET_MEMBER_NAME_CHECKED(UParams, Version);
	ModioFormDetails::AddProperty(
		BasicsCategory, DetailBuilder.GetProperty(VersionProperty), LOCTEXT("VersionLabel", "Version"),
		EditorContext->Localize("UgcFileVersionToolTip",
								"The version number of this release of your [UGC_NAME], recommended in the format "
								"MAJOR.MINOR.PATCH, e.g. 1.0.0."),
		IsEnabled, Params, ModioFormDetails::MakeTextBox(Params, &UParams::Version, VersionProperty,
														 LOCTEXT("VersionHint", "Version number, e.g. 1.0.0")));

	const FName ChangelogProperty = GET_MEMBER_NAME_CHECKED(UParams, Changelog);
	ModioFormDetails::AddProperty(
		BasicsCategory, DetailBuilder.GetProperty(ChangelogProperty), LOCTEXT("ChangelogLabel", "Changelog"),
		EditorContext->Localize("UgcFileChangelogToolTip",
								"What's new in this release of your [UGC_NAME], shown to players on its page."),
		IsEnabled, Params,
		ModioFormDetails::MakeTextBox(Params, &UParams::Changelog, ChangelogProperty, FText::GetEmpty(), true));

	const FName MetadataBlobProperty = GET_MEMBER_NAME_CHECKED(UParams, MetadataBlob);
	ModioFormDetails::AddProperty(
		BasicsCategory, DetailBuilder.GetProperty(MetadataBlobProperty), LOCTEXT("MetadataBlobLabel", "Metadata blob"),
		EditorContext->Localize("UgcFileMetadataBlobToolTip",
								"Metadata for the game to read, such as which version of the game this release of "
								"your [UGC_NAME] is compatible with. Leave it empty unless the game's developers ask "
								"for it."),
		IsEnabled, Params,
		ModioFormDetails::MakeTextBox(Params, &UParams::MetadataBlob, MetadataBlobProperty, FText::GetEmpty(), true));

	AddPlatforms(DetailBuilder);
}

void FModioPublishUgcFilesDetails::AddPlatforms(IDetailLayoutBuilder& DetailBuilder)
{
	using UParams = UModioPublishUgcFilesParamsObject;
	const FName PlatformsProperty = GET_MEMBER_NAME_CHECKED(UParams, Platforms);
	DetailBuilder.HideProperty(DetailBuilder.GetProperty(PlatformsProperty));

	// Games without per-platform files reject any platforms, so there's nothing to choose
	if (!Params->HasPerPlatformFiles())
	{
		DetailBuilder.HideCategory("Platforms");
		return;
	}

	const FText CategoryToolTip =
		Params->IsSourceFilesMode()
			? EditorContext->Localize("SourceFilePlatformsToolTip",
									  "The platforms to cook your [UGC_NAME] for. Cloud cooking uploads a file for each "
									  "of them.")
			: EditorContext->Localize("UgcFilePlatformsToolTip",
									  "The platforms this release of your [UGC_NAME] is for. Only players on the "
									  "selected platforms receive it, so select every platform your files support.");
	IDetailCategoryBuilder& PlatformsCategory =
		DetailBuilder.EditCategory("Platforms", LOCTEXT("PlatformsCategory", "Platforms (select all that apply)"));
	PlatformsCategory.SetToolTip(CategoryToolTip);

	TWeakObjectPtr<UParams> WeakParams = Params;
	const UEnum* PlatformEnum = StaticEnum<EModioModfilePlatform>();
	for (EModioModfilePlatform Platform : Params->GetPlatformOptions())
	{
		const FText PlatformName = PlatformEnum->GetDisplayNameTextByValue(static_cast<int64>(Platform));
		FText ToolTip = CategoryToolTip;
		if (Params->IsPlatformLocked(Platform) && !Params->IsSourceFilesMode())
		{
			// Only offered if the user is on the game's team, or that couldn't be determined
			ToolTip = Params->IsGameTeamMember().Get(false)
						  ? FText::Format(EditorContext->Localize("LockedPlatformTeamToolTip",
																  "{0} is locked, so only the game's team, which you're "
																  "on, can upload {0} files."),
										  PlatformName)
						  : FText::Format(EditorContext->Localize("LockedPlatformUnknownToolTip",
																  "{0} is locked: only the game's team can upload {0} "
																  "files. If you're not on the game's team, uploading "
																  "[UGC_NAME] files for {0} will fail."),
										  PlatformName);
		}
		else if (Params->IsPlatformModerated(Platform))
		{
			ToolTip = FText::Format(LOCTEXT("ModeratedPlatformToolTip",
											"{0} files must be approved by a moderator before players on {0} receive "
											"them."),
									PlatformName);
		}

		// clang-format off
		PlatformsCategory.AddCustomRow(PlatformName)
		.IsEnabled(IsEnabled)
		.NameContent()
		[
			SNew(STextBlock)
			.Text(PlatformName)
			.ToolTipText(ToolTip)
			.Font(IDetailLayoutBuilder::GetDetailFont())
		]
		.ValueContent()
		[
			SNew(SCheckBox)
			.ToolTipText(ToolTip)
			.IsChecked_Lambda([WeakParams, Platform]() {
				return WeakParams.IsValid() && WeakParams->IsPlatformSelected(Platform) ? ECheckBoxState::Checked
																						: ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakParams, Platform](ECheckBoxState NewState) {
				if (UParams* ParamsObject = WeakParams.Get())
				{
					ParamsObject->SetPlatformSelected(Platform, NewState == ECheckBoxState::Checked);
				}
			})
		];
		// clang-format on
	}

	auto GetError = [WeakParams, PlatformsProperty]() {
		const UParams* ParamsObject = WeakParams.Get();
		return ParamsObject && ParamsObject->ShouldShowFieldError(PlatformsProperty)
				   ? ParamsObject->GetFieldError(PlatformsProperty)
				   : FText::GetEmpty();
	};

	// clang-format off
	PlatformsCategory.AddCustomRow(LOCTEXT("PlatformsErrorFilter", "Platforms"))
	.Visibility(TAttribute<EVisibility>::CreateLambda([GetError]() {
		return GetError().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
	}))
	.WholeRowContent()
	[
		SNew(STextBlock)
		.Text_Lambda(GetError)
		.Font(IDetailLayoutBuilder::GetDetailFont())
		.ColorAndOpacity(FStyleColors::Error)
		.AutoWrapText(true)
	];
	// clang-format on
}

#undef LOCTEXT_NAMESPACE

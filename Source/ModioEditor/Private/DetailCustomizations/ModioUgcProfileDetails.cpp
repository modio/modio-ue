/*
 *  Copyright (C) 2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "DetailCustomizations/ModioUgcProfileDetails.h"

#include "DetailCustomizations/ModioFormDetailsHelpers.h"

#include "Brushes/SlateDynamicImageBrush.h"
#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailPropertyRow.h"
#include "Misc/Paths.h"
#include "ModioEditor.h"
#include "Objects/ModioUgcProfileParamsObject.h"
#include "PropertyHandle.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "WindowManager.h"

#define LOCTEXT_NAMESPACE "ModioUgcProfileDetails"

namespace
{
	const FVector2D ListingImagePreviewSize(160.f, 90.f);

	FText GetTagCategoryName(const FModioTagInfo& Category)
	{
		const FString& LocalizedName = Category.LocalizedTagCategoryDataCurrentLocale.GroupName;
		return FText::FromString(LocalizedName.IsEmpty() ? Category.TagGroupName : LocalizedName);
	}
} // namespace

TSharedRef<IDetailCustomization> FModioUgcProfileDetails::MakeInstance(FModioEditor* EditorContext,
																	   TAttribute<bool> IsEnabled)
{
	check(EditorContext);
	TSharedRef<FModioUgcProfileDetails> Instance = MakeShared<FModioUgcProfileDetails>();
	Instance->EditorContext = EditorContext;
	Instance->IsEnabled = MoveTemp(IsEnabled);
	return Instance;
}

void FModioUgcProfileDetails::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
	TArray<TWeakObjectPtr<UObject>> Objects;
	DetailBuilder.GetObjectsBeingCustomized(Objects);
	Params = Objects.Num() == 1 ? Cast<UModioUgcProfileParamsObject>(Objects[0].Get()) : nullptr;
	if (!Params.IsValid())
	{
		return;
	}

	using UParams = UModioUgcProfileParamsObject;
	const bool bIsCreating = Params->GetMode() == EModioUgcProfileFormMode::Create;
	auto GetProperty = [&DetailBuilder](FName PropertyName) {
		return DetailBuilder.GetProperty(PropertyName);
	};

	// Directory
	if (bIsCreating)
	{
		IDetailCategoryBuilder& DirectoryCategory =
			DetailBuilder.EditCategory("Directory", LOCTEXT("DirectoryCategory", "Directory"));
		AddProperty(DirectoryCategory, GetProperty(GET_MEMBER_NAME_CHECKED(UParams, RootDirectory)),
					EditorContext->Localize("UgcRootDirectoryLabel", "[UGC_NAME] root directory*"),
					EditorContext->Localize(
						"UgcRootDirectoryToolTip",
						"The local directory containing your [UGC_NAME]'s files. It's remembered with your "
						"[UGC_NAME], so other tools such as publishing can use it without you specifying it again."));
	}
	else
	{
		DetailBuilder.HideCategory("Directory");
	}

	IDetailCategoryBuilder& DetailsCategory = DetailBuilder.EditCategory("Details", LOCTEXT("DetailsCategory", "Details"));

	const FName NameProperty = GET_MEMBER_NAME_CHECKED(UParams, Name);
	AddProperty(DetailsCategory, GetProperty(NameProperty), EditorContext->Localize("UgcNameLabel", "[UGC_NAME] name*"),
				EditorContext->Localize("UgcNameToolTip",
										"The name of your [UGC_NAME], as it will be shown on mod.io and in-game."),
				MakeTextBox(&UParams::Name, NameProperty,
							EditorContext->Localize("UgcNameHint", "Enter a name for your [UGC_NAME]")));

	const FName SummaryProperty = GET_MEMBER_NAME_CHECKED(UParams, Summary);
	TWeakObjectPtr<UParams> WeakParams = Params;
	AddProperty(DetailsCategory, GetProperty(SummaryProperty), LOCTEXT("SummaryLabel", "Summary*"),
				FText::Format(EditorContext->Localize("UgcSummaryToolTip",
													  "Tell us about the changes your [UGC_NAME] makes to the "
													  "game in 1 paragraph. At least {0} characters required."),
							  FText::AsNumber(UParams::SummaryMinLength)),
				MakeTextBox(&UParams::Summary, SummaryProperty, FText::GetEmpty(), true),
				TAttribute<FText>::CreateLambda([WeakParams]() {
					const int32 Length = WeakParams.IsValid() ? WeakParams->Summary.TrimStartAndEnd().Len() : 0;
					return FText::Format(LOCTEXT("SummaryLength", "{0} / {1} characters"), FText::AsNumber(Length),
										 FText::AsNumber(UParams::SummaryMaxLength));
				}));

	const FText ListingImageRequirements = UParams::GetListingImageRequirementsText();
	AddProperty(
		DetailsCategory, GetProperty(GET_MEMBER_NAME_CHECKED(UParams, ListingImage)),
		EditorContext->Localize("UgcListingImageLabel", "[UGC_NAME] listing image*"),
		FText::Format(bIsCreating
						  ? EditorContext->Localize("UgcListingImageToolTip",
													"The image shown on your [UGC_NAME]'s listing on mod.io and "
													"in-game.\n{0}")
						  : EditorContext->Localize("UgcListingImageEditToolTip",
													"The image shown on your [UGC_NAME]'s listing on mod.io and "
													"in-game. Choose a new image to replace it, or leave it to keep "
													"the current image.\n{0}"),
					  ListingImageRequirements),
		MakeListingImageWidget(), ListingImageRequirements);

	const FName DescriptionProperty = GET_MEMBER_NAME_CHECKED(UParams, Description);
	AddProperty(
		DetailsCategory, GetProperty(DescriptionProperty), LOCTEXT("DescriptionLabel", "Description"),
		EditorContext->Localize("UgcDescriptionToolTip",
								"A detailed description of your [UGC_NAME], such as what it adds and how to use it. "
								"Formatting can be added on the mod.io website."),
		MakeTextBox(&UParams::Description, DescriptionProperty, FText::GetEmpty(), true),
		TAttribute<FText>::CreateLambda([WeakParams]() {
			if (!WeakParams.IsValid() || !WeakParams->HasFormattedDescription())
			{
				return FText::GetEmpty();
			}
			return WeakParams->HasDescriptionChanged()
					   ? LOCTEXT("DescriptionFormattingRemoved",
								 "Saving this change will remove the description's formatting from the mod.io "
								 "website.")
					   : LOCTEXT("DescriptionFormatted",
								 "This description has formatting from the mod.io website, which will be removed "
								 "if you change it here.");
		}),
		/*bHintIsWarning*/ true);

	IDetailCategoryBuilder& LinksCategory = DetailBuilder.EditCategory("Links", LOCTEXT("LinksCategory", "Links"));

	const FName HomepageProperty = GET_MEMBER_NAME_CHECKED(UParams, Homepage);
	AddProperty(
		LinksCategory, GetProperty(HomepageProperty), LOCTEXT("HomepageLabel", "Homepage"),
		EditorContext->Localize("UgcHomepageToolTip",
								"The official homepage for your [UGC_NAME], if it has one. Must be a valid URL."),
		MakeTextBox(&UParams::Homepage, HomepageProperty, LOCTEXT("HomepageHint", "https://")));

	const FName ProfileUrlProperty = GET_MEMBER_NAME_CHECKED(UParams, ProfileUrl);
	AddProperty(
		LinksCategory, GetProperty(ProfileUrlProperty), LOCTEXT("ProfileUrlLabel", "Profile URL"),
		bIsCreating
			? EditorContext->Localize("UgcProfileUrlToolTip",
									  "The address of your [UGC_NAME]'s page on mod.io, e.g. "
									  "https://mod.io/g/game/m/my-ugc. Only the last part can be chosen. Leave it as "
									  "https:// to generate it from the name.")
			: EditorContext->Localize("UgcProfileUrlEditToolTip",
									  "The address of your [UGC_NAME]'s page on mod.io. Only the last part can be "
									  "changed, and changing it breaks any links to the current address."),
		MakeTextBox(&UParams::ProfileUrl, ProfileUrlProperty, LOCTEXT("ProfileUrlHint", "https://")));

	IDetailCategoryBuilder& SettingsCategory =
		DetailBuilder.EditCategory("Settings", LOCTEXT("SettingsCategory", "Settings"));

	AddProperty(SettingsCategory, GetProperty(GET_MEMBER_NAME_CHECKED(UParams, Visibility)),
				LOCTEXT("VisibilityLabel", "Visibility"),
				EditorContext->Localize(
					"UgcVisibilityToolTip",
					"Public: everyone can find and play your [UGC_NAME].\nHidden: only you and your team members "
					"can see your [UGC_NAME], e.g. while it's in development."));

	SettingsCategory.AddProperty(GetProperty(GET_MEMBER_NAME_CHECKED(UParams, bAllowComments)))
		.IsEnabled(IsEnabled)
		.DisplayName(LOCTEXT("AllowCommentsLabel", "Allow comments"))
		.ToolTip(EditorContext->Localize("UgcAllowCommentsToolTip",
										 "Allow users to post comments on your [UGC_NAME]'s page."));

	SettingsCategory.AddProperty(GetProperty(GET_MEMBER_NAME_CHECKED(UParams, bAllowDependencies)))
		.IsEnabled(IsEnabled)
		.DisplayName(LOCTEXT("AllowDependenciesLabel", "Allow dependencies"))
		.ToolTip(EditorContext->Localize(
			"UgcAllowDependenciesToolTip",
			"Allow other creators to list your [UGC_NAME] as a dependency of theirs, so it's installed "
			"alongside them."));

	if (Params->IsMatureContentAvailable())
	{
		IDetailCategoryBuilder& MatureCategory =
			DetailBuilder.EditCategory("Mature Content", LOCTEXT("MatureContentCategory", "Mature Content"));
		MatureCategory.AddProperty(GetProperty(GET_MEMBER_NAME_CHECKED(UParams, MatureContent)))
			.IsEnabled(IsEnabled)
			.DisplayName(LOCTEXT("MatureContentLabel", "Contains mature content"))
			.ToolTip(EditorContext->Localize(
				"UgcMatureContentToolTip",
				"Select any mature content your [UGC_NAME] contains, so players can choose whether to "
				"see it."));
	}
	else
	{
		DetailBuilder.HideCategory("Mature Content");
	}

	AddTagCategories(DetailBuilder);
}

void FModioUgcProfileDetails::AddProperty(IDetailCategoryBuilder& Category, const TSharedRef<IPropertyHandle>& Property,
										  const FText& Label, const FText& ToolTip, TSharedPtr<SWidget> ValueWidget,
										  TAttribute<FText> HintText, bool bHintIsWarning)
{
	ModioFormDetails::AddProperty(Category, Property, Label, ToolTip, IsEnabled, Params, ValueWidget, HintText,
								  bHintIsWarning);
}

TSharedRef<SWidget> FModioUgcProfileDetails::MakeTextBox(FString UModioUgcProfileParamsObject::* Field,
														 FName PropertyName, TAttribute<FText> HintText,
														 bool bMultiLine)
{
	return ModioFormDetails::MakeTextBox(Params, Field, PropertyName, HintText, bMultiLine);
}

TSharedRef<SWidget> FModioUgcProfileDetails::MakeListingImageWidget()
{
	TWeakPtr<FModioUgcProfileDetails> WeakSelf = StaticCastSharedRef<FModioUgcProfileDetails>(AsShared());
	TWeakObjectPtr<UModioUgcProfileParamsObject> WeakParams = Params;

	// clang-format off
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			SNew(SBox)
			.WidthOverride(ListingImagePreviewSize.X)
			.HeightOverride(ListingImagePreviewSize.Y)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::Get().GetBrush("Brushes.Recessed"))
				.Padding(0.f)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				[
					SNew(SOverlay)
					+ SOverlay::Slot()
					[
						SNew(SScaleBox)
						.Stretch(EStretch::ScaleToFit)
						[
							SNew(SImage)
							.Image_Lambda([WeakSelf]() {
								TSharedPtr<FModioUgcProfileDetails> This = WeakSelf.Pin();
								return This.IsValid() ? This->GetListingImageBrush() : nullptr;
							})
						]
					]
					+ SOverlay::Slot()
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("NoListingImage", "No image selected"))
						.Font(IDetailLayoutBuilder::GetDetailFont())
						.ColorAndOpacity(FSlateColor::UseSubduedForeground())
						.Visibility_Lambda([WeakSelf]() {
							TSharedPtr<FModioUgcProfileDetails> This = WeakSelf.Pin();
							return This.IsValid() && This->GetListingImageBrush() ? EVisibility::Collapsed
																				  : EVisibility::Visible;
						})
					]
				]
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		.Padding(FMargin(6.f, 0.f, 0.f, 0.f))
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "HoverHintOnly")
			.ContentPadding(FMargin(2.f))
			.ToolTipText(LOCTEXT("BrowseListingImageToolTip", "Choose a PNG or JPG image"))
			.OnClicked_Lambda([WeakSelf]() {
				if (TSharedPtr<FModioUgcProfileDetails> This = WeakSelf.Pin())
				{
					This->BrowseForListingImage();
				}
				return FReply::Handled();
			})
			[
				SNew(SImage)
				.Image(FAppStyle::Get().GetBrush("PropertyWindow.Button_Ellipsis"))
				.ColorAndOpacity(FSlateColor::UseForeground())
			]
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ButtonStyle(FAppStyle::Get(), "HoverHintOnly")
			.ContentPadding(FMargin(2.f))
			.ToolTipText(LOCTEXT("KeepCurrentListingImageToolTip", "Keep the current image"))
			.Visibility_Lambda([WeakParams]() {
				const bool bHasReplacement = WeakParams.IsValid() &&
											 WeakParams->GetMode() == EModioUgcProfileFormMode::Edit &&
											 !WeakParams->GetListingImagePath().IsEmpty();
				return bHasReplacement ? EVisibility::Visible : EVisibility::Collapsed;
			})
			.OnClicked_Lambda([WeakParams]() {
				if (UModioUgcProfileParamsObject* ParamsObject = WeakParams.Get())
				{
					ParamsObject->ClearListingImage();
				}
				return FReply::Handled();
			})
			[
				SNew(SImage)
				.Image(FAppStyle::Get().GetBrush("PropertyWindow.DiffersFromDefault"))
				.ColorAndOpacity(FSlateColor::UseForeground())
			]
		];
	// clang-format on
}

void FModioUgcProfileDetails::AddTagCategories(IDetailLayoutBuilder& DetailBuilder)
{
	TagCategoryRows.Reset();
	const TArray<const FModioTagInfo*> Categories = Params->GetEditableTagCategories();
	if (Categories.Num() == 0)
	{
		return;
	}

	IDetailCategoryBuilder& TagsCategory = DetailBuilder.EditCategory("Tags", LOCTEXT("TagsCategory", "Tags"));
	for (const FModioTagInfo* Category : Categories)
	{
		TSharedRef<FTagCategoryRow> Row = MakeShared<FTagCategoryRow>();
		Row->Category = *Category;

		const TArray<FString>& LocalizedTags = Category->LocalizedTagCategoryDataCurrentLocale.Tags;
		for (int32 TagIndex = 0; TagIndex < Category->TagGroupValues.Num(); ++TagIndex)
		{
			const bool bHasLocalizedTag = LocalizedTags.IsValidIndex(TagIndex) && !LocalizedTags[TagIndex].IsEmpty();
			Row->DisplayNames.Add(
				FText::FromString(bHasLocalizedTag ? LocalizedTags[TagIndex] : Category->TagGroupValues[TagIndex]));
		}
		TagCategoryRows.Add(Row);

		const FText CategoryName = GetTagCategoryName(*Category);
		const FText ToolTip =
			Category->bAllowMultipleSelection
				? FText::Format(EditorContext->Localize("UgcTagMultipleToolTip",
														"Select every {0} tag that applies to your [UGC_NAME]."),
								CategoryName)
				: FText::Format(EditorContext->Localize(
									"UgcTagSingleToolTip",
									"Select the {0} tag that applies to your [UGC_NAME]. Only one can be selected."),
								CategoryName);

		// clang-format off
		TagsCategory.AddCustomRow(CategoryName)
		.IsEnabled(IsEnabled)
		.NameContent()
		.VAlign(VAlign_Top)
		[
			SNew(SBox)
			.Padding(FMargin(0.f, 4.f))
			[
				SNew(STextBlock)
				.Text(CategoryName)
				.ToolTipText(ToolTip)
				.Font(IDetailLayoutBuilder::GetDetailFont())
			]
		]
		.ValueContent()
		.HAlign(HAlign_Fill)
		.MinDesiredWidth(ModioFormDetails::ValueMinWidth)
		.MaxDesiredWidth(TOptional<float>())
		[
			SNew(SBox)
			.Padding(FMargin(0.f, 2.f))
			.ToolTipText(ToolTip)
			[
				Category->bAllowMultipleSelection ? MakeMultipleSelectionTagWidget(Row) : MakeSingleSelectionTagWidget(Row)
			]
		];
		// clang-format on
	}
}

TSharedRef<SWidget> FModioUgcProfileDetails::MakeSingleSelectionTagWidget(TSharedRef<FTagCategoryRow> Row)
{
	Row->ComboOptions.Add(MakeShared<FString>());
	for (const FString& Tag : Row->Category.TagGroupValues)
	{
		Row->ComboOptions.Add(MakeShared<FString>(Tag));
	}

	TWeakObjectPtr<UModioUgcProfileParamsObject> WeakParams = Params;
	TWeakPtr<FTagCategoryRow> WeakRow = Row;
	auto GetDisplayName = [WeakRow](const FString& Tag) {
		TSharedPtr<FTagCategoryRow> PinnedRow = WeakRow.Pin();
		const int32 TagIndex = PinnedRow.IsValid() ? PinnedRow->Category.TagGroupValues.Find(Tag) : INDEX_NONE;
		return TagIndex == INDEX_NONE ? LOCTEXT("NoTagSelected", "None") : PinnedRow->DisplayNames[TagIndex];
	};

	const FString SelectedTag = Params->GetSelectedTag(Row->Category);
	TSharedPtr<FString>* InitialOption = Row->ComboOptions.FindByPredicate(
		[&SelectedTag](const TSharedPtr<FString>& Option) { return *Option == SelectedTag; });

	// clang-format off
	return SNew(SBox)
		.HAlign(HAlign_Left)
		.MinDesiredWidth(150.f)
		[
			SNew(SComboBox<TSharedPtr<FString>>)
			.OptionsSource(&Row->ComboOptions)
			.InitiallySelectedItem(InitialOption ? *InitialOption : Row->ComboOptions[0])
			.OnGenerateWidget_Lambda([GetDisplayName](TSharedPtr<FString> Option) -> TSharedRef<SWidget> {
				return SNew(STextBlock).Text(GetDisplayName(*Option)).Font(IDetailLayoutBuilder::GetDetailFont());
			})
			.OnSelectionChanged_Lambda([WeakParams, WeakRow](TSharedPtr<FString> Option, ESelectInfo::Type) {
				UModioUgcProfileParamsObject* ParamsObject = WeakParams.Get();
				TSharedPtr<FTagCategoryRow> PinnedRow = WeakRow.Pin();
				if (!ParamsObject || !PinnedRow.IsValid() || !Option.IsValid())
				{
					return;
				}

				if (Option->IsEmpty())
				{
					for (const FString& Tag : PinnedRow->Category.TagGroupValues)
					{
						ParamsObject->SetTagSelected(PinnedRow->Category, Tag, false);
					}
				}
				else
				{
					ParamsObject->SetTagSelected(PinnedRow->Category, *Option, true);
				}
			})
			[
				SNew(STextBlock)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.Text_Lambda([WeakParams, WeakRow, GetDisplayName]() {
					TSharedPtr<FTagCategoryRow> PinnedRow = WeakRow.Pin();
					return WeakParams.IsValid() && PinnedRow.IsValid()
							   ? GetDisplayName(WeakParams->GetSelectedTag(PinnedRow->Category))
							   : FText::GetEmpty();
				})
			]
		];
	// clang-format on
}

TSharedRef<SWidget> FModioUgcProfileDetails::MakeMultipleSelectionTagWidget(TSharedRef<FTagCategoryRow> Row)
{
	TSharedRef<SWrapBox> WrapBox = SNew(SWrapBox).UseAllottedSize(true);
	TWeakObjectPtr<UModioUgcProfileParamsObject> WeakParams = Params;
	TWeakPtr<FTagCategoryRow> WeakRow = Row;

	for (int32 TagIndex = 0; TagIndex < Row->Category.TagGroupValues.Num(); ++TagIndex)
	{
		const FString Tag = Row->Category.TagGroupValues[TagIndex];

		// clang-format off
		WrapBox->AddSlot()
		.Padding(FMargin(0.f, 0.f, 12.f, 2.f))
		[
			SNew(SCheckBox)
			.IsChecked_Lambda([WeakParams, Tag]() {
				return WeakParams.IsValid() && WeakParams->IsTagSelected(Tag) ? ECheckBoxState::Checked
																			  : ECheckBoxState::Unchecked;
			})
			.OnCheckStateChanged_Lambda([WeakParams, WeakRow, Tag](ECheckBoxState NewState) {
				TSharedPtr<FTagCategoryRow> PinnedRow = WeakRow.Pin();
				if (UModioUgcProfileParamsObject* ParamsObject = WeakParams.Get(); ParamsObject && PinnedRow.IsValid())
				{
					ParamsObject->SetTagSelected(PinnedRow->Category, Tag, NewState == ECheckBoxState::Checked);
				}
			})
			[
				SNew(STextBlock)
				.Text(Row->DisplayNames[TagIndex])
				.Font(IDetailLayoutBuilder::GetDetailFont())
			]
		];
		// clang-format on
	}

	return WrapBox;
}

void FModioUgcProfileDetails::BrowseForListingImage()
{
	UModioUgcProfileParamsObject* ParamsObject = Params.Get();
	if (!ParamsObject)
	{
		return;
	}

	const FString Patterns =
		TEXT("*.") + FString::Join(UModioUgcProfileParamsObject::ListingImageExtensions, TEXT(";*."));
	const FString CurrentImage = ParamsObject->GetListingImagePath();
	const TArray<FString> PickedFiles = WindowManager::Get().OpenFileDialog(
		EditorContext->Localize("ChooseUgcListingImage", "Choose [UGC_NAME] listing image").ToString(),
		FString::Printf(TEXT("Image files (%s)|%s"), *Patterns, *Patterns), false,
		CurrentImage.IsEmpty() ? FString() : FPaths::GetPath(CurrentImage));
	if (PickedFiles.Num() == 0)
	{
		return;
	}

	ParamsObject->ListingImage.FilePath = PickedFiles[0];
	ParamsObject->MarkFieldTouched(GET_MEMBER_NAME_CHECKED(UModioUgcProfileParamsObject, ListingImage));
	ParamsObject->RefreshListingImage();
}

const FSlateBrush* FModioUgcProfileDetails::GetListingImageBrush() const
{
	const UModioUgcProfileParamsObject* ParamsObject = Params.Get();
	if (!ParamsObject)
	{
		return nullptr;
	}

	// A chosen image is only previewed if it could be read; otherwise the current logo (if editing) is
	const FString ChosenImage = ParamsObject->GetListingImagePath();
	const bool bShowChosenImage = !ChosenImage.IsEmpty();
	const FString ImagePath = !bShowChosenImage ? ParamsObject->CurrentLogoPath
							  : ParamsObject->GetListingImageSize() != FIntPoint::ZeroValue ? ChosenImage
																							: FString();
	if (ImagePath.IsEmpty())
	{
		return nullptr;
	}

	if (!ListingImageBrush.IsValid() || ListingImageBrush->GetResourceName() != FName(*ImagePath))
	{
		const FVector2D ImageSize =
			bShowChosenImage ? FVector2D(ParamsObject->GetListingImageSize()) : FVector2D(320.f, 180.f);
		ListingImageBrush = MakeShared<FSlateDynamicImageBrush>(FName(*ImagePath), ImageSize);
	}
	return ListingImageBrush.Get();
}

#undef LOCTEXT_NAMESPACE

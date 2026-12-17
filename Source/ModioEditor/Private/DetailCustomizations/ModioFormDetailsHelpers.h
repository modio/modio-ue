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
#include "DetailCategoryBuilder.h"
#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "IDetailPropertyRow.h"
#include "PropertyHandle.h"
#include "Styling/StyleColors.h"
#include "UObject/WeakObjectPtr.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

/**
 * Rows shared by the mod.io editor forms. ParamsType is the form's params object, which provides
 * GetFieldError(FName), ShouldShowFieldError(FName) and MarkFieldTouched(FName).
 */
namespace ModioFormDetails
{
	constexpr float ValueMinWidth = 250.f;

	/**
	 * Adds a property with a custom label and tooltip, and its error shown beneath its value.
	 * @param HintText Shown beneath the value while it isn't empty.
	 */
	template<typename ParamsType>
	void AddProperty(IDetailCategoryBuilder& Category, const TSharedRef<IPropertyHandle>& Property, const FText& Label,
					 const FText& ToolTip, const TAttribute<bool>& IsEnabled, TWeakObjectPtr<ParamsType> WeakParams,
					 TSharedPtr<SWidget> ValueWidget = nullptr, TAttribute<FText> HintText = TAttribute<FText>(),
					 bool bHintIsWarning = false)
	{
		IDetailPropertyRow& Row = Category.AddProperty(Property);
		Row.ToolTip(ToolTip);
		Row.OverrideResetToDefault(FResetToDefaultOverride::Hide());

		TSharedPtr<SWidget> DefaultNameWidget;
		TSharedPtr<SWidget> DefaultValueWidget;
		Row.GetDefaultWidgets(DefaultNameWidget, DefaultValueWidget);

		const FName PropertyName = Property->GetProperty() ? Property->GetProperty()->GetFName() : NAME_None;
		auto GetError = [WeakParams, PropertyName]() {
			const ParamsType* ParamsObject = WeakParams.Get();
			return ParamsObject && ParamsObject->ShouldShowFieldError(PropertyName)
					   ? ParamsObject->GetFieldError(PropertyName)
					   : FText::GetEmpty();
		};

		// clang-format off
		Row.CustomWidget()
		.IsEnabled(IsEnabled)
		.NameContent()
		.VAlign(VAlign_Top)
		[
			SNew(SBox)
			.Padding(FMargin(0.f, 4.f))
			[
				SNew(STextBlock)
				.Text(Label)
				.ToolTipText(ToolTip)
				.Font(IDetailLayoutBuilder::GetDetailFont())
			]
		]
		.ValueContent()
		.HAlign(HAlign_Fill)
		.MinDesiredWidth(ValueMinWidth)
		.MaxDesiredWidth(TOptional<float>())
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, 2.f))
			[
				ValueWidget.IsValid() ? ValueWidget.ToSharedRef() : DefaultValueWidget.ToSharedRef()
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(HintText)
				.Visibility_Lambda([HintText]() {
					return HintText.Get().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
				})
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.ColorAndOpacity(bHintIsWarning ? FSlateColor(FStyleColors::Warning) : FSlateColor::UseSubduedForeground())
				.AutoWrapText(true)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(FMargin(0.f, 0.f, 0.f, 2.f))
			[
				SNew(STextBlock)
				.Text_Lambda(GetError)
				.Visibility_Lambda([GetError]() {
					return GetError().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible;
				})
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.ColorAndOpacity(FStyleColors::Error)
				.AutoWrapText(true)
			]
		];
		// clang-format on
	}

	/** A text box that updates the field as it's typed in, so validation responds immediately. */
	template<typename ParamsType>
	TSharedRef<SWidget> MakeTextBox(TWeakObjectPtr<ParamsType> WeakParams, FString ParamsType::* Field,
									FName PropertyName, TAttribute<FText> HintText, bool bMultiLine = false)
	{
		// Bound rather than set once, so prefilled values are shown
		auto GetText = [WeakParams, Field]() {
			const ParamsType* ParamsObject = WeakParams.Get();
			return ParamsObject ? FText::FromString(ParamsObject->*Field) : FText::GetEmpty();
		};
		auto OnTextChanged = [WeakParams, Field, PropertyName](const FText& NewText) {
			if (ParamsType* ParamsObject = WeakParams.Get())
			{
				ParamsObject->*Field = NewText.ToString();
				ParamsObject->MarkFieldTouched(PropertyName);
			}
		};

		if (!bMultiLine)
		{
			return SNew(SEditableTextBox)
				.Text_Lambda(GetText)
				.HintText(HintText)
				.Font(IDetailLayoutBuilder::GetDetailFont())
				.OnTextChanged_Lambda(OnTextChanged);
		}

		return SNew(SBox).MinDesiredHeight(48.f).MaxDesiredHeight(160.f)[SNew(SMultiLineEditableTextBox)
																			 .Text_Lambda(GetText)
																			 .HintText(HintText)
																			 .Font(IDetailLayoutBuilder::GetDetailFont())
																			 .AutoWrapText(true)
																			 .OnTextChanged_Lambda(OnTextChanged)];
	}
} // namespace ModioFormDetails

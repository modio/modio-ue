/*
 *  Copyright (C) 2024-2026 mod.io Pty Ltd. <https://mod.io>
 *
 *  This file is part of the mod.io UE Plugin.
 *
 *  Distributed under the MIT License. (See accompanying file LICENSE or
 *   view online at <https://github.com/modio/modio-ue/blob/main/LICENSE>)
 *
 */

#include "WindowManager.h"

#include "ModioEditorWindowStyle.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Misc/EngineVersionComparison.h"
#if UE_VERSION_OLDER_THAN(5, 3, 0)
	#include "DesktopPlatform/Public/DesktopPlatformModule.h"
	#include "DesktopPlatform/Public/IDesktopPlatform.h"
#else
	#include "DesktopPlatformModule.h"
	#include "IDesktopPlatform.h"
#endif
#include "EditorDirectories.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/Paths.h"
#include "Styling/AppStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SModioEditorWindowCompoundWidget.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FName MainWindowId(TEXT("ModioEditorMainWindow"));
	constexpr float DesiredWindowWidth = 1280.0f;
	constexpr float DesiredWindowHeight = 720.0f;
}

void WindowManager::BringWindowToFront(bool bForce /*= false*/)
{
   BringWindowToFront(MainWindowId, bForce);
}

void WindowManager::BringWindowToFront(const FName& WindowId, bool bForce /*= false*/)
{
  TSharedPtr<SWindow> ExistingWindow = GetWindowById(WindowId);
	if (ExistingWindow.IsValid())
	{
		ExistingWindow->BringToFront(bForce);
	}
}

void WindowManager::BringOwningWindowToFront(const TSharedRef<SWidget>& Widget, bool bForce /*= false*/)
{
	TSharedPtr<SWindow> OwningWindow = FSlateApplication::Get().FindWidgetWindow(Widget);
	if (OwningWindow.IsValid())
	{
		OwningWindow->BringToFront(bForce);
	}
}

TSharedPtr<SWindow> WindowManager::OpenWindowInternal(bool bIsEditorWindow, FModioEditor* EditorContext, TSharedPtr<SWidget> Widget,
	const FText& WindowTitle, const FName& WindowId, bool bAutosize, TOptional<FVector2D> ClientSize)
{
	if (!Widget.IsValid())
	{
		return nullptr;
	}

	const FName ResolvedWindowId = WindowId.IsNone() ? MainWindowId : WindowId;
	return OpenTrackedWindow(ResolvedWindowId, Widget.ToSharedRef(), WindowTitle, bIsEditorWindow, EditorContext,
							 bAutosize, ClientSize);
}

TSharedPtr<SWindow> WindowManager::OpenDialogWindow(FModioEditor* EditorContext, TSharedPtr<SWidget> Widget,
	const FText& WindowTitle, const FName& WindowId, TOptional<FVector2D> ClientSize, bool bShowModInfo)
{
	if (!Widget.IsValid())
	{
		return nullptr;
	}

	TSharedRef<SWidget> DialogContent = SNew(SModioEditorWindowCompoundWidget)
		.ContentWidget(Widget)
		.EditorContext(EditorContext)
		.ShowModInfo(bShowModInfo);

	return OpenWindowInternal(false, EditorContext, DialogContent, WindowTitle, WindowId, !ClientSize.IsSet(),
							  ClientSize);
}

bool WindowManager::IsWindowOpen(const FName& WindowId) const
{
	return GetWindowById(WindowId).IsValid();
}

FPropertyEditorModule& WindowManager::GetPropertyModule()
{
	return FModuleManager::GetModuleChecked<FPropertyEditorModule>(PROPERTY_EDITOR);
}

namespace
{
	FString GetPickerDefaultPath(const FString& DefaultPath)
	{
		return DefaultPath.IsEmpty() ? FEditorDirectories::Get().GetLastDirectory(ELastDirectory::GENERIC_OPEN)
									 : DefaultPath;
	}
} // namespace

FString WindowManager::OpenFolderDialog(const FString& Title, const FString& DefaultPath)
{
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	FString PickedFolder;
	if (!DesktopPlatform ||
		!DesktopPlatform->OpenDirectoryDialog(FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
											  Title, GetPickerDefaultPath(DefaultPath), PickedFolder))
	{
		return FString();
	}

	PickedFolder = FPaths::ConvertRelativePathToFull(PickedFolder);
	FPaths::NormalizeDirectoryName(PickedFolder);
	FEditorDirectories::Get().SetLastDirectory(ELastDirectory::GENERIC_OPEN, PickedFolder);
	return PickedFolder;
}

TArray<FString> WindowManager::OpenFileDialog(const FString& Title, const FString& Filters,
											  bool bAllowMultipleSelection, const FString& DefaultPath)
{
	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	TArray<FString> PickedFiles;
	if (!DesktopPlatform ||
		!DesktopPlatform->OpenFileDialog(FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr), Title,
										 GetPickerDefaultPath(DefaultPath), FString(), Filters,
										 bAllowMultipleSelection ? EFileDialogFlags::Multiple : EFileDialogFlags::None,
										 PickedFiles))
	{
		return {};
	}

	for (FString& PickedFile : PickedFiles)
	{
		PickedFile = FPaths::ConvertRelativePathToFull(PickedFile);
	}
	if (PickedFiles.Num() > 0)
	{
		FEditorDirectories::Get().SetLastDirectory(ELastDirectory::GENERIC_OPEN, FPaths::GetPath(PickedFiles[0]));
	}
	return PickedFiles;
}

void WindowManager::CloseWindow()
{
   CloseWindow(MainWindowId);
}

void WindowManager::CloseWindow(const FName& WindowId)
{
	TSharedPtr<SWindow> ExistingWindow = GetWindowById(WindowId);
	if (ExistingWindow.IsValid())
	{
		// Untracked before destruction is requested, as it may be deferred, so the id can be reused straight away
		UntrackWindow(WindowId, ExistingWindow.ToSharedRef());
		ExistingWindow->RequestDestroyWindow();
	}
}

void WindowManager::UntrackWindow(const FName& WindowId, const TSharedRef<SWindow>& Window)
{
	// A window closing after its id has been reused mustn't untrack the window that reused it
	const TSharedPtr<SWindow>* TrackedWindow = Windows.Find(WindowId);
	if (!TrackedWindow || TrackedWindow->Get() != &Window.Get())
	{
		return;
	}

	if (TSharedPtr<SModioEditorWindowCompoundWidget>* ExistingRootWidget = RootWidgets.Find(WindowId))
	{
		if (RootWidget == *ExistingRootWidget)
		{
			RootWidget = nullptr;
		}

		RootWidgets.Remove(WindowId);
	}

	// The Selected UGC is deliberately kept when windows close, so other tools can act on it
	WindowEditorContexts.Remove(WindowId);

	Windows.Remove(WindowId);
}

FName WindowManager::ResolveWindowId(const FName& RequestedWindowId)
{
	if (!RequestedWindowId.IsNone())
	{
		return RequestedWindowId;
	}

	FName GeneratedId;
	do
	{
		GeneratedId = FName(*FString::Printf(TEXT("ModioWindow_%d"), ++AnonymousWindowCounter));
	}
	while (Windows.Contains(GeneratedId));

	return GeneratedId;
}

TSharedPtr<SWindow> WindowManager::OpenTrackedWindow(const FName& ResolvedWindowId, TSharedRef<SWidget> ContentWidget,
	const FText& WindowTitle, bool bStandardWindow, FModioEditor* EditorContext, bool bAutosize,
	TOptional<FVector2D> ClientSize)
{
	TSharedPtr<SWindow> ExistingWindow = GetWindowById(ResolvedWindowId);
	if (ExistingWindow.IsValid())
	{
		ExistingWindow->ShowWindow();
		ExistingWindow->BringToFront(true);
		return ExistingWindow;
	}

	const FSlateBrush* WhiteCogBrush = FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_WhiteCog);
	const FSlateBrush* FallbackIconBrush = FAppStyle::Get().GetBrush("AppIcon.Small");

	// Window sizing depending on the type, and available space
	FSlateRect WorkAreaRect = FSlateApplicationBase::Get().GetPreferredWorkArea();
	FVector2D DisplaySize(WorkAreaRect.Right - WorkAreaRect.Left, WorkAreaRect.Bottom - WorkAreaRect.Top);
	FVector2D WindowSize(FMath::Min(DesiredWindowWidth, FMath::Max(100.0f, DisplaySize.X)),
						 FMath::Min(DesiredWindowHeight, FMath::Max(100.0f, DisplaySize.Y)));

	if (ClientSize.IsSet())
	{
		WindowSize = FVector2D(FMath::Min(ClientSize->X, DisplaySize.X), FMath::Min(ClientSize->Y, DisplaySize.Y));
	}

	TSharedPtr<SModioEditorWindowCompoundWidget> LocalRootWidget;
	TSharedRef<SWidget> FinalContent = ContentWidget;
	if (bStandardWindow)
	{
		FinalContent = SAssignNew(LocalRootWidget, SModioEditorWindowCompoundWidget)
			.ContentWidget(ContentWidget)
			.EditorContext(EditorContext);

		// We care more about vertical real estate for our tooling, stretch it a bit more if we can
		WindowSize.Y = FMath::Max(DesiredWindowHeight, DisplaySize.Y * 0.8f);
	}

	TSharedPtr<SWindow> NewWindow = SNew(SWindow)
		.Title(FText::Format(FText::FromString(TEXT("mod.io - {0}")), WindowTitle))
		.CreateTitleBar(false)
		.bDragAnywhere(true)
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		.HasCloseButton(true)
		.ClientSize(WindowSize)
		.SizingRule(bAutosize ? ESizingRule::Autosized : ESizingRule::UserSized)
		.AutoCenter(EAutoCenter::PreferredWorkArea)
		.ScreenPosition(FVector2D(0, 0))
		.LayoutBorder(FMargin(3.f))
	[
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBorder)
			.BorderImage(FModioEditorWindowStyle::GetBrush(FModioEditorWindowStyle::BrushName_HeaderBackground))
			.Padding(FMargin(8.f, 6.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox)
					.WidthOverride(32.f)
					.HeightOverride(32.f)
					[
						SNew(SImage)
						.Image(WhiteCogBrush ? WhiteCogBrush : FallbackIconBrush)
					]
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.0f)
				.HAlign(HAlign_Center)
				.VAlign(VAlign_Center)
				.Padding(FMargin(8.f, 0.f, 8.f, 0.f))
				[
					SNew(STextBlock)
					.Text(WindowTitle)
					.Font(FModioEditorWindowStyle::GetFontStyle(FModioEditorWindowStyle::FontName_HeaderLarge))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SButton)
					.ButtonStyle(&FAppStyle::Get().GetWidgetStyle<FButtonStyle>("SimpleButton"))
					.ContentPadding(FMargin(8.f, 2.f))
					.OnClicked_Lambda([this, ResolvedWindowId]()
					{
						CloseWindow(ResolvedWindowId);
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("X")))
					]
				]
			]
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		[
			FinalContent
		]
	];

	if (bStandardWindow)
	{
		RootWidget = LocalRootWidget;
		RootWidgets.Add(ResolvedWindowId, LocalRootWidget);
		WindowEditorContexts.Add(ResolvedWindowId, EditorContext);
	}

	Windows.Add(ResolvedWindowId, NewWindow);
	NewWindow->SetOnWindowClosed(FOnWindowClosed::CreateLambda([this, ResolvedWindowId](const TSharedRef<SWindow>& WindowRef)
	{
		UntrackWindow(ResolvedWindowId, WindowRef);
	}));

	FSlateApplication::Get().AddWindow(NewWindow.ToSharedRef(), false);

	if (bAutosize)
	{
		// Measure the content up-front so the dialog opens centred at its real size, rather than at the default
		// window size and then shrinking towards its top-left corner
		NewWindow->SlatePrepass(FSlateApplication::Get().GetApplicationScale() * NewWindow->GetDPIScaleFactor());
		const FVector2D DesiredSize = NewWindow->GetDesiredSizeDesktopPixels();
		NewWindow->Resize(DesiredSize);
		NewWindow->MoveWindowTo(FVector2D(WorkAreaRect.Left, WorkAreaRect.Top) + (DisplaySize - DesiredSize) * 0.5f);
	}

	NewWindow->ShowWindow();
	NewWindow->BringToFront(true);

	return NewWindow;
}

TSharedPtr<SWindow> WindowManager::GetWindowById(const FName& WindowId) const
{
	const TSharedPtr<SWindow>* ExistingWindow = Windows.Find(WindowId);
	if (ExistingWindow && ExistingWindow->IsValid())
	{
		return *ExistingWindow;
	}

	return nullptr;
}

TSharedPtr<SWindow> WindowManager::GetDialogParentWindow() const
{
	TSharedPtr<SWindow> MainWindow = GetWindowById(MainWindowId);
	if (MainWindow.IsValid())
	{
		return MainWindow;
	}

	for (const TPair<FName, TSharedPtr<SWindow>>& Entry : Windows)
	{
		if (Entry.Value.IsValid())
		{
			return Entry.Value;
		}
	}

	return nullptr;
}

void WindowManager::RegisterCustomClassLayout(FName ClassName, FOnGetDetailCustomizationInstance DetailLayoutDelegate)
{
	check(ClassName != NAME_None);
	RegisteredClassNames.Add(ClassName);
	GetPropertyModule().RegisterCustomClassLayout(ClassName, DetailLayoutDelegate);
}

void WindowManager::RegisterObjectCustomizations()
{

}

void WindowManager::UnregisterObjectCustomizations()
{
	if (FModuleManager::Get().IsModuleLoaded(PROPERTY_EDITOR))
	{
		FPropertyEditorModule& PropertyModule = GetPropertyModule();
		for (auto registry = RegisteredClassNames.CreateConstIterator(); registry; ++registry)
		{
			if (registry->IsValid())
			{
				PropertyModule.UnregisterCustomClassLayout(*registry);
			}
		}
		PropertyModule.NotifyCustomizationModuleChanged();
	}
}
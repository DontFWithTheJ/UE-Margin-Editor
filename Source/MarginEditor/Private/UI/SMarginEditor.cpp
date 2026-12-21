#include "UI/SMarginEditor.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/MessageDialog.h"
#include "UObject/UnrealType.h"
#include "PropertyHandle.h"
#include "Rendering/DrawElements.h"
#include "ScopedTransaction.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "UI/SMarginPreview.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Colors/SColorPicker.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
    TWeakPtr<SWindow> EditorWindow;

    const TCHAR* MarginColorConfigSection =
        TEXT("MarginEditor");

    const TCHAR* BackgroundColorConfigKey =
        TEXT("BackgroundColorPreset");

    const TCHAR* GuideColorConfigKey =
        TEXT("GuideColorPreset");

    const TCHAR* CanvasColorConfigKey =
        TEXT("CanvasColorPreset");

    const TCHAR* CloseWindowOnApplyConfigKey =
        TEXT("CloseWindowOnApply");

    const TCHAR* PreviewPanelVisibleConfigKey =
        TEXT("PreviewPanelVisible");

    FLinearColor ContrastInk(const FLinearColor& Color)
    {
        const float Luminance = 0.2126f * Color.R + 0.7152f * Color.G + 0.0722f * Color.B;
        return Luminance > 0.179f ? FLinearColor::Black : FLinearColor::White;
    }
}

void SMarginEditor::OpenEditorWindow(
    const FSlateBrush& InBrush,
    const TSharedPtr<IPropertyHandle>& InLeftHandle,
    const TSharedPtr<IPropertyHandle>& InTopHandle,
    const TSharedPtr<IPropertyHandle>& InRightHandle,
    const TSharedPtr<IPropertyHandle>& InBottomHandle,
    const TSharedPtr<SWindow>& InParentWindow
)
{
    if (TSharedPtr<SWindow> ExistingWindow = EditorWindow.Pin())
    {
        if (ExistingWindow->IsWindowMinimized())
        {
            ExistingWindow->Restore();
        }

        ExistingWindow->BringToFront(
            true
        );

        return;
    }

    TSharedRef<SMarginEditor> Editor =
        SNew(SMarginEditor)
        .Brush(
            InBrush
        )
        .LeftHandle(
            InLeftHandle
        )
        .TopHandle(
            InTopHandle
        )
        .RightHandle(
            InRightHandle
        )
        .BottomHandle(
            InBottomHandle
        );

    const FWindowStyle& WindowStyle =
        FAppStyle::Get().GetWidgetStyle<FWindowStyle>(
            TEXT("Window")
        );

    TArray<UObject*> Owners;
    InLeftHandle->GetOuterObjects(Owners);
    const FText WindowTitle = Owners.Num() == 1 && IsValid(Owners[0])
        ? FText::Format(NSLOCTEXT("MarginEditor", "BrushWindowTitle", "Margin Editor - {0}"), FText::FromString(Owners[0]->GetName()))
        : NSLOCTEXT("MarginEditor", "WindowTitle", "Margin Editor");

    TSharedRef<SWindow> Window =
        SNew(SWindow)
        .Title(WindowTitle)
        .MinWidth(960.0f)
        .MinHeight(480.0f)
        .ClientSize(
            FVector2D(
                1320.0f,
                800.0f
            )
        )
        .SizingRule(
            ESizingRule::UserSized
        )
        .Style(
            &WindowStyle
        )
        .SupportsMinimize(
            true
        )
        .SupportsMaximize(
            true
        )
        .HasCloseButton(
            true
        )
        .UseOSWindowBorder(
            false
        )
        .CreateTitleBar(
            true
        )
        .FocusWhenFirstShown(
            true
        )
        .SaneWindowPlacement(
            true
        )
        [
            Editor
        ];

    EditorWindow = Window;
    Window->SetOnWindowClosed(FOnWindowClosed::CreateLambda([](const TSharedRef<SWindow>& Closed)
    {
        if (EditorWindow.Pin() == Closed) { EditorWindow.Reset(); }
    }));

    if (InParentWindow.IsValid())
    {
        FSlateApplication::Get().AddWindowAsNativeChild(
            Window,
            InParentWindow.ToSharedRef(),
            true
        );
    }
    else
    {
        FSlateApplication::Get().AddWindow(
            Window,
            true
        );
    }
}

void SMarginEditor::Construct(
    const FArguments& InArgs
)
{
    Brush = InArgs._Brush;
    Resource.Reset(Brush.GetResourceObject());
    InitialSize = FVector2D(GetSourceWidth(), GetSourceHeight());

    PreviewPanelBrush =
        MakeUnique<FSlateRoundedBoxBrush>(
            PreviewPanelColor,
            10.0f
        );

    ZoomControlBrush =
        MakeUnique<FSlateRoundedBoxBrush>(
            ZoomControlColor,
            10.0f
        );

    EditorButtonNormalBrush =
        MakeUnique<FSlateRoundedBoxBrush>(
            PreviewCloseButtonColor,
            7.0f
        );

    EditorButtonHoveredBrush =
        MakeUnique<FSlateRoundedBoxBrush>(
            PreviewCloseButtonColor,
            7.0f
        );

    EditorButtonPressedBrush =
        MakeUnique<FSlateRoundedBoxBrush>(
            PreviewCloseButtonColor,
            7.0f
        );

    ColorDropdownItemBrush =
        MakeUnique<FSlateRoundedBoxBrush>(
            DropdownItemColor,
            5.0f
        );

    LeftHandle =
        InArgs._LeftHandle;

    TopHandle =
        InArgs._TopHandle;

    RightHandle =
        InArgs._RightHandle;

    BottomHandle =
        InArgs._BottomHandle;

    ValueUnitOptions.Reset();

    ValueUnitOptions.Add(
        MakeShared<EValueUnit>(
            EValueUnit::Pixels
        )
    );

    ValueUnitOptions.Add(
        MakeShared<EValueUnit>(
            EValueUnit::Normalized
        )
    );

    ValueUnitOptions.Add(
        MakeShared<EValueUnit>(
            EValueUnit::Percentage
        )
    );

    SelectedValueUnit =
        ValueUnitOptions[0];

    ValueUnit =
        EValueUnit::Pixels;

    auto AddColorPreset =
        [](
            TArray<TSharedPtr<FColorPreset>>& Options,
            const TCHAR* Name,
            const FLinearColor& Color,
            const FLinearColor& TextColor
        )
        {
            TSharedPtr<FColorPreset> Preset =
                MakeShared<FColorPreset>();

            Preset->Name =
                FText::FromString(
                    Name
                );

            Preset->Color =
                Color;

            Preset->TextColor =
                ContrastInk(Color);

            Options.Add(
                Preset
            );

            return Preset;
        };

    BackgroundColorOptions.Reset();
    GuideColorOptions.Reset();
    CanvasColorOptions.Reset();

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Unreal Dark"),
        FLinearColor(
            0.055f,
            0.060f,
            0.070f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Deep Blue"),
        FLinearColor(
            0.035f,
            0.075f,
            0.16f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Deep Teal"),
        FLinearColor(
            0.035f,
            0.12f,
            0.11f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Deep Purple"),
        FLinearColor(
            0.10f,
            0.045f,
            0.14f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Forest"),
        FLinearColor(
            0.035f,
            0.11f,
            0.065f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Warm Brown"),
        FLinearColor(
            0.14f,
            0.085f,
            0.045f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Cool Light"),
        FLinearColor(
            0.74f,
            0.80f,
            0.88f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        BackgroundColorOptions,
        TEXT("Warm Light"),
        FLinearColor(
            0.88f,
            0.84f,
            0.76f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Red"),
        FLinearColor(
            1.0f,
            0.0f,
            0.0f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Blue"),
        FLinearColor(
            0.10f,
            0.50f,
            1.0f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Cyan"),
        FLinearColor(
            0.0f,
            0.88f,
            1.0f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Green"),
        FLinearColor(
            0.10f,
            1.0f,
            0.25f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Yellow"),
        FLinearColor(
            1.0f,
            0.85f,
            0.05f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Orange"),
        FLinearColor(
            1.0f,
            0.42f,
            0.04f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("White"),
        FLinearColor::White,
        FLinearColor::Black
    );

    AddColorPreset(
        GuideColorOptions,
        TEXT("Black"),
        FLinearColor::Black,
        FLinearColor::White
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("White"),
        FLinearColor(
            0.94f,
            0.94f,
            0.94f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Cool White"),
        FLinearColor(
            0.88f,
            0.91f,
            0.96f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Warm White"),
        FLinearColor(
            0.94f,
            0.91f,
            0.85f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Light Gray"),
        FLinearColor(
            0.72f,
            0.74f,
            0.78f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Soft Blue"),
        FLinearColor(
            0.62f,
            0.76f,
            0.90f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Soft Green"),
        FLinearColor(
            0.66f,
            0.82f,
            0.70f,
            1.0f
        ),
        FLinearColor::Black
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Dark Gray"),
        FLinearColor(
            0.12f,
            0.13f,
            0.15f,
            1.0f
        ),
        FLinearColor::White
    );

    AddColorPreset(
        CanvasColorOptions,
        TEXT("Dark Blue"),
        FLinearColor(
            0.07f,
            0.14f,
            0.25f,
            1.0f
        ),
        FLinearColor::White
    );

    SelectedBackgroundColor =
        LoadColorPreset(
            EColorSelector::Background,
            BackgroundColorOptions
        );

    SelectedGuideColor =
        LoadColorPreset(
            EColorSelector::Guide,
            GuideColorOptions
        );

    SelectedCanvasColor =
        LoadColorPreset(
            EColorSelector::Canvas,
            CanvasColorOptions
        );

    if (GConfig)
    {
        GConfig->GetBool(MarginColorConfigSection, TEXT("PushGuides"), bPushGuides, GEditorPerProjectIni);
        GConfig->GetBool(MarginColorConfigSection, TEXT("ColorsExpanded"), bColorsExpanded, GEditorPerProjectIni);
    }
    LoadCloseWindowOnApplySetting();
    LoadPreviewPanelVisibleSetting();

    PreviewProgress = bPreviewPanelVisible ? 1.0f : 0.0f;
    PreviewPanelWidth =
        bPreviewPanelVisible
            ? PreviewPanelExpandedWidth
            : 0.0f;

    ApplyColorPreset(
        EColorSelector::Background,
        SelectedBackgroundColor
    );

    ApplyColorPreset(
        EColorSelector::Guide,
        SelectedGuideColor
    );

    ApplyColorPreset(
        EColorSelector::Canvas,
        SelectedCanvasColor
    );

    NumericInterface =
        MakeShared<
            TDefaultNumericTypeInterface<float>
        >();

    NumericInterface->SetMinFractionalDigits(
        TAttribute<TOptional<int32>>(
            TOptional<int32>(
                GetMinFractionalDigits()
            )
        )
    );

    NumericInterface->SetMaxFractionalDigits(
        TAttribute<TOptional<int32>>(
            TOptional<int32>(
                GetMaxFractionalDigits()
            )
        )
    );

    ReadPropertyValues();

    SAssignNew(
        PreviewWidget,
        SMarginPreview
    )
    .Brush(
        Brush
    )
    .SourceWidth(
        GetSourceWidth()
    )
    .SourceHeight(
        GetSourceHeight()
    )
    .LeftMargin(
        LeftMargin
    )
    .TopMargin(
        TopMargin
    )
    .RightMargin(
        RightMargin
    )
    .BottomMargin(
        BottomMargin
    )
    .AnimationSpeed(
        PreviewStretchAnimationSpeed
    )
    .BaseMaxSize(
        PreviewBaseMaxSize
    )
    .StretchMaxScale(
        PreviewStretchMaxScale
    )
    .CardGap(
        PreviewCardGap
    )
    .CardPadding(
        PreviewCardPadding
    )
    .LabelHeight(
        PreviewLabelHeight
    )
    .CardColor(
        PreviewCardColor
    )
    .TextColor(
        PreviewTextColor
    );

    const FSlateFontInfo BoldFont =
        FCoreStyle::Get().GetFontStyle(
            TEXT("BoldFont")
        );

    const FLinearColor ApplyTextColor = FLinearColor::White;


    TSharedRef<SWidget> PreviewPanel =
        SNew(SBorder)
        .BorderImage(
            PreviewPanelBrush.Get()
        )
        .Padding(
            10.0f
        )
        .Clipping(
            EWidgetClipping::ClipToBounds
        )
        [
            SNew(SVerticalBox)

            + SVerticalBox::Slot()
            .AutoHeight()
            [
                SAssignNew(PreviewHeader, SHorizontalBox)

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .VAlign(
                    VAlign_Center
                )
                [
                    SNew(STextBlock)
                    .Text(
                        FText::FromString(
                            TEXT("Margin Preview")
                        )
                    )
                    .Font(
                        BoldFont
                    )
                    .ColorAndOpacity(
                        this,
                        &SMarginEditor::GetPreviewPanelTextColor
                    )
                ]

                + SHorizontalBox::Slot()
                .AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
                [
                    SNew(SButton)
                    .ButtonStyle(&EditorButtonStyle)
                    .HAlign(HAlign_Center).VAlign(VAlign_Center)
                    .ForegroundColor(this, &SMarginEditor::GetPreviewCloseButtonTextColor)
                    .Text_Lambda([this]()
                    {
                        return PreviewWidget->IsPaused() ? NSLOCTEXT("MarginEditor", "Resume", "Resume")
                            : NSLOCTEXT("MarginEditor", "Pause", "Pause");
                    })
                    .ToolTipText(NSLOCTEXT("MarginEditor", "PauseHint", "Pause or resume all three previews."))
                    .OnClicked_Lambda([this]()
                    {
                        PreviewWidget->TogglePause();
                        if (!PreviewWidget->IsPaused()) { StartPreviewTimer(); }
                        return FReply::Handled();
                    })
                ]
                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(
                    VAlign_Center
                )
                [
                    SNew(SButton)
                    .ButtonStyle(
                        &EditorButtonStyle
                    )
                    .ForegroundColor(
                        this,
                        &SMarginEditor::GetPreviewCloseButtonTextColor
                    )
                    .ContentPadding(
                        FMargin(
                            7.0f,
                            2.0f
                        )
                    )
                    .ToolTipText(FText::FromString(TEXT("Hide preview")))
                    [
                        SNew(SBox)
                        .HAlign(
                            HAlign_Center
                        )
                        .VAlign(
                            VAlign_Center
                        )
                        [
                            SNew(STextBlock)
                            .Text(
                                FText::FromString(
                                    TEXT("X")
                                )
                            )
                            .Font(
                                BoldFont
                            )
                            .ColorAndOpacity(
                                this,
                                &SMarginEditor::GetPreviewCloseButtonTextColor
                            )
                        ]
                    ]
                    .OnClicked(
                        this,
                        &SMarginEditor::OnPreviewToggleClicked
                    )
                ]
            ]

            + SVerticalBox::Slot()
            .FillHeight(
                1.0f
            )
            .HAlign(
                HAlign_Fill
            )
            .VAlign(
                VAlign_Fill
            )
            .Padding(
                0.0f,
                8.0f,
                0.0f,
                0.0f
            )
            [
                PreviewWidget.ToSharedRef()
            ]
        ];

    SAssignNew(
        PreviewPanelContainer,
        SBox
    )
    .Visibility(bPreviewPanelVisible ? EVisibility::Visible : EVisibility::Collapsed)
    .WidthOverride(PreviewPanelExpandedWidth)
    .HAlign(
        HAlign_Fill
    )
    .VAlign(
        VAlign_Fill
    )
    .Clipping(
        EWidgetClipping::ClipToBounds
    )
    [
        PreviewPanel
    ];

    auto MakeColorSelector =
        [this, BoldFont](
            const FText& Label,
            TArray<TSharedPtr<FColorPreset>>& Options,
            TSharedPtr<FColorPreset>& Selected,
            EColorSelector Selector
        )
        -> TSharedRef<SWidget>
        {
            return
                SNew(SHorizontalBox)

                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(
                    VAlign_Center
                )
                .Padding(
                    0.0f,
                    0.0f,
                    6.0f,
                    0.0f
                )
                [
                    SNew(STextBlock)
                    .Text(
                        Label
                    )
                    .Font(
                        BoldFont
                    )
                    .ColorAndOpacity(
                        this,
                        &SMarginEditor::GetEditorTextColor
                    )
                ]

                + SHorizontalBox::Slot()
                .AutoWidth().Padding(0, 0, 5, 0)
                [
                    SNew(SButton)
                    .ButtonStyle(&CustomColorButtonStyle)
                    .HAlign(HAlign_Center).VAlign(VAlign_Center)
                    .ContentPadding(FMargin(5, 0))
                    .ForegroundColor(this, &SMarginEditor::GetEditorTextColor)
                    .ToolTipText(FText::Format(NSLOCTEXT("MarginEditor", "ChooseColor", "Choose a custom color for {0}"), Label))
                    .OnClicked_Lambda([this, Selector]()
                    {
                        FColorPickerArgs Args;
                        Args.ParentWidget = AsShared();
                        Args.bOnlyRefreshOnOk = true;
                        Args.bUseAlpha = false;
                        Args.InitialColor = Selector == EColorSelector::Background ? BackgroundColor :
                            Selector == EColorSelector::Guide ? GuideColor : PreviewCardColor;
                        Args.OnColorCommitted = FOnLinearColorValueChanged::CreateSP(this, &SMarginEditor::CommitCustomColor, Selector);
                        OpenColorPicker(Args);
                        return FReply::Handled();
                    })
                    [
                        SNew(STextBlock).Font(BoldFont).Justification(ETextJustify::Center)
                        .ColorAndOpacity(this, &SMarginEditor::GetEditorTextColor)
                        .Text(NSLOCTEXT("MarginEditor", "CustomColor", "Custom"))
                    ]
                ]
                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                [
                    SAssignNew(ColorMenus[static_cast<int32>(Selector)], SComboBox<TSharedPtr<FColorPreset>>)
                    .ComboBoxStyle(
                        &EditorComboBoxStyle
                    )
                    .ForegroundColor(
                        this,
                        &SMarginEditor::GetEditorTextColor
                    )
                    .ContentPadding(
                        FMargin(
                            8.0f,
                            4.0f
                        )
                    )
                    .OptionsSource(
                        &Options
                    )
                    .InitiallySelectedItem(
                        Selected
                    )
                    .OnGenerateWidget_Lambda(
                        [BoldFont](
                            TSharedPtr<FColorPreset> Item
                        ) -> TSharedRef<SWidget>
                        {
                            if (!Item.IsValid())
                            {
                                return SNew(STextBlock);
                            }

                            return
                                SNew(SBox)
                                .HeightOverride(
                                    28.0f
                                )
                                .WidthOverride(
                                    220.0f
                                )
                                [
                                    SNew(SOverlay)

                                    + SOverlay::Slot()
                                    [
                                        SNew(SColorBlock)
                                        .Color(
                                            Item->Color
                                        )
                                    ]

                                    + SOverlay::Slot()
                                    .VAlign(
                                        VAlign_Center
                                    )
                                    .Padding(
                                        10.0f,
                                        0.0f
                                    )
                                    [
                                        SNew(STextBlock)
                                        .Text(
                                            Item->Name
                                        )
                                        .Font(
                                            BoldFont
                                        )
                                        .ColorAndOpacity(
                                            Item->TextColor
                                        )
                                    ]
                                ];
                        }
                    )
                    .OnSelectionChanged_Lambda(
                        [this, Selector](
                            TSharedPtr<FColorPreset> NewPreset,
                            ESelectInfo::Type SelectInfo
                        )
                        {
                            if (!NewPreset.IsValid())
                            {
                                return;
                            }

                            ApplyColorPreset(
                                Selector,
                                NewPreset
                            );

                            SaveColorPreset(
                                Selector,
                                NewPreset
                            );

                            Invalidate(
                                EInvalidateWidgetReason::LayoutAndVolatility
                            );
                        }
                    )
                    [
                        SNew(SHorizontalBox)

                        + SHorizontalBox::Slot()
                        .AutoWidth()
                        .VAlign(
                            VAlign_Center
                        )
                        .Padding(
                            0.0f,
                            0.0f,
                            6.0f,
                            0.0f
                        )
                        [
                            SNew(SColorBlock)
                            .Color_Lambda(
                                [this, Selector]()
                                {
                                    switch (Selector)
                                    {
                                        case EColorSelector::Background:
                                        {
                                            return SelectedBackgroundColor.IsValid()
                                                ? SelectedBackgroundColor->Color
                                                : FLinearColor::White;
                                        }

                                        case EColorSelector::Guide:
                                        {
                                            return SelectedGuideColor.IsValid()
                                                ? SelectedGuideColor->Color
                                                : FLinearColor::White;
                                        }

                                        case EColorSelector::Canvas:
                                        {
                                            return SelectedCanvasColor.IsValid()
                                                ? SelectedCanvasColor->Color
                                                : FLinearColor::White;
                                        }

                                        default:
                                        {
                                            return FLinearColor::White;
                                        }
                                    }
                                }
                            )
                            .Size(
                                FVector2D(
                                    18.0f,
                                    18.0f
                                )
                            )
                        ]

                        + SHorizontalBox::Slot()
                        .FillWidth(
                            1.0f
                        )
                        .VAlign(
                            VAlign_Center
                        )
                        [
                            SNew(STextBlock)
                            .Text_Lambda(
                                [this, Selector]()
                                {
                                    return GetSelectedColorPresetText(
                                        Selector
                                    );
                                }
                            )
                            .Font(
                                BoldFont
                            )
                            .ColorAndOpacity(
                                this,
                                &SMarginEditor::GetEditorTextColor
                            )
                        ]
                    ]
                ];
        };

    ChildSlot
    [
        SNew(SBox)
        .Padding(
            12.0f
        )
        .Clipping(
            EWidgetClipping::ClipToBounds
        )
        [
            SNew(SVerticalBox)

            + SVerticalBox::Slot()
            .FillHeight(
                1.0f
            )
            [
                SAssignNew(
                    WorkspaceContainer,
                    SBox
                )
                .Clipping(
                    EWidgetClipping::ClipToBounds
                )
                [
                    SNew(SOverlay)

                    + SOverlay::Slot()
                    [
                        SNew(SBox)
                    ]

                    + SOverlay::Slot()
                    .HAlign(
                        HAlign_Left
                    )
                    .VAlign(
                        VAlign_Bottom
                    )
                    .Padding(
                        0.0f,
                        0.0f,
                        0.0f,
                        8.0f
                    )
                    [
                        SNew(SBox)
                        .WidthOverride(
                            TAttribute<FOptionalSize>::CreateLambda(
                                [this]()
                                {
                                    return FOptionalSize(
                                        FMath::Max(
                                            GetCanvasViewportWidth(),
                                            0.0f
                                        )
                                    );
                                }
                            )
                        )
                        .HAlign(
                            HAlign_Center
                        )
                        [
                            SNew(SHorizontalBox)

                            + SHorizontalBox::Slot()
                            .AutoWidth()
                            [
                                SNew(SBox)
                                .WidthOverride(
                                    460.0f
                                )
                                [
                                    SNew(SBorder)
                                    .BorderImage(
                                        ZoomControlBrush.Get()
                                    )
                                    .Padding(
                                        8.0f,
                                        5.0f
                                    )
                                    [
                                        SNew(SHorizontalBox)

                                        + SHorizontalBox::Slot()
                                        .AutoWidth()
                                        .VAlign(
                                            VAlign_Center
                                        )
                                        [
                                            SNew(SButton)
                                            .ButtonStyle(
                                                &EditorButtonStyle
                                            )
                                            .ForegroundColor(
                                                this,
                                                &SMarginEditor::GetZoomControlButtonTextColor
                                            )
                                            .ContentPadding(
                                                FMargin(
                                                    7.0f,
                                                    1.0f
                                                )
                                            )
                                            .ToolTipText(FText::FromString(TEXT("Zoom out")))
                                            .OnClicked(
                                                this,
                                                &SMarginEditor::OnZoomMinusClicked
                                            )
                                            [
                                                SNew(STextBlock)
                                                .Text(
                                                    FText::FromString(
                                                        TEXT("-")
                                                    )
                                                )
                                                .Font(
                                                    BoldFont
                                                )
                                                .ColorAndOpacity(
                                                    this,
                                                    &SMarginEditor::GetZoomControlButtonTextColor
                                                )
                                            ]
                                        ]

                                        + SHorizontalBox::Slot()
                                        .FillWidth(
                                            1.0f
                                        )
                                        .VAlign(
                                            VAlign_Center
                                        )
                                        .Padding(
                                            8.0f,
                                            0.0f
                                        )
                                        [
                                            SNew(SSlider)
                                            .Style(&ZoomStyle)
                                            .Value(
                                                this,
                                                &SMarginEditor::GetZoomSliderValue
                                            )
                                            .MinValue(
                                                0.0f
                                            )
                                            .MaxValue(
                                                1.0f
                                            )
                                            .StepSize(
                                                0.01f
                                            )
                                            .SliderBarColor(
                                                this,
                                                &SMarginEditor::GetZoomSliderBarColor
                                            )
                                            .SliderHandleColor(
                                                this,
                                                &SMarginEditor::GetZoomSliderHandleColor
                                            )
                                            .OnValueChanged(
                                                this,
                                                &SMarginEditor::OnZoomSliderChanged
                                            )
                                        ]

                                        + SHorizontalBox::Slot()
                                        .AutoWidth()
                                        .VAlign(
                                            VAlign_Center
                                        )
                                        [
                                            SNew(SButton)
                                            .ButtonStyle(
                                                &EditorButtonStyle
                                            )
                                            .ForegroundColor(
                                                this,
                                                &SMarginEditor::GetZoomControlButtonTextColor
                                            )
                                            .ContentPadding(
                                                FMargin(
                                                    7.0f,
                                                    1.0f
                                                )
                                            )
                                            .ToolTipText(FText::FromString(TEXT("Zoom in")))
                                            .OnClicked(
                                                this,
                                                &SMarginEditor::OnZoomPlusClicked
                                            )
                                            [
                                                SNew(STextBlock)
                                                .Text(
                                                    FText::FromString(
                                                        TEXT("+")
                                                    )
                                                )
                                                .Font(
                                                    BoldFont
                                                )
                                                .ColorAndOpacity(
                                                    this,
                                                    &SMarginEditor::GetZoomControlButtonTextColor
                                                )
                                            ]
                                        ]

                                        + SHorizontalBox::Slot()
                                        .AutoWidth()
                                        .VAlign(
                                            VAlign_Center
                                        )
                                        .Padding(
                                            8.0f,
                                            0.0f
                                        )
                                        [
                                            SNew(STextBlock)
                                            .Text(
                                                this,
                                                &SMarginEditor::GetZoomText
                                            )
                                            .Font(
                                                BoldFont
                                            )
                                            .MinDesiredWidth(
                                                48.0f
                                            )
                                            .Justification(
                                                ETextJustify::Center
                                            )
                                            .ColorAndOpacity(
                                                this,
                                                &SMarginEditor::GetZoomControlTextColor
                                            )
                                        ]

                                        + SHorizontalBox::Slot()
                                        .AutoWidth()
                                        .VAlign(
                                            VAlign_Center
                                        )
                                        [
                                            SNew(SButton)
                                            .ButtonStyle(
                                                &EditorButtonStyle
                                            )
                                            .ForegroundColor(
                                                this,
                                                &SMarginEditor::GetZoomControlButtonTextColor
                                            )
                                            .ContentPadding(
                                                FMargin(
                                                    8.0f,
                                                    1.0f
                                                )
                                            )
                                            .ToolTipText(FText::FromString(TEXT("Fit image to canvas")))
                                            .OnClicked(
                                                this,
                                                &SMarginEditor::OnZoomFitClicked
                                            )
                                            [
                                                SNew(STextBlock)
                                                .Text(
                                                    FText::FromString(
                                                        TEXT("Fit")
                                                    )
                                                )
                                                .Font(
                                                    BoldFont
                                                )
                                                .ColorAndOpacity(
                                                    this,
                                                    &SMarginEditor::GetZoomControlButtonTextColor
                                                )
                                            ]
                                        ]
                                    ]
                                ]
                            ]

                            + SHorizontalBox::Slot()
                            .AutoWidth()
                            .VAlign(
                                VAlign_Center
                            )
                            .Padding(
                                12.0f,
                                0.0f,
                                0.0f,
                                0.0f
                            )
                            [
                                SNew(SBox)
                                .Visibility_Lambda([this]()
                                {
                                    return GetCanvasViewportWidth() >= 650.0f ? EVisibility::Visible : EVisibility::Collapsed;
                                })
                                .WidthOverride(
                                    170.0f
                                )
                                [
                                    SNew(STextBlock)
                                    .Text(
                                        FText::FromString(
                                            TEXT("Wheel: zoom\nRight-drag: pan")
                                        )
                                    )
                                    .Font(
                                        BoldFont
                                    )
                                    .AutoWrapText(
                                        true
                                    )
                                    .WrapTextAt(
                                        170.0f
                                    )
                                    .ColorAndOpacity(
                                        this,
                                        &SMarginEditor::GetEditorTextColor
                                    )
                                ]
                            ]
                        ]
                    ]

                    + SOverlay::Slot()
                    .HAlign(
                        HAlign_Right
                    )
                    .VAlign(
                        VAlign_Fill
                    )
                    [
                        PreviewPanelContainer.ToSharedRef()
                    ]
                    + SOverlay::Slot()
                    .HAlign(HAlign_Right).VAlign(VAlign_Top)
                    [
                        SNew(SButton)
                        .Visibility_Lambda([this]()
                        {
                            return !bPreviewPanelVisible && PreviewPanelWidth <= 0.0f ? EVisibility::Visible : EVisibility::Collapsed;
                        })
                        .ButtonStyle(&EditorButtonStyle)
                        .HAlign(HAlign_Center).VAlign(VAlign_Center)
                        .ContentPadding(FMargin(10, 5))
                        .ForegroundColor(this, &SMarginEditor::GetZoomControlButtonTextColor)
                        .Text(NSLOCTEXT("MarginEditor", "ShowPreview", "Show Preview"))
                        .OnClicked(this, &SMarginEditor::OnPreviewToggleClicked)
                    ]
                ]
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            [
                SNew(SHorizontalBox)

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    0.0f,
                    8.0f,
                    6.0f,
                    8.0f
                )
                [
                    SNew(SHorizontalBox)

                    + SHorizontalBox::Slot()
                    .AutoWidth()
                    .VAlign(
                        VAlign_Center
                    )
                    .Padding(
                        0.0f,
                        0.0f,
                        6.0f,
                        0.0f
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Left")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            this,
                            &SMarginEditor::GetEditorTextColor
                        )
                    ]

                    + SHorizontalBox::Slot()
                    .FillWidth(
                        1.0f
                    )
                    [
                        SNew(SBorder)
                        .BorderImage(FAppStyle::GetBrush("NoBrush"))
                        .Padding(0)
                        .ForegroundColor(this, &SMarginEditor::GetEditorTextColor)
                        [
                            SNew(SNumericEntryBox<float>)
                            .SpinBoxStyle(&MarginSpinStyle)
                            .BorderForegroundColor(FSlateColor::UseForeground())
                            .Value(
                                this,
                                &SMarginEditor::GetLeftValue
                            )
                            .MinValue(
                                0.0f
                            )
                            .MaxValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceWidth() - (bPushGuides ? 0.0f : RightMargin),
                                                0.0f
                                            ),
                                            GetSourceWidth()
                                        )
                                    );
                                }
                            )
                            .MinSliderValue(
                                0.0f
                            )
                            .MaxSliderValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceWidth() - (bPushGuides ? 0.0f : RightMargin),
                                                0.0f
                                            ),
                                            GetSourceWidth()
                                        )
                                    );
                                }
                            )
                            .Delta_Lambda(
                                [this]()
                                {
                                    return GetDisplayDelta();
                                }
                            )
                            .MinFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMinFractionalDigits()
                                    );
                                }
                            )
                            .MaxFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMaxFractionalDigits()
                                    );
                                }
                            )
                            .AllowSpin(
                                true
                            )
                            .AllowWheel(
                                false
                            )
                            .TypeInterface(
                                NumericInterface
                            )
                            .OnValueChanged(
                                this,
                                &SMarginEditor::OnLeftValueChanged
                            )
                            .OnValueCommitted(
                                this,
                                &SMarginEditor::OnLeftValueCommitted
                            )
                        ]
                    ]
                ]

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    6.0f,
                    8.0f
                )
                [
                    SNew(SHorizontalBox)

                    + SHorizontalBox::Slot()
                    .AutoWidth()
                    .VAlign(
                        VAlign_Center
                    )
                    .Padding(
                        0.0f,
                        0.0f,
                        6.0f,
                        0.0f
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Top")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            this,
                            &SMarginEditor::GetEditorTextColor
                        )
                    ]

                    + SHorizontalBox::Slot()
                    .FillWidth(
                        1.0f
                    )
                    [
                        SNew(SBorder)
                        .BorderImage(FAppStyle::GetBrush("NoBrush"))
                        .Padding(0)
                        .ForegroundColor(this, &SMarginEditor::GetEditorTextColor)
                        [
                            SNew(SNumericEntryBox<float>)
                            .SpinBoxStyle(&MarginSpinStyle)
                            .BorderForegroundColor(FSlateColor::UseForeground())
                            .Value(
                                this,
                                &SMarginEditor::GetTopValue
                            )
                            .MinValue(
                                0.0f
                            )
                            .MaxValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceHeight() - (bPushGuides ? 0.0f : BottomMargin),
                                                0.0f
                                            ),
                                            GetSourceHeight()
                                        )
                                    );
                                }
                            )
                            .MinSliderValue(
                                0.0f
                            )
                            .MaxSliderValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceHeight() - (bPushGuides ? 0.0f : BottomMargin),
                                                0.0f
                                            ),
                                            GetSourceHeight()
                                        )
                                    );
                                }
                            )
                            .Delta_Lambda(
                                [this]()
                                {
                                    return GetDisplayDelta();
                                }
                            )
                            .MinFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMinFractionalDigits()
                                    );
                                }
                            )
                            .MaxFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMaxFractionalDigits()
                                    );
                                }
                            )
                            .AllowSpin(
                                true
                            )
                            .AllowWheel(
                                false
                            )
                            .TypeInterface(
                                NumericInterface
                            )
                            .OnValueChanged(
                                this,
                                &SMarginEditor::OnTopValueChanged
                            )
                            .OnValueCommitted(
                                this,
                                &SMarginEditor::OnTopValueCommitted
                            )
                        ]
                    ]
                ]

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    6.0f,
                    8.0f
                )
                [
                    SNew(SHorizontalBox)

                    + SHorizontalBox::Slot()
                    .AutoWidth()
                    .VAlign(
                        VAlign_Center
                    )
                    .Padding(
                        0.0f,
                        0.0f,
                        6.0f,
                        0.0f
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Right")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            this,
                            &SMarginEditor::GetEditorTextColor
                        )
                    ]

                    + SHorizontalBox::Slot()
                    .FillWidth(
                        1.0f
                    )
                    [
                        SNew(SBorder)
                        .BorderImage(FAppStyle::GetBrush("NoBrush"))
                        .Padding(0)
                        .ForegroundColor(this, &SMarginEditor::GetEditorTextColor)
                        [
                            SNew(SNumericEntryBox<float>)
                            .SpinBoxStyle(&MarginSpinStyle)
                            .BorderForegroundColor(FSlateColor::UseForeground())
                            .Value(
                                this,
                                &SMarginEditor::GetRightValue
                            )
                            .MinValue(
                                0.0f
                            )
                            .MaxValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceWidth() - (bPushGuides ? 0.0f : LeftMargin),
                                                0.0f
                                            ),
                                            GetSourceWidth()
                                        )
                                    );
                                }
                            )
                            .MinSliderValue(
                                0.0f
                            )
                            .MaxSliderValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceWidth() - (bPushGuides ? 0.0f : LeftMargin),
                                                0.0f
                                            ),
                                            GetSourceWidth()
                                        )
                                    );
                                }
                            )
                            .Delta_Lambda(
                                [this]()
                                {
                                    return GetDisplayDelta();
                                }
                            )
                            .MinFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMinFractionalDigits()
                                    );
                                }
                            )
                            .MaxFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMaxFractionalDigits()
                                    );
                                }
                            )
                            .AllowSpin(
                                true
                            )
                            .AllowWheel(
                                false
                            )
                            .TypeInterface(
                                NumericInterface
                            )
                            .OnValueChanged(
                                this,
                                &SMarginEditor::OnRightValueChanged
                            )
                            .OnValueCommitted(
                                this,
                                &SMarginEditor::OnRightValueCommitted
                            )
                        ]
                    ]
                ]

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    6.0f,
                    8.0f,
                    0.0f,
                    8.0f
                )
                [
                    SNew(SHorizontalBox)

                    + SHorizontalBox::Slot()
                    .AutoWidth()
                    .VAlign(
                        VAlign_Center
                    )
                    .Padding(
                        0.0f,
                        0.0f,
                        6.0f,
                        0.0f
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Bottom")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            this,
                            &SMarginEditor::GetEditorTextColor
                        )
                    ]

                    + SHorizontalBox::Slot()
                    .FillWidth(
                        1.0f
                    )
                    [
                        SNew(SBorder)
                        .BorderImage(FAppStyle::GetBrush("NoBrush"))
                        .Padding(0)
                        .ForegroundColor(this, &SMarginEditor::GetEditorTextColor)
                        [
                            SNew(SNumericEntryBox<float>)
                            .SpinBoxStyle(&MarginSpinStyle)
                            .BorderForegroundColor(FSlateColor::UseForeground())
                            .Value(
                                this,
                                &SMarginEditor::GetBottomValue
                            )
                            .MinValue(
                                0.0f
                            )
                            .MaxValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceHeight() - (bPushGuides ? 0.0f : TopMargin),
                                                0.0f
                                            ),
                                            GetSourceHeight()
                                        )
                                    );
                                }
                            )
                            .MinSliderValue(
                                0.0f
                            )
                            .MaxSliderValue_Lambda(
                                [this]()
                                {
                                    return TOptional<float>(
                                        GetDisplayValueMax(
                                            FMath::Max(
                                                GetSourceHeight() - (bPushGuides ? 0.0f : TopMargin),
                                                0.0f
                                            ),
                                            GetSourceHeight()
                                        )
                                    );
                                }
                            )
                            .Delta_Lambda(
                                [this]()
                                {
                                    return GetDisplayDelta();
                                }
                            )
                            .MinFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMinFractionalDigits()
                                    );
                                }
                            )
                            .MaxFractionalDigits_Lambda(
                                [this]()
                                {
                                    return TOptional<int32>(
                                        GetMaxFractionalDigits()
                                    );
                                }
                            )
                            .AllowSpin(
                                true
                            )
                            .AllowWheel(
                                false
                            )
                            .TypeInterface(
                                NumericInterface
                            )
                            .OnValueChanged(
                                this,
                                &SMarginEditor::OnBottomValueChanged
                            )
                            .OnValueCommitted(
                                this,
                                &SMarginEditor::OnBottomValueCommitted
                            )
                        ]
                    ]
                ]

                + SHorizontalBox::Slot()
                .AutoWidth().VAlign(VAlign_Center).Padding(8, 0)
                [
                    SNew(SCheckBox).Padding(FMargin(5, 0, 0, 0))
                    .ToolTipText(NSLOCTEXT("MarginEditor", "PushGuidesHint", "Move the opposite guide on contact. When off, stop at the opposite guide."))
                    .IsChecked_Lambda([this]() { return bPushGuides ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
                    .OnCheckStateChanged_Lambda([this](ECheckBoxState State)
                    {
                        bPushGuides = State == ECheckBoxState::Checked;
                        if (GConfig) { GConfig->SetBool(MarginColorConfigSection, TEXT("PushGuides"), bPushGuides, GEditorPerProjectIni); }
                    })
                    [
                        SNew(STextBlock).Font(BoldFont).ColorAndOpacity(this, &SMarginEditor::GetEditorTextColor)
                        .Text(NSLOCTEXT("MarginEditor", "PushGuides", "Push Guides"))
                    ]
                ]
                + SHorizontalBox::Slot()
                .AutoWidth()
                .Padding(
                    12.0f,
                    8.0f,
                    6.0f,
                    8.0f
                )
                .VAlign(
                    VAlign_Center
                )
                [
                    SNew(STextBlock)
                    .Text(
                        FText::FromString(
                            TEXT("Units")
                        )
                    )
                    .Font(
                        BoldFont
                    )
                    .ColorAndOpacity(
                        this,
                        &SMarginEditor::GetEditorTextColor
                    )
                ]

                + SHorizontalBox::Slot()
                .AutoWidth()
                .Padding(
                    0.0f,
                    8.0f,
                    6.0f,
                    8.0f
                )
                [
                    SNew(SBox)
                    .WidthOverride(
                        110.0f
                    )
                    [
                        SNew(SComboBox<TSharedPtr<EValueUnit>>)
                        .ComboBoxStyle(
                            &EditorComboBoxStyle
                        )
                        .ForegroundColor(
                            this,
                            &SMarginEditor::GetEditorTextColor
                        )
                        .ContentPadding(
                            FMargin(
                                8.0f,
                                4.0f
                            )
                        )
                        .OptionsSource(
                            &ValueUnitOptions
                        )
                        .InitiallySelectedItem(
                            SelectedValueUnit
                        )
                        .OnGenerateWidget_Lambda(
                            [this, BoldFont](
                                TSharedPtr<EValueUnit> Item
                            ) -> TSharedRef<SWidget>
                            {
                                return
                                    SNew(SBorder)
                                    .BorderImage(
                                        ColorDropdownItemBrush.Get()
                                    )
                                    .Padding(
                                        FMargin(
                                            6.0f,
                                            4.0f
                                        )
                                    )
                                    [
                                        SNew(STextBlock)
                                        .Text(
                                            GetValueUnitText(
                                                Item
                                            )
                                        )
                                        .Font(
                                            BoldFont
                                        )
                                        .ColorAndOpacity(
                                            this,
                                            &SMarginEditor::GetEditorTextColor
                                        )
                                    ];
                            }
                        )
                        .OnSelectionChanged(
                            this,
                            &SMarginEditor::OnValueUnitChanged
                        )
                        [
                            SNew(STextBlock)
                            .Text(
                                this,
                                &SMarginEditor::GetSelectedValueUnitText
                            )
                            .Font(
                                BoldFont
                            )
                            .ColorAndOpacity(
                                this,
                                &SMarginEditor::GetEditorTextColor
                            )
                        ]
                    ]
                ]

            ]
            + SVerticalBox::Slot().AutoHeight()
            [
                SNew(SHorizontalBox)
                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(VAlign_Center)
                [
                    SNew(SButton)
                    .ButtonStyle(&EditorButtonStyle)
                    .ContentPadding(FMargin(10, 4))
                    .ForegroundColor(this, &SMarginEditor::GetEditorTextColor)
                    .OnClicked_Lambda([this]()
                    {
                        bColorsExpanded = !bColorsExpanded;
                        if (GConfig)
                        {
                            GConfig->SetBool(MarginColorConfigSection, TEXT("ColorsExpanded"), bColorsExpanded, GEditorPerProjectIni);
                        }
                        Invalidate(EInvalidateWidgetReason::Layout);
                        return FReply::Handled();
                    })
                    [
                        SNew(SHorizontalBox)
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0, 0, 6, 0)
                        [
                            SNew(SImage)
                            .Image_Lambda([this]() -> const FSlateBrush*
                            {
                                const auto& Style = FAppStyle::Get().GetWidgetStyle<FExpandableAreaStyle>("ExpandableArea");
                                return bColorsExpanded ? &Style.ExpandedImage : &Style.CollapsedImage;
                            })
                        ]
                        + SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
                        [
                            SNew(STextBlock)
                            .Font(BoldFont)
                            .ColorAndOpacity(this, &SMarginEditor::GetEditorTextColor)
                            .Text(NSLOCTEXT("MarginEditor", "Appearance", "Appearance"))
                        ]
                    ]
                ]

                + SHorizontalBox::Slot()
                .FillWidth(1.0f)
                [
                    SNullWidget::NullWidget
                ]

                + SHorizontalBox::Slot()
                .AutoWidth()
                .Padding(
                    10.0f,
                    8.0f,
                    0.0f,
                    8.0f
                )
                [
                    SNew(SButton)
                    .ButtonStyle(
                        &EditorButtonStyle
                    )
                    .ForegroundColor(
                        this,
                        &SMarginEditor::GetZoomControlButtonTextColor
                    )
                    .ContentPadding(
                        FMargin(
                            10.0f,
                            4.0f
                        )
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Cancel")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            this,
                            &SMarginEditor::GetZoomControlButtonTextColor
                        )
                    ]
                    .OnClicked(
                        this,
                        &SMarginEditor::OnCancelClicked
                    )
                ]

                + SHorizontalBox::Slot()
                .AutoWidth()
                .Padding(
                    6.0f,
                    8.0f,
                    0.0f,
                    8.0f
                )
                [
                    SNew(SButton)
                    .ButtonStyle(FAppStyle::Get(), "PrimaryButton")
                    .ForegroundColor(
                        ApplyTextColor
                    )
                    .ContentPadding(
                        FMargin(
                            10.0f,
                            4.0f
                        )
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Apply")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            ApplyTextColor
                        )
                    ]
                    .OnClicked(
                        this,
                        &SMarginEditor::OnApplyClicked
                    )
                ]

                + SHorizontalBox::Slot()
                .AutoWidth()
                .VAlign(
                    VAlign_Center
                )
                .Padding(
                    12.0f,
                    8.0f,
                    0.0f,
                    8.0f
                )
                [
                    SNew(SCheckBox)
                    .Padding(FMargin(6, 0, 0, 0))
                    .IsChecked(
                        this,
                        &SMarginEditor::GetCloseWindowOnApplyState
                    )
                    .OnCheckStateChanged(
                        this,
                        &SMarginEditor::OnCloseWindowOnApplyChanged
                    )
                    [
                        SNew(STextBlock)
                        .Text(
                            FText::FromString(
                                TEXT("Close window on Apply")
                            )
                        )
                        .Font(
                            BoldFont
                        )
                        .ColorAndOpacity(
                            this,
                            &SMarginEditor::GetEditorTextColor
                        )
                    ]
                ]
            ]

            + SVerticalBox::Slot()
            .AutoHeight()
            [
                SNew(SBorder)
                .Visibility_Lambda([this]() { return bColorsExpanded ? EVisibility::Visible : EVisibility::Collapsed; })
                .Padding(FMargin(8, 8, 8, 0))
                .BorderImage(PreviewPanelBrush.Get())
                [
                SNew(SHorizontalBox)

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    0.0f,
                    0.0f,
                    6.0f,
                    8.0f
                )
                [
                    MakeColorSelector(
                        FText::FromString(
                            TEXT("Background")
                        ),
                        BackgroundColorOptions,
                        SelectedBackgroundColor,
                        EColorSelector::Background
                    )
                ]

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    6.0f,
                    0.0f,
                    6.0f,
                    8.0f
                )
                [
                    MakeColorSelector(
                        FText::FromString(
                            TEXT("Guides")
                        ),
                        GuideColorOptions,
                        SelectedGuideColor,
                        EColorSelector::Guide
                    )
                ]

                + SHorizontalBox::Slot()
                .FillWidth(
                    1.0f
                )
                .Padding(
                    6.0f,
                    0.0f,
                    0.0f,
                    8.0f
                )
                [
                    MakeColorSelector(
                        FText::FromString(
                            TEXT("Canvas")
                        ),
                        CanvasColorOptions,
                        SelectedCanvasColor,
                        EColorSelector::Canvas
                    )
                ]
            ]
                ]
        ]
    ];

    UpdateThemeColors();

    if (bPreviewPanelVisible) { StartPreviewTimer(); }
}

void SMarginEditor::StartPreviewTimer()
{
    if (bPreviewTimerActive) { return; }
    bPreviewTimerActive = true;
    RegisterActiveTimer(
        0.0f,
        FWidgetActiveTimerDelegate::CreateSP(
            this,
            &SMarginEditor::TickPreviewPanelAnimation
        )
    );
}

FVector2D SMarginEditor::ComputeDesiredSize(
    float LayoutScaleMultiplier
) const
{
    return FVector2D(
        1320.0f,
        800.0f
    );
}

bool SMarginEditor::HasResource() const
{
    return ::IsValid(Resource.Get());
}

float SMarginEditor::GetSourceWidth() const
{
    if (
        const UTexture2D* Texture =
            Cast<UTexture2D>(
                Brush.GetResourceObject()
            )
    )
    {
        const FBox2f Region(Brush.GetUVRegion());
        const float Span = Region.bIsValid ? Region.GetSize().X : 1.0f;
        return FMath::Max(1.0f, Texture->GetSizeX() * Span);
    }

    if (Brush.ImageSize.X > 0.0f)
    {
        return Brush.ImageSize.X;
    }

    return 256.0f;
}

float SMarginEditor::GetSourceHeight() const
{
    if (
        const UTexture2D* Texture =
            Cast<UTexture2D>(
                Brush.GetResourceObject()
            )
    )
    {
        const FBox2f Region(Brush.GetUVRegion());
        const float Span = Region.bIsValid ? Region.GetSize().Y : 1.0f;
        return FMath::Max(1.0f, Texture->GetSizeY() * Span);
    }

    if (Brush.ImageSize.Y > 0.0f)
    {
        return Brush.ImageSize.Y;
    }

    return 256.0f;
}

SMarginEditor::FPreviewRect
SMarginEditor::CalculateCanvasViewportRect(
    const FVector2D& AvailableSize
) const
{
    const FVector2D WorkspaceSize =
        WorkspaceContainer.IsValid()
            ? WorkspaceContainer
                ->GetCachedGeometry()
                .GetLocalSize()
            : AvailableSize;

    const float CanvasWidth =
        FMath::Max(
            WorkspaceSize.X -
            PreviewPanelWidth -
            CanvasViewportHorizontalPadding * 2.0f,
            1.0f
        );

    const float CanvasHeight =
        FMath::Max(
            WorkspaceSize.Y -
            CanvasViewportTopPadding -
            CanvasViewportBottomPadding,
            1.0f
        );

    return {
        FVector2D(
            CanvasViewportHorizontalPadding,
            CanvasViewportTopPadding
        ),
        FVector2D(
            CanvasWidth,
            CanvasHeight
        )
    };
}

SMarginEditor::FPreviewRect
SMarginEditor::CalculatePreviewRect(
    const FVector2D& AvailableSize
) const
{
    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            AvailableSize
        );

    const float SourceWidth =
        GetSourceWidth();

    const float SourceHeight =
        GetSourceHeight();

    if (
        SourceWidth <= 0.0f ||
        SourceHeight <= 0.0f ||
        CanvasRect.Size.X <= 0.0f ||
        CanvasRect.Size.Y <= 0.0f
    )
    {
        return {};
    }

    const float SafeWidth =
        FMath::Max(
            CanvasRect.Size.X -
            HandleLength,
            1.0f
        );

    const float SafeHeight =
        FMath::Max(
            CanvasRect.Size.Y -
            HandleLength,
            1.0f
        );

    const float Scale =
        FMath::Min(
            FMath::Min(
                MaxPreviewWidth /
                    SourceWidth,
                MaxPreviewHeight /
                    SourceHeight
            ),
            FMath::Min(
                SafeWidth /
                    SourceWidth,
                SafeHeight /
                    SourceHeight
            )
        );

    const FVector2D BaseSize(
        SourceWidth *
            Scale,
        SourceHeight *
            Scale
    );

    const FVector2D ZoomedSize =
        BaseSize *
        CanvasZoom;

    const FVector2D CanvasCenter =
        CanvasRect.Position +
        CanvasRect.Size *
        0.5f;

    float MaxPanX =
        FMath::Max(
            (
                ZoomedSize.X -
                CanvasRect.Size.X
            ) *
            0.5f,
            0.0f
        );

    float MaxPanY =
        FMath::Max(
            (
                ZoomedSize.Y -
                CanvasRect.Size.Y
            ) *
            0.5f,
            0.0f
        );

    if (CanvasZoom > 1.0f)
    {
        MaxPanX +=
            CanvasPanOverscroll;

        MaxPanY +=
            CanvasPanOverscroll;
    }

    const FVector2D EffectivePan(
        FMath::Clamp(
            CanvasPanOffset.X,
            -MaxPanX,
            MaxPanX
        ),
        FMath::Clamp(
            CanvasPanOffset.Y,
            -MaxPanY,
            MaxPanY
        )
    );

    return {
        CanvasCenter +
            EffectivePan -
            ZoomedSize * 0.5f,
        ZoomedSize
    };
}

float SMarginEditor::GetCanvasViewportWidth() const
{
    const FVector2D WorkspaceSize =
        WorkspaceContainer.IsValid()
            ? WorkspaceContainer
                ->GetCachedGeometry()
                .GetLocalSize()
            : GetCachedGeometry().GetLocalSize();

    return FMath::Max(
        WorkspaceSize.X -
        PreviewPanelWidth -
        CanvasViewportHorizontalPadding * 2.0f,
        1.0f
    );
}

void SMarginEditor::ClampCanvasPan(
    const FVector2D& AvailableSize
)
{
    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            AvailableSize
        );

    const float SourceWidth =
        GetSourceWidth();

    const float SourceHeight =
        GetSourceHeight();

    if (
        SourceWidth <= 0.0f ||
        SourceHeight <= 0.0f
    )
    {
        CanvasPanOffset =
            FVector2D::ZeroVector;

        return;
    }

    const float SafeWidth =
        FMath::Max(
            CanvasRect.Size.X -
            HandleLength,
            1.0f
        );

    const float SafeHeight =
        FMath::Max(
            CanvasRect.Size.Y -
            HandleLength,
            1.0f
        );

    const float Scale =
        FMath::Min(
            FMath::Min(
                MaxPreviewWidth /
                    SourceWidth,
                MaxPreviewHeight /
                    SourceHeight
            ),
            FMath::Min(
                SafeWidth /
                    SourceWidth,
                SafeHeight /
                    SourceHeight
            )
        );

    const FVector2D ZoomedSize(
        SourceWidth *
            Scale *
            CanvasZoom,
        SourceHeight *
            Scale *
            CanvasZoom
    );

    float MaxPanX =
        FMath::Max(
            (
                ZoomedSize.X -
                CanvasRect.Size.X
            ) *
            0.5f,
            0.0f
        );

    float MaxPanY =
        FMath::Max(
            (
                ZoomedSize.Y -
                CanvasRect.Size.Y
            ) *
            0.5f,
            0.0f
        );

    if (CanvasZoom > 1.0f)
    {
        MaxPanX +=
            CanvasPanOverscroll;

        MaxPanY +=
            CanvasPanOverscroll;
    }

    CanvasPanOffset.X =
        FMath::Clamp(
            CanvasPanOffset.X,
            -MaxPanX,
            MaxPanX
        );

    CanvasPanOffset.Y =
        FMath::Clamp(
            CanvasPanOffset.Y,
            -MaxPanY,
            MaxPanY
        );
}

void SMarginEditor::SetCanvasZoom(
    float NewZoom
)
{
    CanvasZoom =
        FMath::Clamp(
            NewZoom,
            CanvasZoomMin,
            CanvasZoomMax
        );

    if (CanvasZoom <= 1.0f)
    {
        CanvasPanOffset =
            FVector2D::ZeroVector;
    }

    ClampCanvasPan(
        GetCachedGeometry().GetLocalSize()
    );

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::SetCanvasZoomAtPosition(
    float NewZoom,
    const FVector2D& FocusPosition,
    const FVector2D& AvailableSize
)
{
    const FPreviewRect OldPreviewRect =
        CalculatePreviewRect(
            AvailableSize
        );

    const bool bFocusInsideImage =
        FocusPosition.X >=
            OldPreviewRect.Position.X &&
        FocusPosition.X <=
            OldPreviewRect.Position.X +
            OldPreviewRect.Size.X &&
        FocusPosition.Y >=
            OldPreviewRect.Position.Y &&
        FocusPosition.Y <=
            OldPreviewRect.Position.Y +
            OldPreviewRect.Size.Y;

    const float TargetZoom =
        FMath::Clamp(
            NewZoom,
            CanvasZoomMin,
            CanvasZoomMax
        );

    if (
        FMath::IsNearlyEqual(
            CanvasZoom,
            TargetZoom,
            0.0001f
        )
    )
    {
        return;
    }

    if (!bFocusInsideImage)
    {
        SetCanvasZoom(
            TargetZoom
        );

        return;
    }

    const FVector2D LocalImagePosition =
        FocusPosition -
        OldPreviewRect.Position;

    const FVector2D NormalizedPosition(
        OldPreviewRect.Size.X > 0.0f
            ? LocalImagePosition.X /
                OldPreviewRect.Size.X
            : 0.5f,

        OldPreviewRect.Size.Y > 0.0f
            ? LocalImagePosition.Y /
                OldPreviewRect.Size.Y
            : 0.5f
    );

    CanvasZoom =
        TargetZoom;

    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            AvailableSize
        );

    const float SourceWidth =
        GetSourceWidth();

    const float SourceHeight =
        GetSourceHeight();

    const float SafeWidth =
        FMath::Max(
            CanvasRect.Size.X -
            HandleLength,
            1.0f
        );

    const float SafeHeight =
        FMath::Max(
            CanvasRect.Size.Y -
            HandleLength,
            1.0f
        );

    const float Scale =
        FMath::Min(
            FMath::Min(
                MaxPreviewWidth /
                    SourceWidth,
                MaxPreviewHeight /
                    SourceHeight
            ),
            FMath::Min(
                SafeWidth /
                    SourceWidth,
                SafeHeight /
                    SourceHeight
            )
        );

    const FVector2D NewSize(
        SourceWidth *
            Scale *
            CanvasZoom,

        SourceHeight *
            Scale *
            CanvasZoom
    );

    const FVector2D NewPosition =
        FocusPosition -
        NewSize *
        NormalizedPosition;

    const FVector2D CanvasCenter =
        CanvasRect.Position +
        CanvasRect.Size *
        0.5f;

    CanvasPanOffset =
        NewPosition +
        NewSize *
        0.5f -
        CanvasCenter;

    ClampCanvasPan(
        AvailableSize
    );

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::ResetCanvasZoom()
{
    CanvasZoom =
        1.0f;

    CanvasPanOffset =
        FVector2D::ZeroVector;

    ClampCanvasPan(
        GetCachedGeometry().GetLocalSize()
    );

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::ReadPropertyValues()
{
    LeftMargin = 0.0f;
    TopMargin = 0.0f;
    RightMargin = 0.0f;
    BottomMargin = 0.0f;

    if (LeftHandle.IsValid())
    {
        float Value = 0.0f;

        if (
            LeftHandle->GetValue(Value) ==
            FPropertyAccess::Success
        )
        {
            LeftMargin =
                Value *
                GetSourceWidth();
        }
    }

    if (TopHandle.IsValid())
    {
        float Value = 0.0f;

        if (
            TopHandle->GetValue(Value) ==
            FPropertyAccess::Success
        )
        {
            TopMargin =
                Value *
                GetSourceHeight();
        }
    }

    if (RightHandle.IsValid())
    {
        float Value = 0.0f;

        if (
            RightHandle->GetValue(Value) ==
            FPropertyAccess::Success
        )
        {
            RightMargin =
                Value *
                GetSourceWidth();
        }
    }

    if (BottomHandle.IsValid())
    {
        float Value = 0.0f;

        if (
            BottomHandle->GetValue(Value) ==
            FPropertyAccess::Success
        )
        {
            BottomMargin =
                Value *
                GetSourceHeight();
        }
    }

    ClampMargins();
}

bool SMarginEditor::ApplyMargins()
{
    if (!LeftHandle.IsValid() || !LeftHandle->IsValidHandle()) { return false; }
    if (!HasResource()) { return false; }
    const float Width = GetSourceWidth();
    const float Height = GetSourceHeight();
    const TSharedPtr<IPropertyHandle> MarginHandle = LeftHandle->GetParentHandle();
    if (Width <= 0 || Height <= 0 || FVector2D(Width, Height) != InitialSize || !MarginHandle.IsValid() || !MarginHandle->IsValidHandle()
        || !MarginHandle->IsEditable() || MarginHandle->GetNumPerObjectValues() != 1)
    {
        return false;
    }
    const FStructProperty* Property = CastField<FStructProperty>(MarginHandle->GetProperty());
    if (!Property)
    {
        return false;
    }
    const TSharedPtr<IPropertyHandle> Parent = MarginHandle->GetParentHandle();
    if (!Parent.IsValid() || !Parent->IsValidHandle()) { return false; }
    const FStructProperty* BrushProperty = CastField<FStructProperty>(Parent->GetProperty());
    if (!BrushProperty || BrushProperty->Struct != FSlateBrush::StaticStruct()) { return false; }

    TArray<const void*> Values;
    Parent->AccessRawData(Values);
    if (Values.Num() != 1 || !Values[0]) { return false; }
    const FSlateBrush& Current = *static_cast<const FSlateBrush*>(Values[0]);
    if (Current.GetResourceObject() != Resource.Get() || !(Current.Margin == Brush.Margin)
        || FBox2f(Current.GetUVRegion()) != FBox2f(Brush.GetUVRegion())) { return false; }

    const FMargin Value(LeftMargin / Width, TopMargin / Height, RightMargin / Width, BottomMargin / Height);
    FString Formatted;
    Property->Struct->ExportText(Formatted, &Value, &Value, nullptr, PPF_None, nullptr);
    if (MarginHandle->SetValueFromFormattedString(Formatted) != FPropertyAccess::Success) { return false; }
    Brush.Margin = Value;
    Values.Reset();
    if (Parent->IsValidHandle())
    {
        Parent->AccessRawData(Values);
        if (Values.Num() == 1 && Values[0])
        {
            Brush.Margin = static_cast<const FSlateBrush*>(Values[0])->Margin;
        }
    }
    return true;
}

void SMarginEditor::ClampMargins()
{
    const float SourceWidth =
        GetSourceWidth();

    const float SourceHeight =
        GetSourceHeight();

    const auto LimitPair = [this](float& First, float& Second, float Extent, EHandle A, EHandle B)
    {
        First = FMath::Clamp(First, 0.0f, Extent);
        Second = FMath::Clamp(Second, 0.0f, Extent);
        const bool bLimitFirst = ActiveHandle == A ? !bPushGuides : ActiveHandle == B && bPushGuides;
        if (bLimitFirst) { First = FMath::Min(First, Extent - Second); }
        else { Second = FMath::Min(Second, Extent - First); }
    };
    LimitPair(LeftMargin, RightMargin, SourceWidth, EHandle::Left, EHandle::Right);
    LimitPair(TopMargin, BottomMargin, SourceHeight, EHandle::Top, EHandle::Bottom);
}

float SMarginEditor::PixelToDisplay(
    float PixelValue,
    float SourceSize
) const
{
    if (SourceSize <= 0.0f)
    {
        return 0.0f;
    }

    switch (ValueUnit)
    {
        case EValueUnit::Normalized:
        {
            return PixelValue /
                SourceSize;
        }

        case EValueUnit::Percentage:
        {
            return PixelValue /
                SourceSize *
                100.0f;
        }

        default:
        {
            return PixelValue;
        }
    }
}

float SMarginEditor::DisplayToPixel(
    float DisplayValue,
    float SourceSize
) const
{
    switch (ValueUnit)
    {
        case EValueUnit::Normalized:
        {
            return DisplayValue *
                SourceSize;
        }

        case EValueUnit::Percentage:
        {
            return DisplayValue *
                SourceSize /
                100.0f;
        }

        default:
        {
            return DisplayValue;
        }
    }
}

float SMarginEditor::GetDisplayDelta() const
{
    switch (ValueUnit)
    {
        case EValueUnit::Normalized:
        {
            return 0.01f;
        }

        case EValueUnit::Percentage:
        {
            return 1.0f;
        }

        default:
        {
            return 1.0f;
        }
    }
}

float SMarginEditor::GetDisplayValueMax(
    float PixelMax,
    float SourceSize
) const
{
    if (SourceSize <= 0.0f)
    {
        return 0.0f;
    }

    const float ClampedPixelMax =
        FMath::Max(
            PixelMax,
            0.0f
        );

    switch (ValueUnit)
    {
        case EValueUnit::Normalized:
        {
            return ClampedPixelMax /
                SourceSize;
        }

        case EValueUnit::Percentage:
        {
            return ClampedPixelMax /
                SourceSize *
                100.0f;
        }

        default:
        {
            return ClampedPixelMax;
        }
    }
}

int32 SMarginEditor::GetMaxFractionalDigits() const
{
    switch (ValueUnit)
    {
        case EValueUnit::Normalized:
        {
            return 6;
        }

        case EValueUnit::Percentage:
        {
            return 3;
        }

        default:
        {
            return 2;
        }
    }
}

int32 SMarginEditor::GetMinFractionalDigits() const
{
    return 0;
}

FText SMarginEditor::GetValueUnitText(
    TSharedPtr<EValueUnit> Unit
) const
{
    if (!Unit.IsValid())
    {
        return FText::GetEmpty();
    }

    switch (*Unit)
    {
        case EValueUnit::Pixels:
        {
            return FText::FromString(
                TEXT("Pixels")
            );
        }

        case EValueUnit::Normalized:
        {
            return FText::FromString(
                TEXT("0 - 1")
            );
        }

        case EValueUnit::Percentage:
        {
            return FText::FromString(
                TEXT("0 - 100%")
            );
        }

        default:
        {
            return FText::GetEmpty();
        }
    }
}

FText SMarginEditor::GetSelectedValueUnitText() const
{
    switch (ValueUnit)
    {
        case EValueUnit::Pixels:
        {
            return FText::FromString(
                TEXT("Pixels")
            );
        }

        case EValueUnit::Normalized:
        {
            return FText::FromString(
                TEXT("0 - 1")
            );
        }

        case EValueUnit::Percentage:
        {
            return FText::FromString(
                TEXT("0 - 100%")
            );
        }

        default:
        {
            return FText::GetEmpty();
        }
    }
}

void SMarginEditor::OnValueUnitChanged(
    TSharedPtr<EValueUnit> NewUnit,
    ESelectInfo::Type SelectInfo
)
{
    if (!NewUnit.IsValid())
    {
        return;
    }

    ValueUnit =
        *NewUnit;

    SelectedValueUnit =
        NewUnit;

    if (NumericInterface.IsValid())
    {
        NumericInterface->SetMinFractionalDigits(
            TAttribute<TOptional<int32>>(
                TOptional<int32>(
                    GetMinFractionalDigits()
                )
            )
        );

        NumericInterface->SetMaxFractionalDigits(
            TAttribute<TOptional<int32>>(
                TOptional<int32>(
                    GetMaxFractionalDigits()
                )
            )
        );
    }

    Invalidate(
        EInvalidateWidgetReason::LayoutAndVolatility
    );
}


FReply SMarginEditor::OnPreviewToggleClicked()
{
    bPreviewPanelVisible =
        !bPreviewPanelVisible;
    PreviewPanelContainer->SetVisibility(EVisibility::HitTestInvisible);
    PreviewPanelContainer->SetRenderTransform(FSlateRenderTransform(FVector2f(PreviewPanelExpandedWidth - PreviewPanelWidth, 0.0f)));
    PreviewHeader->SetRenderOpacity(bPreviewPanelVisible ? 0.0f : 1.0f);
    StartPreviewTimer();

    SavePreviewPanelVisibleSetting();

    Invalidate(
        EInvalidateWidgetReason::LayoutAndVolatility
    );

    return FReply::Handled();
}

EActiveTimerReturnType
SMarginEditor::TickPreviewPanelAnimation(
    double InCurrentTime,
    float InDeltaTime
)
{
    if (!PreviewPanelContainer.IsValid())
    {
        bPreviewTimerActive = false;
        return EActiveTimerReturnType::Stop;
    }

    const float Target = bPreviewPanelVisible ? 1.0f : 0.0f;
    if (PreviewProgress == Target)
    {
        if (bPreviewPanelVisible && !PreviewWidget->IsPaused()) { return EActiveTimerReturnType::Continue; }
        bPreviewTimerActive = false;
        return EActiveTimerReturnType::Stop;
    }

    // Move the intact panel behind the workspace clip. Never squeeze the header or cards.
    constexpr float Duration = 0.24f;
    PreviewProgress = FMath::FInterpConstantTo(PreviewProgress, Target, InDeltaTime, 1.0f / Duration);
    const float Reveal = FMath::SmoothStep(0.0f, 1.0f, PreviewProgress);
    PreviewPanelWidth = PreviewPanelExpandedWidth * Reveal;
    PreviewPanelContainer->SetRenderTransform(FSlateRenderTransform(
        FVector2f(PreviewPanelExpandedWidth - PreviewPanelWidth, 0.0f)));
    PreviewHeader->SetRenderOpacity(FMath::SmoothStep(0.61f, 0.97f, PreviewProgress));
    if (PreviewProgress == Target)
    {
        PreviewPanelContainer->SetVisibility(bPreviewPanelVisible ? EVisibility::Visible : EVisibility::Collapsed);
    }



    ClampCanvasPan(
        GetCachedGeometry().GetLocalSize()
    );

    Invalidate(
        EInvalidateWidgetReason::LayoutAndVolatility
    );

    return EActiveTimerReturnType::Continue;
}

void SMarginEditor::UpdatePreviewWidget()
{
    if (!PreviewWidget.IsValid())
    {
        return;
    }

    PreviewWidget->SetMargins(
        LeftMargin,
        TopMargin,
        RightMargin,
        BottomMargin
    );
}

void SMarginEditor::UpdateThemeColors()
{
    EditorTextColor = ContrastInk(BackgroundColor);
    const bool bLight = EditorTextColor == FLinearColor::Black;
    const float Luma = 0.2126f * BackgroundColor.R + 0.7152f * BackgroundColor.G + 0.0722f * BackgroundColor.B;
    const auto Tone = [this, Luma](float Level)
    {
        const float Spread = FMath::Max3(FMath::Abs(BackgroundColor.R - Luma),
            FMath::Abs(BackgroundColor.G - Luma), FMath::Abs(BackgroundColor.B - Luma));
        const float Tint = FMath::Min(0.58f, FMath::Min(Level * 0.60f, 1.0f - Level) / FMath::Max(Spread, 0.001f));
        return FLinearColor(Level + Tint * (BackgroundColor.R - Luma),
            Level + Tint * (BackgroundColor.G - Luma), Level + Tint * (BackgroundColor.B - Luma));
    };
    const bool bPale = Luma > 0.62f;
    const bool bDeep = Luma < 0.038f;
    const float Panel = bLight ? (bPale ? 0.50f : 0.86f) : (bDeep ? 0.062f : 0.014f);
    const float Button = bLight ? (bPale ? 0.295f : (Luma < 0.36f ? 0.515f : 0.225f))
        : (bDeep ? 0.132f : (Luma > 0.105f ? 0.058f : 0.133f));
    PreviewPanelColor = ZoomControlColor = Tone(Panel);
    PreviewCloseButtonColor = ZoomControlButtonColor = DropdownItemColor = Tone(Button);
    PreviewPanelTextColor = ZoomControlTextColor = EditorTextColor;
    PreviewCloseButtonTextColor = ZoomControlButtonTextColor = DropdownItemTextColor = EditorTextColor;
    const FLinearColor ButtonHoverColor = Tone(bLight ? Button + 0.115f : FMath::Min(0.177f, Button + 0.065f));
    const FLinearColor ButtonPressedColor = Tone(bLight ? FMath::Max(0.19f, Button - 0.085f) : Button * 0.55f);
    ZoomSliderBarColor = Tone(bLight ? 0.095f : 0.48f);
    ZoomSliderHandleColor = EditorTextColor;
    MarginSpinStyle = FAppStyle::Get().GetWidgetStyle<FSpinBoxStyle>("NumericEntrySpinBox");
    const FLinearColor Field = Tone(bLight ? (bPale ? 0.57f : 0.95f) : (bDeep ? 0.083f : 0.009f));
    const FLinearColor Hover = Tone(bLight ? (bPale ? 0.45f : 0.78f) : 0.038f);
    const FLinearColor Focus = Tone(bLight ? 0.96f : 0.022f);
    const FLinearColor Fill = bLight ? FLinearColor(0.15f, 0.37f, 0.62f) : FLinearColor(0.025f, 0.11f, 0.22f);
    const FLinearColor HoverFill = bLight ? FLinearColor(0.105f, 0.31f, 0.57f) : FLinearColor(0.03f, 0.145f, 0.29f);
    const FLinearColor ActiveFill = bLight ? FLinearColor(0.07f, 0.265f, 0.54f) : FLinearColor(0.025f, 0.17f, 0.36f);
    MarginSpinStyle
        .SetBackgroundBrush(FSlateRoundedBoxBrush(Field, 4.0f, Tone(bLight ? 0.27f : 0.19f), 1.0f))
        .SetHoveredBackgroundBrush(FSlateRoundedBoxBrush(Hover, 4.0f, Tone(bLight ? 0.17f : 0.32f), 1.0f))
        .SetActiveBackgroundBrush(FSlateRoundedBoxBrush(Focus, 4.0f, FLinearColor(0.035f, 0.32f, 0.78f), 1.5f))
        .SetInsetPadding(FMargin(1.5f))
        .SetInactiveFillBrush(FSlateRoundedBoxBrush(Fill, 2.5f))
        .SetHoveredFillBrush(FSlateRoundedBoxBrush(HoverFill, 2.5f))
        .SetActiveFillBrush(FSlateRoundedBoxBrush(ActiveFill, 2.5f))
        .SetForegroundColor(FSlateColor::UseForeground());
    ZoomStyle = FAppStyle::Get().GetWidgetStyle<FSliderStyle>("Slider");
    ZoomStyle.NormalBarImage.TintColor = ZoomStyle.HoveredBarImage.TintColor = FSlateColor(FLinearColor::White);
    ZoomStyle.NormalThumbImage.TintColor = ZoomStyle.HoveredThumbImage.TintColor = FSlateColor(FLinearColor::White);
    ZoomStyle.SetBarThickness(3.0f);
    PreviewPanelBrush->TintColor = FSlateColor(PreviewPanelColor);
    ZoomControlBrush->TintColor = FSlateColor(ZoomControlColor);
    EditorButtonNormalBrush->TintColor = FSlateColor(PreviewCloseButtonColor);
    EditorButtonHoveredBrush->TintColor = FSlateColor(ButtonHoverColor);
    EditorButtonPressedBrush->TintColor = FSlateColor(ButtonPressedColor);
    ColorDropdownItemBrush->TintColor = FSlateColor(DropdownItemColor);

    EditorButtonStyle =
        FButtonStyle();

    EditorButtonStyle.Normal =
        *EditorButtonNormalBrush;

    EditorButtonStyle.Hovered =
        *EditorButtonHoveredBrush;

    EditorButtonStyle.Pressed =
        *EditorButtonPressedBrush;

    EditorButtonStyle.Disabled =
        *EditorButtonNormalBrush;

    EditorButtonStyle.NormalForeground =
        FSlateColor(
            ZoomControlButtonTextColor
        );

    EditorButtonStyle.HoveredForeground =
        FSlateColor(
            ZoomControlButtonTextColor
        );

    EditorButtonStyle.PressedForeground =
        FSlateColor(
            ZoomControlButtonTextColor
        );

    EditorButtonStyle.DisabledForeground =
        FSlateColor(
            ZoomControlButtonTextColor
        );

    EditorButtonStyle.NormalPadding =
        FMargin(
            7.0f,
            4.0f
        );

    EditorButtonStyle.PressedPadding =
        FMargin(
            7.0f,
            4.0f
        );

    CustomColorButtonStyle = EditorButtonStyle;
    CustomColorButtonStyle.Normal.TintColor = FSlateColor(Tone(bLight ? Panel - 0.16f : Panel + 0.069f));
    CustomColorButtonStyle.Hovered.TintColor = FSlateColor(Tone(bLight ? Panel - 0.25f : 0.17f));
    CustomColorButtonStyle.Pressed.TintColor = FSlateColor(Tone(bLight ? Panel - 0.30f : 0.04f));
    EditorComboBoxStyle =
        FAppStyle::Get().GetWidgetStyle<FComboBoxStyle>(
            TEXT("ComboBox")
        );

    EditorComboBoxStyle.ComboButtonStyle.ButtonStyle =
        EditorButtonStyle;

    EditorComboBoxStyle.ComboButtonStyle.ButtonStyle.NormalForeground =
        FSlateColor(
            EditorTextColor
        );

    EditorComboBoxStyle.ComboButtonStyle.ButtonStyle.HoveredForeground =
        FSlateColor(
            EditorTextColor
        );

    EditorComboBoxStyle.ComboButtonStyle.ButtonStyle.PressedForeground =
        FSlateColor(
            EditorTextColor
        );

    EditorComboBoxStyle.ComboButtonStyle.ButtonStyle.DisabledForeground =
        FSlateColor(
            EditorTextColor
        );

    EditorComboBoxStyle.ComboButtonStyle.ContentPadding =
        FMargin(
            8.0f,
            4.0f
        );

    EditorComboBoxStyle.ContentPadding =
        FMargin(
            8.0f,
            4.0f
        );

    EditorComboBoxStyle.MenuRowPadding =
        FMargin(
            2.0f,
            2.0f
        );

    if (PreviewWidget.IsValid())
    {
        PreviewWidget->SetColors(
            PreviewCardColor,
            PreviewTextColor
        );
    }

    Invalidate(
        EInvalidateWidgetReason::LayoutAndVolatility
    );
}

FSlateColor SMarginEditor::GetEditorTextColor() const
{
    return FSlateColor(
        EditorTextColor
    );
}

FSlateColor SMarginEditor::GetPreviewPanelTextColor() const
{
    return FSlateColor(
        PreviewPanelTextColor
    );
}

FSlateColor SMarginEditor::GetPreviewCloseButtonColor() const
{
    return FSlateColor(
        PreviewCloseButtonColor
    );
}

FSlateColor SMarginEditor::GetPreviewCloseButtonTextColor() const
{
    return FSlateColor(
        PreviewCloseButtonTextColor
    );
}

FSlateColor SMarginEditor::GetZoomControlTextColor() const
{
    return FSlateColor(
        ZoomControlTextColor
    );
}

FSlateColor SMarginEditor::GetZoomControlButtonColor() const
{
    return FSlateColor(
        ZoomControlButtonColor
    );
}

FSlateColor SMarginEditor::GetZoomControlButtonTextColor() const
{
    return FSlateColor(
        ZoomControlButtonTextColor
    );
}

FSlateColor SMarginEditor::GetZoomSliderBarColor() const
{
    return FSlateColor(
        ZoomSliderBarColor
    );
}

FSlateColor SMarginEditor::GetZoomSliderHandleColor() const
{
    return FSlateColor(
        ZoomSliderHandleColor
    );
}

void SMarginEditor::ApplyColorPreset(
    EColorSelector Selector,
    const TSharedPtr<FColorPreset>& Preset
)
{
    if (!Preset.IsValid())
    {
        return;
    }

    switch (Selector)
    {
        case EColorSelector::Background:
        {
            SelectedBackgroundColor = Preset;
            BackgroundColor =
                Preset->Color;

            UpdateThemeColors();

            Invalidate(
                EInvalidateWidgetReason::Paint
            );

            break;
        }

        case EColorSelector::Guide:
        {
            SelectedGuideColor = Preset;
            GuideColor =
                Preset->Color;

            HandleColor =
                Preset->Color;

            HandleTextColor =
                Preset->TextColor;

            Invalidate(
                EInvalidateWidgetReason::Paint
            );

            break;
        }

        case EColorSelector::Canvas:
        {
            SelectedCanvasColor = Preset;
            PreviewCardColor =
                Preset->Color;

            PreviewTextColor =
                Preset->TextColor;

            if (PreviewWidget.IsValid())
            {
                PreviewWidget->SetColors(
                    PreviewCardColor,
                    PreviewTextColor
                );
            }

            Invalidate(
                EInvalidateWidgetReason::Paint
            );

            break;
        }

        default:
        {
            break;
        }
    }
}

void SMarginEditor::CommitCustomColor(FLinearColor Color, EColorSelector Selector)
{
    Color = Color.GetClamped();
    Color.A = 1.0f;
    TSharedPtr<FColorPreset> Preset = MakeShared<FColorPreset>();
    Preset->Name = FText::FromString(TEXT("Custom"));
    Preset->Color = Color;
    Preset->TextColor = ContrastInk(Color);
    if (const auto& Menu = ColorMenus[static_cast<int32>(Selector)]) { Menu->ClearSelection(); }
    ApplyColorPreset(Selector, Preset);
    SaveColorPreset(Selector, Preset);
}

void SMarginEditor::SaveColorPreset(
    EColorSelector Selector,
    const TSharedPtr<FColorPreset>& Preset
)
{
    if (
        !Preset.IsValid() ||
        !GConfig
    )
    {
        return;
    }

    const TCHAR* Key = nullptr;

    switch (Selector)
    {
        case EColorSelector::Background:
        {
            Key =
                BackgroundColorConfigKey;

            break;
        }

        case EColorSelector::Guide:
        {
            Key =
                GuideColorConfigKey;

            break;
        }

        case EColorSelector::Canvas:
        {
            Key =
                CanvasColorConfigKey;

            break;
        }

        default:
        {
            return;
        }
    }

    const FString Stored = Preset->Name.ToString() == TEXT("Custom") ? Preset->Color.ToString() : Preset->Name.ToString();
    GConfig->SetString(
        MarginColorConfigSection,
        Key,
        *Stored,
        GEditorPerProjectIni
    );

    GConfig->Flush(
        false,
        GEditorPerProjectIni
    );
}

TSharedPtr<SMarginEditor::FColorPreset>
SMarginEditor::LoadColorPreset(
    EColorSelector Selector,
    const TArray<TSharedPtr<FColorPreset>>& Options
) const
{
    if (Options.Num() == 0)
    {
        return nullptr;
    }

    if (!GConfig)
    {
        return Options[0];
    }

    const TCHAR* Key = nullptr;

    switch (Selector)
    {
        case EColorSelector::Background:
        {
            Key =
                BackgroundColorConfigKey;

            break;
        }

        case EColorSelector::Guide:
        {
            Key =
                GuideColorConfigKey;

            break;
        }

        case EColorSelector::Canvas:
        {
            Key =
                CanvasColorConfigKey;

            break;
        }

        default:
        {
            return Options[0];
        }
    }

    FString SavedPresetName;

    if (
        !GConfig->GetString(
            MarginColorConfigSection,
            Key,
            SavedPresetName,
            GEditorPerProjectIni
        )
    )
    {
        return Options[0];
    }

    FLinearColor SavedColor;
    if (SavedColor.InitFromString(SavedPresetName))
    {
        TSharedPtr<FColorPreset> Custom = MakeShared<FColorPreset>();
        Custom->Name = FText::FromString(TEXT("Custom"));
        Custom->Color = SavedColor.GetClamped();
        Custom->Color.A = 1.0f;
        Custom->TextColor = ContrastInk(Custom->Color);
        return Custom;
    }
    for (
        const TSharedPtr<FColorPreset>& Preset :
        Options
    )
    {
        if (
            Preset.IsValid() &&
            Preset->Name.ToString() ==
            SavedPresetName
        )
        {
            return Preset;
        }
    }

    return Options[0];
}

void SMarginEditor::LoadCloseWindowOnApplySetting()
{
    bCloseWindowOnApply =
        true;

    if (!GConfig)
    {
        return;
    }

    GConfig->GetBool(
        MarginColorConfigSection,
        CloseWindowOnApplyConfigKey,
        bCloseWindowOnApply,
        GEditorPerProjectIni
    );
}

void SMarginEditor::SaveCloseWindowOnApplySetting()
{
    if (!GConfig)
    {
        return;
    }

    GConfig->SetBool(
        MarginColorConfigSection,
        CloseWindowOnApplyConfigKey,
        bCloseWindowOnApply,
        GEditorPerProjectIni
    );

    GConfig->Flush(
        false,
        GEditorPerProjectIni
    );
}

void SMarginEditor::LoadPreviewPanelVisibleSetting()
{
    bPreviewPanelVisible =
        true;

    if (!GConfig)
    {
        return;
    }

    GConfig->GetBool(
        MarginColorConfigSection,
        PreviewPanelVisibleConfigKey,
        bPreviewPanelVisible,
        GEditorPerProjectIni
    );
}

void SMarginEditor::SavePreviewPanelVisibleSetting()
{
    if (!GConfig)
    {
        return;
    }

    GConfig->SetBool(
        MarginColorConfigSection,
        PreviewPanelVisibleConfigKey,
        bPreviewPanelVisible,
        GEditorPerProjectIni
    );

    GConfig->Flush(
        false,
        GEditorPerProjectIni
    );
}

void SMarginEditor::OnCloseWindowOnApplyChanged(
    ECheckBoxState NewState
)
{
    bCloseWindowOnApply =
        NewState ==
        ECheckBoxState::Checked;

    SaveCloseWindowOnApplySetting();
}

ECheckBoxState
SMarginEditor::GetCloseWindowOnApplyState() const
{
    return bCloseWindowOnApply
        ? ECheckBoxState::Checked
        : ECheckBoxState::Unchecked;
}

float SMarginEditor::GetZoomSliderValue() const
{
    const float Range =
        CanvasZoomMax -
        CanvasZoomMin;

    if (Range <= 0.0f)
    {
        return 0.0f;
    }

    return FMath::Clamp(
        (
            CanvasZoom -
            CanvasZoomMin
        ) /
        Range,
        0.0f,
        1.0f
    );
}

void SMarginEditor::OnZoomSliderChanged(
    float NewValue
)
{
    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            GetCachedGeometry().GetLocalSize()
        );

    const FVector2D CanvasCenter =
        CanvasRect.Position +
        CanvasRect.Size *
        0.5f;

    const float NewZoom =
        FMath::Lerp(
            CanvasZoomMin,
            CanvasZoomMax,
            FMath::Clamp(
                NewValue,
                0.0f,
                1.0f
            )
        );

    SetCanvasZoomAtPosition(
        NewZoom,
        CanvasCenter,
        GetCachedGeometry().GetLocalSize()
    );
}

FText SMarginEditor::GetZoomText() const
{
    return FText::FromString(
        FString::Printf(
            TEXT("%.0f%%"),
            CanvasZoom *
            100.0f
        )
    );
}

FReply SMarginEditor::OnZoomMinusClicked()
{
    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            GetCachedGeometry().GetLocalSize()
        );

    const FVector2D CanvasCenter =
        CanvasRect.Position +
        CanvasRect.Size *
        0.5f;

    SetCanvasZoomAtPosition(
        CanvasZoom -
        CanvasZoomButtonStep,
        CanvasCenter,
        GetCachedGeometry().GetLocalSize()
    );

    return FReply::Handled();
}

FReply SMarginEditor::OnZoomPlusClicked()
{
    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            GetCachedGeometry().GetLocalSize()
        );

    const FVector2D CanvasCenter =
        CanvasRect.Position +
        CanvasRect.Size *
        0.5f;

    SetCanvasZoomAtPosition(
        CanvasZoom +
        CanvasZoomButtonStep,
        CanvasCenter,
        GetCachedGeometry().GetLocalSize()
    );

    return FReply::Handled();
}

FReply SMarginEditor::OnZoomFitClicked()
{
    ResetCanvasZoom();

    return FReply::Handled();
}

FText SMarginEditor::GetSelectedColorPresetText(
    EColorSelector Selector
) const
{
    const TSharedPtr<FColorPreset>* SelectedPreset =
        nullptr;

    switch (Selector)
    {
        case EColorSelector::Background:
        {
            SelectedPreset =
                &SelectedBackgroundColor;

            break;
        }

        case EColorSelector::Guide:
        {
            SelectedPreset =
                &SelectedGuideColor;

            break;
        }

        case EColorSelector::Canvas:
        {
            SelectedPreset =
                &SelectedCanvasColor;

            break;
        }

        default:
        {
            break;
        }
    }

    if (
        SelectedPreset == nullptr ||
        !SelectedPreset->IsValid()
    )
    {
        return FText::GetEmpty();
    }

    return (*SelectedPreset)->Name;
}

int32 SMarginEditor::OnPaint(
    const FPaintArgs& Args,
    const FGeometry& AllottedGeometry,
    const FSlateRect& MyCullingRect,
    FSlateWindowElementList& OutDrawElements,
    int32 LayerId,
    const FWidgetStyle& InWidgetStyle,
    bool bParentEnabled
) const
{
    const FSlateBrush* WhiteBrush =
        FAppStyle::Get().GetBrush(
            TEXT("WhiteBrush")
        );

    FSlateDrawElement::MakeBox(
        OutDrawElements,
        LayerId,
        AllottedGeometry.ToPaintGeometry(),
        WhiteBrush,
        ESlateDrawEffect::None,
        BackgroundColor
    );

    if (HasResource())
    {
        const FVector2D LocalSize =
            AllottedGeometry.GetLocalSize();

        const FPreviewRect CanvasRect =
            CalculateCanvasViewportRect(
                LocalSize
            );

        const FPreviewRect PreviewRect =
            CalculatePreviewRect(
                LocalSize
            );

        const float SourceWidth =
            GetSourceWidth();

        const float SourceHeight =
            GetSourceHeight();

        if (
            CanvasRect.Size.X > 0.0f &&
            CanvasRect.Size.Y > 0.0f &&
            PreviewRect.Size.X > 0.0f &&
            PreviewRect.Size.Y > 0.0f &&
            SourceWidth > 0.0f &&
            SourceHeight > 0.0f
        )
        {
            const FPaintGeometry CanvasPaintGeometry =
                AllottedGeometry.ToPaintGeometry(
                    CanvasRect.Size,
                    FSlateLayoutTransform(
                        CanvasRect.Position
                    )
                );

            OutDrawElements.PushClip(
                FSlateClippingZone(
                    CanvasPaintGeometry
                )
            );

            const int32 PreviewLayer =
                LayerId + 1;

            const int32 GuideLayer =
                LayerId + 2;

            const float LeftGuideX =
                PreviewRect.Position.X +
                (
                    LeftMargin /
                    SourceWidth
                ) *
                PreviewRect.Size.X;

            const float RightGuideX =
                PreviewRect.Position.X +
                PreviewRect.Size.X -
                (
                    RightMargin /
                    SourceWidth
                ) *
                PreviewRect.Size.X;

            const float TopGuideY =
                PreviewRect.Position.Y +
                (
                    TopMargin /
                    SourceHeight
                ) *
                PreviewRect.Size.Y;

            const float BottomGuideY =
                PreviewRect.Position.Y +
                PreviewRect.Size.Y -
                (
                    BottomMargin /
                    SourceHeight
                ) *
                PreviewRect.Size.Y;

            FSlateBrush MainBrush =
                Brush;

            MainBrush.DrawAs =
                ESlateBrushDrawType::Image;

            MainBrush.Tiling =
                ESlateBrushTileType::NoTile;

            MainBrush.Mirroring =
                ESlateBrushMirrorType::NoMirror;

            MainBrush.Margin =
                FMargin(
                    0.0f
                );

            FSlateDrawElement::MakeBox(
                OutDrawElements,
                PreviewLayer,
                AllottedGeometry.ToPaintGeometry(
                    PreviewRect.Size,
                    FSlateLayoutTransform(
                        PreviewRect.Position
                    )
                ),
                &MainBrush,
                ESlateDrawEffect::None,
                FLinearColor::White
            );

            FSlateColorBrush GuideBrush(
                GuideColor
            );

            FSlateRoundedBoxBrush HorizontalHandleBrush(
                HandleColor,
                HandleSize *
                0.5f,
                FVector2f(
                    HandleLength,
                    HandleSize
                )
            );

            FSlateRoundedBoxBrush VerticalHandleBrush(
                HandleColor,
                HandleSize *
                0.5f,
                FVector2f(
                    HandleSize,
                    HandleLength
                )
            );

            FSlateFontInfo HandleFont =
                FCoreStyle::Get().GetFontStyle(
                    TEXT("BoldFont")
                );

            HandleFont.Size =
                10;

            const TSharedRef<FSlateFontMeasure> FontMeasure =
                FSlateApplication::Get()
                .GetRenderer()
                ->GetFontMeasureService();

            const auto DrawHandle =
                [&](
                    const FVector2D& Center,
                    bool bHorizontal,
                    const TCHAR* Label
                )
                {
                    const FVector2D HandleDimensions =
                        bHorizontal
                            ? FVector2D(
                                HandleLength,
                                HandleSize
                            )
                            : FVector2D(
                                HandleSize,
                                HandleLength
                            );

                    const FVector2D HandlePosition =
                        Center -
                        HandleDimensions *
                        0.5f;

                    FSlateDrawElement::MakeBox(
                        OutDrawElements,
                        GuideLayer + 1,
                        AllottedGeometry.ToPaintGeometry(
                            HandleDimensions,
                            FSlateLayoutTransform(
                                HandlePosition
                            )
                        ),
                        bHorizontal
                            ? static_cast<const FSlateBrush*>(
                                &HorizontalHandleBrush
                            )
                            : static_cast<const FSlateBrush*>(
                                &VerticalHandleBrush
                            ),
                        ESlateDrawEffect::None,
                        HandleColor
                    );

                    const FText LabelText =
                        FText::FromString(
                            FString(
                                Label
                            )
                        );

                    const FVector2f MeasuredSize =
                        FontMeasure->Measure(
                            LabelText,
                            HandleFont,
                            1.0f
                        );

                    const FVector2D TextSize(
                        MeasuredSize.X,
                        MeasuredSize.Y
                    );

                    const FVector2D TextPosition =
                        Center -
                        TextSize *
                        0.5f;

                    FSlateDrawElement::MakeText(
                        OutDrawElements,
                        GuideLayer + 2,
                        AllottedGeometry.ToPaintGeometry(
                            TextSize,
                            FSlateLayoutTransform(
                                TextPosition
                            )
                        ),
                        LabelText,
                        HandleFont,
                        ESlateDrawEffect::None,
                        HandleTextColor
                    );
                };

            FSlateDrawElement::MakeBox(
                OutDrawElements,
                GuideLayer,
                AllottedGeometry.ToPaintGeometry(
                    FVector2D(
                        GuideThickness,
                        PreviewRect.Size.Y
                    ),
                    FSlateLayoutTransform(
                        FVector2D(
                            LeftGuideX -
                            GuideThickness *
                            0.5f,
                            PreviewRect.Position.Y
                        )
                    )
                ),
                &GuideBrush,
                ESlateDrawEffect::None,
                GuideColor
            );

            FSlateDrawElement::MakeBox(
                OutDrawElements,
                GuideLayer,
                AllottedGeometry.ToPaintGeometry(
                    FVector2D(
                        GuideThickness,
                        PreviewRect.Size.Y
                    ),
                    FSlateLayoutTransform(
                        FVector2D(
                            RightGuideX -
                            GuideThickness *
                            0.5f,
                            PreviewRect.Position.Y
                        )
                    )
                ),
                &GuideBrush,
                ESlateDrawEffect::None,
                GuideColor
            );

            FSlateDrawElement::MakeBox(
                OutDrawElements,
                GuideLayer,
                AllottedGeometry.ToPaintGeometry(
                    FVector2D(
                        PreviewRect.Size.X,
                        GuideThickness
                    ),
                    FSlateLayoutTransform(
                        FVector2D(
                            PreviewRect.Position.X,
                            TopGuideY -
                            GuideThickness *
                            0.5f
                        )
                    )
                ),
                &GuideBrush,
                ESlateDrawEffect::None,
                GuideColor
            );

            FSlateDrawElement::MakeBox(
                OutDrawElements,
                GuideLayer,
                AllottedGeometry.ToPaintGeometry(
                    FVector2D(
                        PreviewRect.Size.X,
                        GuideThickness
                    ),
                    FSlateLayoutTransform(
                        FVector2D(
                            PreviewRect.Position.X,
                            BottomGuideY -
                            GuideThickness *
                            0.5f
                        )
                    )
                ),
                &GuideBrush,
                ESlateDrawEffect::None,
                GuideColor
            );

            DrawHandle(
                FVector2D(
                    LeftGuideX,
                    PreviewRect.Position.Y +
                    PreviewRect.Size.Y *
                    0.28f
                ),
                false,
                TEXT("L")
            );

            DrawHandle(
                FVector2D(
                    RightGuideX,
                    PreviewRect.Position.Y +
                    PreviewRect.Size.Y *
                    0.72f
                ),
                false,
                TEXT("R")
            );

            DrawHandle(
                FVector2D(
                    PreviewRect.Position.X +
                    PreviewRect.Size.X *
                    0.28f,
                    TopGuideY
                ),
                true,
                TEXT("T")
            );

            DrawHandle(
                FVector2D(
                    PreviewRect.Position.X +
                    PreviewRect.Size.X *
                    0.72f,
                    BottomGuideY
                ),
                true,
                TEXT("B")
            );

            OutDrawElements.PopClip();
        }
    }

    return SCompoundWidget::OnPaint(
        Args,
        AllottedGeometry,
        MyCullingRect,
        OutDrawElements,
        LayerId + 10,
        InWidgetStyle,
        bParentEnabled
    );
}

SMarginEditor::EHandle
SMarginEditor::HitTestHandle(
    const FVector2D& LocalPosition,
    const FGeometry& Geometry
) const
{
    if (!HasResource())
    {
        return EHandle::None;
    }

    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            Geometry.GetLocalSize()
        );

    const bool bInsideCanvas =
        LocalPosition.X >=
            CanvasRect.Position.X &&
        LocalPosition.X <=
            CanvasRect.Position.X +
            CanvasRect.Size.X &&
        LocalPosition.Y >=
            CanvasRect.Position.Y &&
        LocalPosition.Y <=
            CanvasRect.Position.Y +
            CanvasRect.Size.Y;

    if (!bInsideCanvas)
    {
        return EHandle::None;
    }

    const FPreviewRect PreviewRect =
        CalculatePreviewRect(
            Geometry.GetLocalSize()
        );

    const float SourceWidth =
        GetSourceWidth();

    const float SourceHeight =
        GetSourceHeight();

    if (
        SourceWidth <= 0.0f ||
        SourceHeight <= 0.0f ||
        PreviewRect.Size.X <= 0.0f ||
        PreviewRect.Size.Y <= 0.0f
    )
    {
        return EHandle::None;
    }

    const float LeftX =
        PreviewRect.Position.X +
        (
            LeftMargin /
            SourceWidth
        ) *
        PreviewRect.Size.X;

    const float RightX =
        PreviewRect.Position.X +
        PreviewRect.Size.X -
        (
            RightMargin /
            SourceWidth
        ) *
        PreviewRect.Size.X;

    const float TopY =
        PreviewRect.Position.Y +
        (
            TopMargin /
            SourceHeight
        ) *
        PreviewRect.Size.Y;

    const float BottomY =
        PreviewRect.Position.Y +
        PreviewRect.Size.Y -
        (
            BottomMargin /
            SourceHeight
        ) *
        PreviewRect.Size.Y;

    const bool bInsideVerticalRange =
        LocalPosition.Y >=
            PreviewRect.Position.Y -
            HandleHitDistance &&
        LocalPosition.Y <=
            PreviewRect.Position.Y +
            PreviewRect.Size.Y +
            HandleHitDistance;

    const bool bInsideHorizontalRange =
        LocalPosition.X >=
            PreviewRect.Position.X -
            HandleHitDistance &&
        LocalPosition.X <=
            PreviewRect.Position.X +
            PreviewRect.Size.X +
            HandleHitDistance;

    const FVector2D Relative = LocalPosition - PreviewRect.Position;
    const auto HitsGrip = [this](double Across, double Along)
    {
        return FMath::Abs(Across) <= HandleSize * 0.5 + 2 && FMath::Abs(Along) <= HandleLength * 0.5 + 2;
    };
    if (HitsGrip(LocalPosition.X - LeftX, Relative.Y - PreviewRect.Size.Y * 0.28)) { return EHandle::Left; }
    if (HitsGrip(LocalPosition.X - RightX, Relative.Y - PreviewRect.Size.Y * 0.72)) { return EHandle::Right; }
    if (HitsGrip(LocalPosition.Y - TopY, Relative.X - PreviewRect.Size.X * 0.28)) { return EHandle::Top; }
    if (HitsGrip(LocalPosition.Y - BottomY, Relative.X - PreviewRect.Size.X * 0.72)) { return EHandle::Bottom; }
    EHandle Closest = EHandle::None;
    double Distance = HandleHitDistance;
    auto Consider = [&](EHandle Handle, double Delta)
    {
        const double Gap = FMath::Abs(Delta);
        if (Gap <= Distance && (Closest == EHandle::None || Gap < Distance))
        {
            Closest = Handle;
            Distance = Gap;
        }
    };
    if (bInsideVerticalRange && FMath::IsNearlyEqual(LeftX, RightX, 0.01f))
    {
        Consider(Relative.Y < PreviewRect.Size.Y * 0.5 ? EHandle::Left : EHandle::Right, LocalPosition.X - LeftX);
    }
    else if (bInsideVerticalRange)
    {
        Consider(EHandle::Left, LocalPosition.X - LeftX);
        Consider(EHandle::Right, LocalPosition.X - RightX);
    }
    if (bInsideHorizontalRange && FMath::IsNearlyEqual(TopY, BottomY, 0.01f))
    {
        Consider(Relative.X < PreviewRect.Size.X * 0.5 ? EHandle::Top : EHandle::Bottom, LocalPosition.Y - TopY);
    }
    else if (bInsideHorizontalRange)
    {
        Consider(EHandle::Top, LocalPosition.Y - TopY);
        Consider(EHandle::Bottom, LocalPosition.Y - BottomY);
    }
    return Closest;
}

void SMarginEditor::UpdateHoveredHandle(
    const FVector2D& LocalPosition,
    const FGeometry& Geometry
)
{
    HoveredHandle =
        HitTestHandle(
            LocalPosition,
            Geometry
        );

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::UpdateMarginsFromMouse(
    const FVector2D& LocalPosition,
    const FPreviewRect& PreviewRect
)
{
    const float SourceWidth =
        GetSourceWidth();

    const float SourceHeight =
        GetSourceHeight();

    if (
        SourceWidth <= 0.0f ||
        SourceHeight <= 0.0f ||
        PreviewRect.Size.X <= 0.0f ||
        PreviewRect.Size.Y <= 0.0f
    )
    {
        return;
    }

    const float ScaleX =
        PreviewRect.Size.X /
        SourceWidth;

    const float ScaleY =
        PreviewRect.Size.Y /
        SourceHeight;

    if (
        ScaleX <= 0.0f ||
        ScaleY <= 0.0f
    )
    {
        return;
    }

    const FVector2D Delta =
        LocalPosition -
        DragStartPosition;

    const bool bHorizontal = ActiveHandle == EHandle::Left || ActiveHandle == EHandle::Right;
    const float Movement = bHorizontal ? Delta.X / ScaleX : Delta.Y / ScaleY;
    float* Value = nullptr;
    float Direction = 1.0f;
    switch (ActiveHandle)
    {
        case EHandle::Left:   Value = &LeftMargin; break;
        case EHandle::Top:    Value = &TopMargin; break;
        case EHandle::Right:  Value = &RightMargin; Direction = -1.0f; break;
        case EHandle::Bottom: Value = &BottomMargin; Direction = -1.0f; break;
        default: return;
    }
    const float Requested = FMath::RoundToFloat(DragStartMargin + Direction * Movement);
    *Value = Requested;
    ClampMargins();
    if (*Value != Requested)
    {
        DragStartPosition = LocalPosition;
        DragStartMargin = *Value;
    }

    UpdatePreviewWidget();

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

FReply SMarginEditor::OnMouseButtonDown(
    const FGeometry& MyGeometry,
    const FPointerEvent& MouseEvent
)
{
    if (bPanningCanvas || ActiveHandle != EHandle::None) { return FReply::Handled(); }
    if (
        MouseEvent.GetEffectingButton() ==
        EKeys::RightMouseButton
    )
    {
        const FVector2D LocalPosition =
            MyGeometry.AbsoluteToLocal(
                MouseEvent.GetScreenSpacePosition()
            );

        const FPreviewRect CanvasRect =
            CalculateCanvasViewportRect(
                MyGeometry.GetLocalSize()
            );

        const bool bInsideCanvas =
            LocalPosition.X >=
                CanvasRect.Position.X &&
            LocalPosition.X <=
                CanvasRect.Position.X +
                CanvasRect.Size.X &&
            LocalPosition.Y >=
                CanvasRect.Position.Y &&
            LocalPosition.Y <=
                CanvasRect.Position.Y +
                CanvasRect.Size.Y;

        if (bInsideCanvas)
        {
            bPanningCanvas =
                true;

            PanStartMousePosition =
                LocalPosition;

            PanStartOffset =
                CanvasPanOffset;

            return FReply::Handled()
                .CaptureMouse(
                    AsShared()
                );
        }
    }

    if (
        MouseEvent.GetEffectingButton() !=
        EKeys::LeftMouseButton
    )
    {
        return SCompoundWidget::OnMouseButtonDown(
            MyGeometry,
            MouseEvent
        );
    }

    const FVector2D LocalPosition =
        MyGeometry.AbsoluteToLocal(
            MouseEvent.GetScreenSpacePosition()
        );

    const EHandle Handle =
        HitTestHandle(
            LocalPosition,
            MyGeometry
        );

    if (Handle == EHandle::None)
    {
        return SCompoundWidget::OnMouseButtonDown(
            MyGeometry,
            MouseEvent
        );
    }

    ActiveHandle =
        Handle;

    DragStartPosition =
        LocalPosition;

    switch (Handle)
    {
        case EHandle::Left:   DragStartMargin = LeftMargin; break;
        case EHandle::Top:    DragStartMargin = TopMargin; break;
        case EHandle::Right:  DragStartMargin = RightMargin; break;
        case EHandle::Bottom: DragStartMargin = BottomMargin; break;
        default: break;
    }

    Invalidate(
        EInvalidateWidgetReason::Paint
    );

    return FReply::Handled()
        .CaptureMouse(
            AsShared()
        );
}

void SMarginEditor::OnMouseCaptureLost(const FCaptureLostEvent& Event)
{
    ActiveHandle = EHandle::None;
    bPanningCanvas = false;
    HoveredHandle = EHandle::None;
    Invalidate(EInvalidateWidgetReason::Paint);
    SCompoundWidget::OnMouseCaptureLost(Event);
}

FReply SMarginEditor::OnMouseButtonUp(
    const FGeometry& MyGeometry,
    const FPointerEvent& MouseEvent
)
{
    if (
        MouseEvent.GetEffectingButton() ==
        EKeys::RightMouseButton
    )
    {
        if (bPanningCanvas)
        {
            bPanningCanvas =
                false;

            return FReply::Handled()
                .ReleaseMouseCapture();
        }
    }

    if (
        MouseEvent.GetEffectingButton() !=
        EKeys::LeftMouseButton
    )
    {
        return SCompoundWidget::OnMouseButtonUp(
            MyGeometry,
            MouseEvent
        );
    }

    if (
        ActiveHandle ==
        EHandle::None
    )
    {
        return SCompoundWidget::OnMouseButtonUp(
            MyGeometry,
            MouseEvent
        );
    }

    ActiveHandle =
        EHandle::None;

    Invalidate(
        EInvalidateWidgetReason::Paint
    );

    return FReply::Handled()
        .ReleaseMouseCapture();
}

FReply SMarginEditor::OnMouseMove(
    const FGeometry& MyGeometry,
    const FPointerEvent& MouseEvent
)
{
    const FVector2D LocalPosition =
        MyGeometry.AbsoluteToLocal(
            MouseEvent.GetScreenSpacePosition()
        );

    if (bPanningCanvas)
    {
        const FVector2D Delta =
            LocalPosition -
            PanStartMousePosition;

        CanvasPanOffset =
            PanStartOffset +
            Delta;

        ClampCanvasPan(
            MyGeometry.GetLocalSize()
        );

        Invalidate(
            EInvalidateWidgetReason::Paint
        );

        return FReply::Handled();
    }

    if (
        ActiveHandle !=
        EHandle::None
    )
    {
        const FPreviewRect PreviewRect =
            CalculatePreviewRect(
                MyGeometry.GetLocalSize()
            );

        UpdateMarginsFromMouse(
            LocalPosition,
            PreviewRect
        );

        return FReply::Handled();
    }

    UpdateHoveredHandle(
        LocalPosition,
        MyGeometry
    );

    return SCompoundWidget::OnMouseMove(
        MyGeometry,
        MouseEvent
    );
}

FReply SMarginEditor::OnMouseWheel(
    const FGeometry& MyGeometry,
    const FPointerEvent& MouseEvent
)
{
    if (bPanningCanvas || ActiveHandle != EHandle::None) { return FReply::Handled(); }
    const FVector2D LocalPosition =
        MyGeometry.AbsoluteToLocal(
            MouseEvent.GetScreenSpacePosition()
        );

    const FPreviewRect CanvasRect =
        CalculateCanvasViewportRect(
            MyGeometry.GetLocalSize()
        );

    const bool bInsideCanvas =
        LocalPosition.X >=
            CanvasRect.Position.X &&
        LocalPosition.X <=
            CanvasRect.Position.X +
            CanvasRect.Size.X &&
        LocalPosition.Y >=
            CanvasRect.Position.Y &&
        LocalPosition.Y <=
            CanvasRect.Position.Y +
            CanvasRect.Size.Y;

    if (!bInsideCanvas)
    {
        return SCompoundWidget::OnMouseWheel(
            MyGeometry,
            MouseEvent
        );
    }

    const float WheelDelta =
        MouseEvent.GetWheelDelta();

    if (
        FMath::IsNearlyZero(
            WheelDelta
        )
    )
    {
        return FReply::Unhandled();
    }

    const float ZoomFactor =
        FMath::Pow(
            CanvasZoomWheelFactor,
            WheelDelta
        );

    SetCanvasZoomAtPosition(
        CanvasZoom *
        ZoomFactor,
        LocalPosition,
        MyGeometry.GetLocalSize()
    );

    return FReply::Handled();
}

TOptional<EMouseCursor::Type>
SMarginEditor::GetCursor() const
{
    if (bPanningCanvas)
    {
        return EMouseCursor::GrabHandClosed;
    }

    switch (HoveredHandle)
    {
        case EHandle::Left:
        case EHandle::Right:
        {
            return EMouseCursor::ResizeLeftRight;
        }

        case EHandle::Top:
        case EHandle::Bottom:
        {
            return EMouseCursor::ResizeUpDown;
        }

        default:
        {
            break;
        }
    }

    if (CanvasZoom > 1.0f)
    {
        return EMouseCursor::GrabHand;
    }

    return TOptional<EMouseCursor::Type>();
}

TOptional<float>
SMarginEditor::GetLeftValue() const
{
    return PixelToDisplay(
        LeftMargin,
        GetSourceWidth()
    );
}

TOptional<float>
SMarginEditor::GetTopValue() const
{
    return PixelToDisplay(
        TopMargin,
        GetSourceHeight()
    );
}

TOptional<float>
SMarginEditor::GetRightValue() const
{
    return PixelToDisplay(
        RightMargin,
        GetSourceWidth()
    );
}

TOptional<float>
SMarginEditor::GetBottomValue() const
{
    return PixelToDisplay(
        BottomMargin,
        GetSourceHeight()
    );
}

void SMarginEditor::SetLeftValue(
    float NewValue
)
{
    LeftMargin =
        DisplayToPixel(
            NewValue,
            GetSourceWidth()
        );

    ActiveHandle =
        EHandle::Left;

    ClampMargins();

    ActiveHandle =
        EHandle::None;

    UpdatePreviewWidget();

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::SetTopValue(
    float NewValue
)
{
    TopMargin =
        DisplayToPixel(
            NewValue,
            GetSourceHeight()
        );

    ActiveHandle =
        EHandle::Top;

    ClampMargins();

    ActiveHandle =
        EHandle::None;

    UpdatePreviewWidget();

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::SetRightValue(
    float NewValue
)
{
    RightMargin =
        DisplayToPixel(
            NewValue,
            GetSourceWidth()
        );

    ActiveHandle =
        EHandle::Right;

    ClampMargins();

    ActiveHandle =
        EHandle::None;

    UpdatePreviewWidget();

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::SetBottomValue(
    float NewValue
)
{
    BottomMargin =
        DisplayToPixel(
            NewValue,
            GetSourceHeight()
        );

    ActiveHandle =
        EHandle::Bottom;

    ClampMargins();

    ActiveHandle =
        EHandle::None;

    UpdatePreviewWidget();

    Invalidate(
        EInvalidateWidgetReason::Paint
    );
}

void SMarginEditor::OnLeftValueChanged(
    float NewValue
)
{
    SetLeftValue(
        NewValue
    );
}

void SMarginEditor::OnTopValueChanged(
    float NewValue
)
{
    SetTopValue(
        NewValue
    );
}

void SMarginEditor::OnRightValueChanged(
    float NewValue
)
{
    SetRightValue(
        NewValue
    );
}

void SMarginEditor::OnBottomValueChanged(
    float NewValue
)
{
    SetBottomValue(
        NewValue
    );
}

void SMarginEditor::OnLeftValueCommitted(
    float NewValue,
    ETextCommit::Type CommitType
)
{
    SetLeftValue(
        NewValue
    );
}

void SMarginEditor::OnTopValueCommitted(
    float NewValue,
    ETextCommit::Type CommitType
)
{
    SetTopValue(
        NewValue
    );
}

void SMarginEditor::OnRightValueCommitted(
    float NewValue,
    ETextCommit::Type CommitType
)
{
    SetRightValue(
        NewValue
    );
}

void SMarginEditor::OnBottomValueCommitted(
    float NewValue,
    ETextCommit::Type CommitType
)
{
    SetBottomValue(
        NewValue
    );
}

FReply SMarginEditor::OnApplyClicked()
{
    if (!ApplyMargins())
    {
        FMessageDialog::Open(EAppMsgType::Ok, NSLOCTEXT("MarginEditor", "ApplyFailed", "The brush changed or is no longer editable. Close this window and reopen Margin Editor from Details."));
        return FReply::Handled();
    }
    SaveCloseWindowOnApplySetting();

    if (bCloseWindowOnApply)
    {
        TSharedPtr<SWindow> Window =
            FSlateApplication::Get().FindWidgetWindow(
                AsShared()
            );

        if (Window.IsValid())
        {
            Window->RequestDestroyWindow();
        }
    }

    return FReply::Handled();
}

FReply SMarginEditor::OnCancelClicked()
{
    TSharedPtr<SWindow> Window =
        FSlateApplication::Get().FindWidgetWindow(
            AsShared()
        );

    if (Window.IsValid())
    {
        Window->RequestDestroyWindow();
    }

    return FReply::Handled();
}

#include "Brushes/SlateImageBrush.h"
#include "Containers/Ticker.h"
#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/Docking/TabManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Styling/AppStyle.h"
#include "Styling/StyleColors.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/SMultiLineEditableText.h"
#include "Widgets/Views/STableViewBase.h"

#define LOCTEXT_NAMESPACE "NiagaraExpressionExpander"

namespace NiagaraExpressionExpander
{
// NiagaraEditorWidgets keeps its row classes private. Match only the full-row
// expression layout, without reaching into the widget or its view model.
static TSharedPtr<SWidget> Child(const TSharedPtr<SWidget>& Parent, FName Type)
{
	if (FChildren* Children = Parent ? Parent->GetChildren() : nullptr)
	{
		for (int32 Index = 0; Index < Children->Num(); ++Index)
		{
			TSharedRef<SWidget> Widget = Children->GetChildAt(Index);
			if (Widget->GetType() == Type)
			{
				return Widget;
			}
		}
	}
	return nullptr;
}

static TSharedPtr<SHorizontalBox> FindRow(const TSharedRef<SWidget>& Input)
{
	auto DropTarget = Child(Input, "SNiagaraParameterDropTarget");
	auto Row = Child(Child(DropTarget, "SOverlay"), "SHorizontalBox");
	return Child(Row, "SNiagaraStackIndent") ? StaticCastSharedPtr<SHorizontalBox>(Row) : nullptr;
}

static TSharedPtr<SMultiLineEditableText> FindEditor(const TSharedPtr<SHorizontalBox>& Row)
{
	auto Value = Child(Child(Row, "SBox"), "SHorizontalBox");
	auto Text = Child(Child(Value, "SBorder"), "SMultiLineEditableText");
	return StaticCastSharedPtr<SMultiLineEditableText>(Text);
}

static void RefreshList(const TSharedPtr<SWidget>& Widget)
{
	for (auto Parent = Widget->GetParentWidget(); Parent; Parent = Parent->GetParentWidget())
	{
		if (Parent->IsTableView())
		{
			StaticCastSharedPtr<STableViewBase>(Parent)->RequestListRefresh();
			break;
		}
	}
}

class FExpressionToggle : public TSharedFromThis<FExpressionToggle>
{
public:
	void Attach(const TSharedRef<SWidget>& Input, const TSharedPtr<SHorizontalBox>& Row, const TSharedPtr<SMultiLineEditableText>& Text)
	{
		Editor = Text;
		// A regular stack row has a separate status column to the right of
		// the splitter. Other layouts can still use the end of the value box.
		auto ValueBox = Input->GetParentWidget();
		auto Splitter = ValueBox ? ValueBox->GetParentWidget() : nullptr;
		auto Outer = Splitter && Splitter->GetType() == "SSplitter" ? Splitter->GetParentWidget() : nullptr;
		if (Outer && Outer->GetType() == "SHorizontalBox")
		{
			IssueIcon = Child(Outer, "SNiagaraStackIssueIcon");
		}
		auto Panel = IssueIcon.IsValid() ? StaticCastSharedPtr<SHorizontalBox>(Outer) : Row;
		Host = Panel;
		Panel->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(TAttribute<FMargin>::CreateSP(this, &FExpressionToggle::GetPadding))
			[
				SAssignNew(Button, SButton)
				.Tag("NiagaraExpressionExpander.Toggle")
				.ButtonStyle(FAppStyle::Get(), "HoverHintOnly")
				.ContentPadding(1.f)
				.IsFocusable(false)
				.ToolTipText(this, &FExpressionToggle::GetToolTip)
				.OnClicked(this, &FExpressionToggle::Toggle)
				[
					SNew(SImage)
					.Image(this, &FExpressionToggle::GetIcon)
					.ColorAndOpacity(this, &FExpressionToggle::GetIconColor)
				]
			];
	}

	void Update(const TSharedPtr<SMultiLineEditableText>& Text)
	{
		// Committing an expression can rebuild the inner editor in place.
		if (Editor.Pin() != Text)
		{
			Editor = Text;
			if (bExpanded)
			{
				SetWrapping(Text, true);
			}
		}
		const float Height = Text->GetDesiredSize().Y;
		if (bExpanded && Height != LastHeight)
		{
			// Keep the virtualized stack's scroll range in sync after reflow.
			RefreshList(Text);
		}
		LastHeight = Height;
	}

	void Detach()
	{
		if (bExpanded && Editor.IsValid())
		{
			SetWrapping(Editor.Pin(), false);
		}
		if (auto Panel = Host.Pin())
		{
			Panel->RemoveSlot(Button.ToSharedRef());
		}
	}

private:
	FMargin GetPadding() const
	{
		if (auto Icon = IssueIcon.Pin())
		{
			// Niagara reserves a 16-unit icon plus 3 units on each side even
			// for rows without issues. An empty icon has zero desired height.
			// Reuse only that blank space, leaving real warnings unobstructed.
			const auto Size = Icon->GetDesiredSize();
			const bool bBlank = Icon->GetVisibility() != EVisibility::Collapsed && Size.Y == 0.f;
			return FMargin(bBlank ? -Size.X - 4.f : 2.f, 0.f, 2.f, 0.f);
		}
		return FMargin(2.f, 0.f, 0.f, 0.f);
	}

	static void SetWrapping(const TSharedPtr<SMultiLineEditableText>& Text, bool bWrap)
	{
		// Soft wrapping only. Niagara retains its marshaller, text binding and Enter-to-commit behavior.
		Text->SetWrappingPolicy(bWrap ? ETextWrappingPolicy::AllowPerCharacterWrapping : ETextWrappingPolicy::DefaultWrapping);
		Text->SetAutoWrapText(bWrap);
		Text->ScrollTo(Text->HasKeyboardFocus() ? Text->GetCursorLocation() : FTextLocation(0, 0));
		RefreshList(Text);
	}

	FReply Toggle()
	{
		if (auto Text = Editor.Pin())
		{
			bExpanded = !bExpanded;
			SetWrapping(Text, bExpanded);
		}
		return FReply::Handled();
	}

	const FSlateBrush* GetIcon() const
	{
		static const FString Resources = IPluginManager::Get().FindPlugin(TEXT("NiagaraExpressionExpander"))->GetBaseDir() / TEXT("Resources");
		static const FSlateVectorImageBrush Wrap(Resources / TEXT("WrapExpression.svg"), FVector2D(16, 16));
		static const FSlateVectorImageBrush SingleLine(Resources / TEXT("SingleLine.svg"), FVector2D(16, 16));
		return bExpanded ? &SingleLine : &Wrap;
	}

	FSlateColor GetIconColor() const
	{
		return bExpanded ? FStyleColors::AccentBlue : FSlateColor::UseForeground();
	}

	FText GetToolTip() const
	{
		return bExpanded ? LOCTEXT("Collapse", "Collapse expression")
			: LOCTEXT("Expand", "Show the full expression with word wrap");
	}

	TWeakPtr<SMultiLineEditableText> Editor;
	TWeakPtr<SHorizontalBox> Host;
	TWeakPtr<SWidget> IssueIcon;
	TSharedPtr<SButton> Button;
	bool bExpanded = false;
	float LastHeight = 0.f;
};

class FModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this, &FModule::Tick), 0.15f);
	}

	virtual void ShutdownModule() override
	{
		FTSTicker::RemoveTicker(Ticker);
		for (auto& Pair : Toggles)
		{
			Pair.Value->Detach();
		}
		Toggles.Empty();
	}

private:
	bool Tick(float)
	{
		if (!GEditor || !FSlateApplication::IsInitialized() || IsEngineExitRequested())
		{
			return true;
		}

		for (auto It = Toggles.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.Value()->Detach();
				It.RemoveCurrent();
			}
		}

		// Only visit Niagara's Details tab, never the entire Slate application.
		if (auto* Editors = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>())
		{
			static const FName NiagaraName("Niagara");
			static const FTabId DetailsId("NiagaraSystemEditor_Details");
			for (IAssetEditorInstance* Instance : Editors->GetAllOpenEditors())
			{
				if (Instance && Instance->GetEditorName() == NiagaraName)
				{
					auto Manager = Instance->GetAssociatedTabManager();
					auto Tab = Manager ? Manager->FindExistingLiveTab(DetailsId) : nullptr;
					if (Tab && Tab->IsForeground())
					{
						Visit(Tab->GetContent());
					}
				}
			}
		}
		return true;
	}

	void Visit(const TSharedRef<SWidget>& Widget)
	{
		static const FName InputType("SNiagaraStackFunctionInputValue");
		if (Widget->GetType() == InputType)
		{
			if (auto Row = FindRow(Widget))
			{
				auto Text = FindEditor(Row);
				const TWeakPtr<SHorizontalBox> Key(Row);
				if (auto* Existing = Toggles.Find(Key))
				{
					if (Text)
					{
						(*Existing)->Update(Text);
					}
					else
					{
						(*Existing)->Detach();
						Toggles.Remove(Key);
					}
				}
				else if (Text)
				{
					auto NewToggle = MakeShared<FExpressionToggle>();
					NewToggle->Attach(Widget, Row, Text);
					Toggles.Add(Key, NewToggle);
				}
			}
			return;
		}

		if (Widget->GetVisibility().IsVisible())
		{
			if (FChildren* Children = Widget->GetChildren())
			{
				for (int32 Index = 0; Index < Children->Num(); ++Index)
				{
					Visit(Children->GetChildAt(Index));
				}
			}
		}
	}

	FTSTicker::FDelegateHandle Ticker;
	TMap<TWeakPtr<SHorizontalBox>, TSharedRef<FExpressionToggle>> Toggles;
};
}

IMPLEMENT_MODULE(NiagaraExpressionExpander::FModule, NiagaraExpressionExpander)

#undef LOCTEXT_NAMESPACE

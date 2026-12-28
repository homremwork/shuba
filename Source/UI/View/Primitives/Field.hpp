#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

namespace shuba::ui {
struct FieldModel final {
	// Aggregate initialization requires this reference.
	// cppcheck-suppress uninitMemberVarNoCtor
	juce::TextEditor& editor;
	juce::String label;
	juce::String placeholder;
	juce::TextEditor* currency{};
	juce::String currency_label;
	juce::String suggested_currency;
	juce::String shortcut_label;
	bool multiline{};
	bool enabled{true};
	juce::String error;
	std::function<void()> dismiss_error;
};

// Labels remain visible while editing and when an existing value is loaded.
// The component borrows the persistent editors owned by the app shell.
class FieldComponent final
	: public juce::Component
	, private juce::TextEditor::Listener {
public:
	explicit FieldComponent(FieldModel model);
	~FieldComponent() override;

	[[nodiscard]] int preferred_height() const noexcept;
	void resized() override;
	void paint(juce::Graphics& graphics) override;

private:
	void textEditorTextChanged(juce::TextEditor&) override;
	void attach(juce::TextEditor& editor, const juce::String& name,
				const juce::String& placeholder, bool multiline);
	void detach(juce::TextEditor& editor);
	[[nodiscard]] bool offer_currency() const;
	void update_shortcut();

	FieldModel field;
	std::unique_ptr<juce::TextButton> shortcut;
};
}	 // namespace shuba::ui

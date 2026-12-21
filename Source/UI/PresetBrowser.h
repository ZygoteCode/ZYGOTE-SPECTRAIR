#pragma once

#include "Presets/PresetManager.h"
#include "Presets/SettingsSlots.h"
#include "UI/Theme.h"

#include <functional>

namespace spectrair::ui
{
/** Preset browser panel: search over names, descriptions, sources and tags, filters by category and tag,
    favourites, details of the selected preset, one-click audition, and "compare": the preset goes into slot B
    so that A/B and the morph slider work against the current settings. Fully usable from the keyboard
    (type to search, arrows to audition, Return to accept, Escape to go back to the settings before). */
class PresetBrowser final : public juce::Component, private juce::ListBoxModel
{
public:
    PresetBrowser (presets::PresetManager& manager, presets::SettingsSlots& slots);

    /** Rebuilds the list and remembers the present settings for Escape / "BACK". */
    void open();
    std::function<void()> onClose;
    std::function<void()> onSlotsChanged;

    void resized() override;
    void paint (juce::Graphics&) override;
    bool keyPressed (const juce::KeyPress&) override;

    /** Preset indices shown now (tests). */
    [[nodiscard]] const std::vector<int>& shown() const noexcept { return rows; }
    void setSearch (const juce::String& text) { search.setText (text, false); filter(); }

private:
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int row) override;
    void returnKeyPressed (int) override { close (false); }
    juce::String getNameForRow (int row) override;
    void filter();
    void showDetails();
    void close (bool restore);
    [[nodiscard]] int selectedPreset() const;

    presets::PresetManager& manager;
    presets::SettingsSlots& slots;
    juce::TextEditor search, details;
    juce::ComboBox category, tag;
    juce::ListBox list { "Presets", this };
    juce::TextButton favourite { "FAVOURITE" }, compare { "COMPARE AS B" }, back { "BACK" }, done { "USE" };
    juce::Label count;
    std::vector<int> rows;
    std::vector<float> before;
    juce::String nameBefore;
    bool loading = false;
};
} // namespace spectrair::ui

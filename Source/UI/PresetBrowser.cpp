#include "UI/PresetBrowser.h"

namespace spectrair::ui
{
PresetBrowser::PresetBrowser (presets::PresetManager& m, presets::SettingsSlots& s) : manager (m), slots (s)
{
    setTitle ("Preset browser");
    setWantsKeyboardFocus (true);
    for (auto* c : std::initializer_list<juce::Component*> { &search, &category, &tag, &list, &details, &favourite, &compare, &back, &done, &count })
        addAndMakeVisible (c);
    search.setTextToShowWhenEmpty ("Search: name, source, result, tag...", colours::textMuted);
    search.setTitle ("Search presets");
    search.setFont (font (14.0f));
    search.setJustification (juce::Justification::centredLeft);
    search.onTextChange = [this] { filter(); };
    search.onReturnKey = [this] { list.selectRow (0); list.grabKeyboardFocus(); };
    search.onEscapeKey = [this] { close (true); };
    category.setTitle ("Category");
    category.onChange = [this] { filter(); };
    tag.setTitle ("Tag");
    tag.onChange = [this] { filter(); };
    list.setRowHeight (24);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setTitle ("Presets: arrow keys audition, Return accepts, Escape goes back");
    details.setMultiLine (true);
    details.setReadOnly (true);
    details.setCaretVisible (false);
    details.setFont (font (13.0f));
    details.setTitle ("Preset details");
    details.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    details.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    details.setColour (juce::TextEditor::textColourId, colours::textSecondary);
    count.setFont (font (12.0f));
    count.setColour (juce::Label::textColourId, colours::textMuted);
    favourite.setTooltip ("Add the selected preset to the favourites or remove it");
    compare.setTooltip ("Put the selected preset into slot B and the settings you had into slot A, then use A/B and the morph slider");
    back.setTooltip ("Return to the settings before the browser was opened (Escape)");
    done.setTooltip ("Keep the selected preset (Return)");
    favourite.onClick = [this] { manager.toggleFavourite (selectedPreset()); list.repaint(); };
    compare.onClick = [this] {
        const int i = selectedPreset();
        const auto values = manager.valuesOf (i);
        if (values.empty()) return;
        manager.load (i); // slot B is what is being heard
        slots.compare (before, values, manager.getPresets()[(size_t) i].name);
        close (false);
        if (onSlotsChanged) onSlotsChanged();
    };
    back.onClick = [this] { close (true); };
    done.onClick = [this] { close (false); };
}

void PresetBrowser::open()
{
    manager.refresh();
    before = slots.current();
    nameBefore = manager.getCurrentName();
    const auto keepCategory = category.getText(), keepTag = tag.getText();
    category.clear (juce::dontSendNotification);
    tag.clear (juce::dontSendNotification);
    category.addItem ("All categories", 1);
    category.addItem ("Favourites", 2);
    category.addItem ("User presets", 3);
    category.addSeparator();
    juce::StringArray names;
    for (const auto& p : manager.getPresets())
        if (p.factory) names.addIfNotAlreadyThere (p.category);
    category.addItemList (names, 10);
    tag.addItem ("Any tag", 1);
    tag.addItemList (manager.allTags(), 10);
    category.setSelectedId (1, juce::dontSendNotification);
    tag.setSelectedId (1, juce::dontSendNotification);
    if (keepCategory.isNotEmpty()) category.setText (keepCategory, juce::dontSendNotification);
    if (keepTag.isNotEmpty()) tag.setText (keepTag, juce::dontSendNotification);
    filter();
    setVisible (true);
    toFront (false);
    if (isShowing())
        search.grabKeyboardFocus();
}

int PresetBrowser::selectedPreset() const
{
    const int row = list.getSelectedRow();
    return row >= 0 && row < (int) rows.size() ? rows[(size_t) row] : -1;
}

void PresetBrowser::filter()
{
    const auto& all = manager.getPresets();
    rows.clear();
    for (int i = 0; i < (int) all.size(); ++i)
    {
        const auto& p = all[(size_t) i];
        const int c = category.getSelectedId();
        if (c == 2 && ! manager.isFavourite (i)) continue;
        if (c == 3 && p.factory) continue;
        if (c >= 10 && (! p.factory || p.category != category.getText())) continue;
        if (tag.getSelectedId() >= 10 && ! p.tags.contains (tag.getText())) continue;
        if (presets::PresetManager::matches (p, search.getText()))
            rows.push_back (i);
    }
    loading = true; // only show the current preset, do not load anything
    list.updateContent();
    list.deselectAllRows();
    const int current = manager.getCurrentIndex();
    for (int r = 0; r < (int) rows.size(); ++r)
        if (rows[(size_t) r] == current)
            list.selectRow (r);
    loading = false;
    count.setText (juce::String (rows.size()) + " of " + juce::String (all.size()) + " presets", juce::dontSendNotification);
    list.repaint();
    showDetails();
}

void PresetBrowser::showDetails()
{
    const int i = selectedPreset();
    favourite.setEnabled (i >= 0);
    compare.setEnabled (i >= 0);
    if (i < 0)
    {
        details.setText ("Select a preset to hear it.\n\nArrow keys audition the next one, Return keeps it, Escape brings back the settings you had.", false);
        return;
    }
    const auto& p = manager.getPresets()[(size_t) i];
    juce::String t;
    t << p.name << "\n" << p.category << (p.intensity.isNotEmpty() ? "  /  " + p.intensity : juce::String()) << "\n\n" << p.description << "\n";
    auto line = [&t] (const char* title, const juce::String& text) { if (text.isNotEmpty()) t << "\n" << title << ": " << text << "\n"; };
    line ("Source", p.intendedSource);
    if (p.intendedResult != p.description) line ("Result", p.intendedResult);
    line ("Limits", p.limitations);
    line ("Notes", p.notes);
    line ("Tags", p.tags.joinIntoString (", "));
    details.setText (t, false);
    details.moveCaretToTop (false);
}

juce::String PresetBrowser::getNameForRow (int row)
{
    if (row < 0 || row >= (int) rows.size()) return {};
    const auto& p = manager.getPresets()[(size_t) rows[(size_t) row]];
    return p.name + ", " + p.category + (manager.isFavourite (rows[(size_t) row]) ? ", favourite" : "");
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int width, int height, bool selected)
{
    if (row < 0 || row >= (int) rows.size())
        return;
    const auto& p = manager.getPresets()[(size_t) rows[(size_t) row]];
    if (selected)
    {
        g.setColour (colours::enhance.withAlpha (0.18f));
        g.fillRoundedRectangle (juce::Rectangle<int> (width, height).toFloat().reduced (1.0f), 4.0f);
    }
    auto r = juce::Rectangle<int> (width, height).reduced (6, 0);
    g.setFont (font (13.0f));
    g.setColour (manager.isFavourite (rows[(size_t) row]) ? colours::harmonics : colours::panelEdge);
    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xe2\x98\x85")), r.removeFromLeft (20), juce::Justification::centredLeft);
    g.setColour (colours::textMuted);
    g.drawText (p.factory ? p.category : "User", r.removeFromRight (190), juce::Justification::centredRight);
    g.setColour (selected ? colours::textPrimary : colours::textSecondary);
    g.drawText (p.name, r, juce::Justification::centredLeft);
}

void PresetBrowser::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (e.x < 26 && row >= 0 && row < (int) rows.size()) // the star
    {
        manager.toggleFavourite (rows[(size_t) row]);
        list.repaint();
    }
}

void PresetBrowser::selectedRowsChanged (int)
{
    if (! loading && selectedPreset() >= 0)
        manager.load (selectedPreset());
    showDetails();
}

void PresetBrowser::close (bool restore)
{
    if (restore && ! before.empty())
    {
        slots.apply (before);
        manager.markCurrent (nameBefore);
    }
    setVisible (false);
    if (onClose) onClose();
}

bool PresetBrowser::keyPressed (const juce::KeyPress& k)
{
    if (k != juce::KeyPress::escapeKey)
        return false;
    close (true);
    return true;
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced (14, 12);
    auto top = r.removeFromTop (30);
    tag.setBounds (top.removeFromRight (150));
    top.removeFromRight (8);
    category.setBounds (top.removeFromRight (210));
    top.removeFromRight (8);
    search.setBounds (top);
    r.removeFromTop (8);
    auto bottom = r.removeFromBottom (30);
    done.setBounds (bottom.removeFromRight (90));
    bottom.removeFromRight (6);
    back.setBounds (bottom.removeFromRight (90));
    bottom.removeFromRight (6);
    compare.setBounds (bottom.removeFromRight (140));
    bottom.removeFromRight (6);
    favourite.setBounds (bottom.removeFromRight (110));
    count.setBounds (bottom);
    r.removeFromBottom (8);
    auto right = r.removeFromRight (r.getWidth() * 2 / 5);
    r.removeFromRight (12);
    list.setBounds (r);
    details.setBounds (right);
}

void PresetBrowser::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat(), 8.0f);
    g.setColour (colours::panelRaised.withAlpha (0.35f));
    g.fillRoundedRectangle (list.getBounds().toFloat().expanded (3.0f), 5.0f);
}
} // namespace spectrair::ui

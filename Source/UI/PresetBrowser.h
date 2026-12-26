#pragma once

#include "../PluginProcessor.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace pulsearc::ui
{

/** Helper function that paints a miniature envelope curve preview thumbnail. */
void drawMiniCurve(juce::Graphics& g, juce::Rectangle<float> bounds,
                   const dsp::CurveData& curve, juce::Colour accent, bool highlighted = false);

/** Compact 2x8 thumbnail grid matching the minimalist Kickstart-inspired bottom curve picker. */
class CurveThumbnailGrid final : public juce::Component
{
public:
    static constexpr int kCols = 8;
    static constexpr int kRows = 2;
    static constexpr int kPerBank = kCols * kRows; // 16

    explicit CurveThumbnailGrid(PulseArcAudioProcessor& proc);

    void setBank(int bankIndex);
    void nextBank();
    void prevBank();
    int getBank() const noexcept { return bankIndex_; }
    int getNumBanks() const noexcept;
    void refresh();

    std::function<void(int)> onPresetSelected;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> getSlotBounds(int slot) const noexcept;
    int hitTestSlot(juce::Point<int> p) const noexcept;

    PulseArcAudioProcessor& processor_;
    int bankIndex_ = 0;
    int hoveredSlot_ = -1;
};

/** Compact scrollable preset list embedded in the side panel with curve thumbnails. */
class SidePresetList final : public juce::Component,
                             private juce::ListBoxModel
{
public:
    explicit SidePresetList(PulseArcAudioProcessor& proc);

    void refresh();
    void paint(juce::Graphics& g) override;
    void resized() override;

    std::function<void(int)> onPresetSelected;

private:
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;

    PulseArcAudioProcessor& processor_;
    juce::ListBox listBox_;
    int numRows_ = 0;
};

/** Full searchable, categorized Preset Browser overlay with Save / Rename / Delete support
    (completely non-modal for safe VST3 host embedding). */
class PresetBrowserOverlay final : public juce::Component
{
public:
    explicit PresetBrowserOverlay(PulseArcAudioProcessor& proc);

    void open(bool focusSaveBox = false);
    void refreshList();
    std::function<void()> onClosed;
    std::function<void()> onPresetChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

private:
    struct FilteredEntry
    {
        int globalIndex = 0;
        presets::PresetData data;
    };

    class PresetGridList final : public juce::Component
    {
    public:
        PresetGridList(PresetBrowserOverlay& owner) : owner_(owner) {}
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDoubleClick(const juce::MouseEvent& e) override;
        void updateHeight(int containerWidth);
    private:
        int hitTestCard(juce::Point<int> p) const;
        PresetBrowserOverlay& owner_;
        int cols_ = 3;
        int cardH_ = 88;
    };

    void rebuildFiltered();
    void setStatusMessage(const juce::String& msg, bool isError = false);
    void handleSave();
    void handleRename();
    void handleDelete();

    PulseArcAudioProcessor& processor_;
    std::vector<FilteredEntry> filtered_;
    juce::String activeCategory_ = "All";
    int selectedGlobalIndex_ = 0;

    juce::TextEditor searchBox_;
    juce::ComboBox categoryCombo_;
    juce::TextEditor nameInput_;
    juce::TextButton saveBtn_ { "SAVE" };
    juce::TextButton renameBtn_ { "RENAME" };
    juce::TextButton deleteBtn_ { "DELETE" };
    juce::TextButton closeBtn_ { "X" };

    juce::Viewport viewport_;
    PresetGridList gridList_;

    juce::String statusMsg_;
    bool statusIsError_ = false;
    juce::Rectangle<int> panelBounds_;
};

} // namespace pulsearc::ui

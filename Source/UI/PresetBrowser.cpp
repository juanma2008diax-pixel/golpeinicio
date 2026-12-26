#include "PresetBrowser.h"

#include <algorithm>

namespace pulsearc::ui
{

void drawMiniCurve(juce::Graphics& g, juce::Rectangle<float> bounds,
                   const dsp::CurveData& curve, juce::Colour accent, bool highlighted)
{
    g.setColour(highlighted ? Theme::bgOuter : Theme::bgCanvas);
    g.fillRoundedRectangle(bounds, 3.0f);

    const auto inner = bounds.reduced(3.0f, 3.0f);
    juce::Path line;
    juce::Path fill;
    fill.startNewSubPath(inner.getX(), inner.getBottom());

    constexpr int steps = 40;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const float y = curve.evaluate(t);
        const float px = inner.getX() + t * inner.getWidth();
        const float py = inner.getBottom() - y * inner.getHeight();
        if (i == 0) line.startNewSubPath(px, py);
        else line.lineTo(px, py);
        fill.lineTo(px, py);
    }

    fill.lineTo(inner.getRight(), inner.getBottom());
    fill.closeSubPath();

    g.setColour(accent.withAlpha(highlighted ? 0.30f : 0.12f));
    g.fillPath(fill);
    g.setColour(highlighted ? accent.brighter(0.25f) : accent.withAlpha(0.85f));
    g.strokePath(line, juce::PathStrokeType(highlighted ? 1.8f : 1.4f,
                                            juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
}

//==============================================================================
CurveThumbnailGrid::CurveThumbnailGrid(PulseArcAudioProcessor& proc)
    : processor_(proc)
{
    setRepaintsOnMouseActivity(true);
}

int CurveThumbnailGrid::getNumBanks() const noexcept
{
    const int n = std::max(1, processor_.getPresetManager().getNumPresets());
    return (n + kPerBank - 1) / kPerBank;
}

void CurveThumbnailGrid::setBank(int bankIndex)
{
    const int banks = std::max(1, getNumBanks());
    bankIndex_ = std::clamp(bankIndex, 0, banks - 1);
    repaint();
}

void CurveThumbnailGrid::nextBank()
{
    const int banks = std::max(1, getNumBanks());
    bankIndex_ = (bankIndex_ + 1) % banks;
    repaint();
}

void CurveThumbnailGrid::prevBank()
{
    const int banks = std::max(1, getNumBanks());
    bankIndex_ = (bankIndex_ - 1 + banks) % banks;
    repaint();
}

void CurveThumbnailGrid::refresh()
{
    const int banks = std::max(1, getNumBanks());
    if (bankIndex_ >= banks)
        bankIndex_ = banks - 1;
    repaint();
}

juce::Rectangle<float> CurveThumbnailGrid::getSlotBounds(int slot) const noexcept
{
    const float gap = 5.0f;
    const float w = (static_cast<float>(getWidth()) - gap * (kCols - 1)) / static_cast<float>(kCols);
    const float h = (static_cast<float>(getHeight()) - gap * (kRows - 1)) / static_cast<float>(kRows);
    const int col = slot % kCols;
    const int row = slot / kCols;
    return { col * (w + gap), row * (h + gap), w, h };
}

int CurveThumbnailGrid::hitTestSlot(juce::Point<int> p) const noexcept
{
    const auto fp = p.toFloat();
    for (int s = 0; s < kPerBank; ++s)
    {
        if (getSlotBounds(s).contains(fp))
            return s;
    }
    return -1;
}

void CurveThumbnailGrid::paint(juce::Graphics& g)
{
    const int total = processor_.getPresetManager().getNumPresets();
    const int current = processor_.getCurrentPresetIndex();
    const int baseIdx = bankIndex_ * kPerBank;

    for (int s = 0; s < kPerBank; ++s)
    {
        const auto r = getSlotBounds(s);
        const int globalIdx = baseIdx + s;
        const bool exists = (globalIdx < total);
        const bool isActive = exists && (globalIdx == current);
        const bool isHover  = exists && (s == hoveredSlot_);

        if (!exists)
        {
            g.setColour(Theme::bgCanvas.withAlpha(0.55f));
            g.fillRoundedRectangle(r, 4.5f);
            g.setColour(Theme::borderSubtle.withAlpha(0.45f));
            g.drawRoundedRectangle(r.reduced(0.5f), 4.5f, 0.8f);
            continue;
        }

        const auto& preset = processor_.getPresetManager().getPreset(globalIdx);

        // Card fill & border
        if (isActive)
        {
            g.setColour(Theme::yellow.withAlpha(0.18f));
            g.fillRoundedRectangle(r.expanded(1.0f), 5.5f);
            g.setColour(juce::Colour(0xFF282417));
            g.fillRoundedRectangle(r, 4.5f);
            g.setColour(Theme::yellow);
            g.drawRoundedRectangle(r.reduced(0.6f), 4.5f, 1.8f);
        }
        else
        {
            g.setColour(isHover ? juce::Colour(0xFF2E3138) : juce::Colour(0xFF23252A));
            g.fillRoundedRectangle(r, 4.5f);
            g.setColour(isHover ? Theme::borderStrong.brighter(0.2f) : Theme::borderSubtle);
            g.drawRoundedRectangle(r.reduced(0.5f), 4.5f, 0.9f);
        }

        // Miniature curve stroke: bright yellow when active, clean neutral gray otherwise
        const auto inner = r.reduced(6.0f, 6.0f);
        juce::Path line;
        juce::Path fill;
        fill.startNewSubPath(inner.getX(), inner.getBottom());

        constexpr int steps = 40;
        for (int i = 0; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const float y = preset.curveA.evaluate(t);
            const float px = inner.getX() + t * inner.getWidth();
            const float py = inner.getBottom() - y * inner.getHeight();
            if (i == 0) line.startNewSubPath(px, py);
            else line.lineTo(px, py);
            fill.lineTo(px, py);
        }
        fill.lineTo(inner.getRight(), inner.getBottom());
        fill.closeSubPath();

        if (isActive)
        {
            g.setColour(Theme::yellow.withAlpha(0.22f));
            g.fillPath(fill);
            g.setColour(Theme::yellow.withAlpha(0.30f));
            g.strokePath(line, juce::PathStrokeType(3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(Theme::yellowBright);
            g.strokePath(line, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        else
        {
            g.setColour(isHover ? juce::Colour(0xFFCBD0D9) : juce::Colour(0xFF9398A2));
            g.strokePath(line, juce::PathStrokeType(1.65f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
}

void CurveThumbnailGrid::mouseDown(const juce::MouseEvent& e)
{
    const int slot = hitTestSlot(e.getPosition());
    if (slot < 0) return;

    const int globalIdx = bankIndex_ * kPerBank + slot;
    if (globalIdx >= 0 && globalIdx < processor_.getPresetManager().getNumPresets())
    {
        if (onPresetSelected)
            onPresetSelected(globalIdx);
        repaint();
    }
}

void CurveThumbnailGrid::mouseMove(const juce::MouseEvent& e)
{
    const int slot = hitTestSlot(e.getPosition());
    if (slot != hoveredSlot_)
    {
        hoveredSlot_ = slot;
        setMouseCursor(slot >= 0 && (bankIndex_ * kPerBank + slot) < processor_.getPresetManager().getNumPresets()
                           ? juce::MouseCursor::PointingHandCursor
                           : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void CurveThumbnailGrid::mouseExit(const juce::MouseEvent&)
{
    hoveredSlot_ = -1;
    repaint();
}

//==============================================================================
SidePresetList::SidePresetList(PulseArcAudioProcessor& proc)
    : processor_(proc)
{
    listBox_.setModel(this);
    listBox_.setRowHeight(29);
    listBox_.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    listBox_.setOutlineThickness(0);
    addAndMakeVisible(listBox_);
    refresh();
}

void SidePresetList::refresh()
{
    numRows_ = processor_.getPresetManager().getNumPresets();
    listBox_.updateContent();
    listBox_.selectRow(processor_.getCurrentPresetIndex(), false, true);
    listBox_.repaint();
}

void SidePresetList::paint(juce::Graphics& /*g*/) {}

void SidePresetList::resized()
{
    listBox_.setBounds(getLocalBounds());
}

int SidePresetList::getNumRows()
{
    return numRows_;
}

void SidePresetList::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool /*selected*/)
{
    if (row < 0 || row >= processor_.getPresetManager().getNumPresets())
        return;

    const auto& preset = processor_.getPresetManager().getPreset(row);
    const bool isCurrent = (row == processor_.getCurrentPresetIndex());
    const auto r = juce::Rectangle<float>(2.0f, 1.5f, static_cast<float>(width - 6), static_cast<float>(height - 3));

    if (isCurrent)
    {
        g.setColour(Theme::cyanSoft);
        g.fillRoundedRectangle(r, 4.5f);
        g.setColour(Theme::cyan.withAlpha(0.70f));
        g.drawRoundedRectangle(r, 4.5f, 1.0f);
    }
    else
    {
        g.setColour(Theme::bgControl.withAlpha(0.75f));
        g.fillRoundedRectangle(r, 4.5f);
    }

    const juce::Colour accent = preset.isFactory ? Theme::cyan : Theme::purpleBright;
    drawMiniCurve(g, { r.getX() + 4.0f, r.getY() + 3.5f, 42.0f, r.getHeight() - 7.0f },
                  preset.curveA, accent, isCurrent);

    g.setFont(Theme::font(11.0f, isCurrent));
    g.setColour(isCurrent ? Theme::textPrimary : Theme::textSecondary);
    g.drawFittedText(preset.name,
                     static_cast<int>(r.getX() + 52.0f), static_cast<int>(r.getY() + 1.0f),
                     std::max(20, static_cast<int>(r.getWidth() - 88.0f)), static_cast<int>(r.getHeight() - 2.0f),
                     juce::Justification::centredLeft, 1);

    // Beat division badge
    const int dIdx = std::clamp(preset.divisionIdx, 0, static_cast<int>(kDivisions.size()) - 1);
    g.setFont(Theme::monoFont(8.5f, true));
    g.setColour(isCurrent ? accent : Theme::textMuted);
    g.drawFittedText(kDivisions[static_cast<size_t>(dIdx)].label,
                     static_cast<int>(r.getRight() - 34.0f), static_cast<int>(r.getY()),
                     30, static_cast<int>(r.getHeight()), juce::Justification::centredRight, 1);
}

void SidePresetList::listBoxItemClicked(int row, const juce::MouseEvent&)
{
    if (row >= 0 && row < processor_.getPresetManager().getNumPresets())
    {
        if (onPresetSelected)
            onPresetSelected(row);
        listBox_.repaint();
    }
}

//==============================================================================
void PresetBrowserOverlay::PresetGridList::updateHeight(int containerWidth)
{
    cols_ = (containerWidth >= 660) ? 3 : 2;
    const int rows = (static_cast<int>(owner_.filtered_.size()) + cols_ - 1) / cols_;
    setSize(std::max(100, containerWidth), std::max(120, rows * (cardH_ + 8) + 8));
}

int PresetBrowserOverlay::PresetGridList::hitTestCard(juce::Point<int> p) const
{
    const int gap = 8;
    const int cardW = (getWidth() - gap * (cols_ + 1)) / std::max(1, cols_);
    if (cardW <= 10) return -1;

    const int col = (p.x - gap) / (cardW + gap);
    const int row = (p.y - gap) / (cardH_ + gap);
    if (col < 0 || col >= cols_ || row < 0) return -1;

    const int idx = row * cols_ + col;
    if (idx < 0 || idx >= static_cast<int>(owner_.filtered_.size())) return -1;
    return idx;
}

void PresetBrowserOverlay::PresetGridList::paint(juce::Graphics& g)
{
    const int gap = 8;
    const int cardW = (getWidth() - gap * (cols_ + 1)) / std::max(1, cols_);

    for (size_t i = 0; i < owner_.filtered_.size(); ++i)
    {
        const int col = static_cast<int>(i) % cols_;
        const int row = static_cast<int>(i) / cols_;
        const auto card = juce::Rectangle<float>(
            static_cast<float>(gap + col * (cardW + gap)),
            static_cast<float>(gap + row * (cardH_ + gap)),
            static_cast<float>(cardW),
            static_cast<float>(cardH_));

        const auto& entry = owner_.filtered_[i];
        const bool isSel = (entry.globalIndex == owner_.selectedGlobalIndex_);
        const bool isLoaded = (entry.globalIndex == owner_.processor_.getCurrentPresetIndex());
        const juce::Colour accent = entry.data.isFactory ? Theme::cyan : Theme::purpleBright;

        Theme::drawCard(g, card, 6.0f,
                        isSel ? Theme::bgCardRaised : Theme::bgCard,
                        isSel ? accent : (isLoaded ? accent.withAlpha(0.55f) : Theme::borderSubtle));

        drawMiniCurve(g, { card.getX() + 7.0f, card.getY() + 7.0f, 76.0f, card.getHeight() - 14.0f },
                      entry.data.curveA, accent, isSel || isLoaded);

        const int textX = static_cast<int>(card.getX() + 90.0f);
        const int textW = std::max(20, static_cast<int>(card.getWidth() - 97.0f));

        g.setFont(Theme::font(12.5f, true));
        g.setColour(isSel ? Theme::textPrimary : Theme::textPrimary.withAlpha(0.92f));
        g.drawFittedText(entry.data.name, textX, static_cast<int>(card.getY() + 8.0f), textW, 18,
                         juce::Justification::centredLeft, 1);

        const int dIdx = std::clamp(entry.data.divisionIdx, 0, static_cast<int>(kDivisions.size()) - 1);
        const juce::String meta = entry.data.category + "  |  " + kDivisions[static_cast<size_t>(dIdx)].label
            + (entry.data.stereoMode == 1 ? "  |  L/R" : (entry.data.stereoMode == 2 ? "  |  M/S" : ""));
        g.setFont(Theme::monoFont(9.0f, false));
        g.setColour(accent.withAlpha(0.88f));
        g.drawFittedText(meta, textX, static_cast<int>(card.getY() + 26.0f), textW, 14,
                         juce::Justification::centredLeft, 1);

        g.setFont(Theme::font(10.0f, false));
        g.setColour(Theme::textMuted);
        g.drawFittedText(entry.data.description.isNotEmpty() ? entry.data.description
                                                             : (entry.data.isFactory ? "Factory preset" : "Custom user preset"),
                         textX, static_cast<int>(card.getY() + 42.0f), textW, 34,
                         juce::Justification::topLeft, 2);
    }

    if (owner_.filtered_.empty())
    {
        g.setFont(Theme::font(13.0f, false));
        g.setColour(Theme::textMuted);
        g.drawFittedText("No presets match your filter.", getLocalBounds(), juce::Justification::centred, 1);
    }
}

void PresetBrowserOverlay::PresetGridList::mouseDown(const juce::MouseEvent& e)
{
    const int idx = hitTestCard(e.getPosition());
    if (idx < 0) return;

    const auto& entry = owner_.filtered_[static_cast<size_t>(idx)];
    owner_.selectedGlobalIndex_ = entry.globalIndex;
    owner_.nameInput_.setText(entry.data.name, false);
    owner_.processor_.applyPreset(entry.globalIndex, true);
    owner_.setStatusMessage("Loaded: " + entry.data.name, false);
    if (owner_.onPresetChanged) owner_.onPresetChanged();
    repaint();
}

void PresetBrowserOverlay::PresetGridList::mouseDoubleClick(const juce::MouseEvent& e)
{
    const int idx = hitTestCard(e.getPosition());
    if (idx < 0) return;

    const auto& entry = owner_.filtered_[static_cast<size_t>(idx)];
    owner_.processor_.applyPreset(entry.globalIndex, true);
    if (owner_.onPresetChanged) owner_.onPresetChanged();
    owner_.setVisible(false);
    if (owner_.onClosed) owner_.onClosed();
}

//==============================================================================
PresetBrowserOverlay::PresetBrowserOverlay(PulseArcAudioProcessor& proc)
    : processor_(proc), gridList_(*this)
{
    searchBox_.setTextToShowWhenEmpty("Search presets...", Theme::textMuted);
    searchBox_.onTextChange = [this] { rebuildFiltered(); };
    addAndMakeVisible(searchBox_);

    categoryCombo_.onChange = [this]
    {
        activeCategory_ = categoryCombo_.getText();
        rebuildFiltered();
    };
    addAndMakeVisible(categoryCombo_);

    nameInput_.setTextToShowWhenEmpty("Preset name...", Theme::textMuted);
    addAndMakeVisible(nameInput_);

    saveBtn_.getProperties().set("accentColour", static_cast<int>(Theme::cyan.getARGB()));
    saveBtn_.onClick = [this] { handleSave(); };
    addAndMakeVisible(saveBtn_);

    renameBtn_.getProperties().set("accentColour", static_cast<int>(Theme::purpleBright.getARGB()));
    renameBtn_.onClick = [this] { handleRename(); };
    addAndMakeVisible(renameBtn_);

    deleteBtn_.getProperties().set("accentColour", static_cast<int>(Theme::crimson.getARGB()));
    deleteBtn_.onClick = [this] { handleDelete(); };
    addAndMakeVisible(deleteBtn_);

    closeBtn_.onClick = [this]
    {
        setVisible(false);
        if (onClosed) onClosed();
    };
    addAndMakeVisible(closeBtn_);

    viewport_.setViewedComponent(&gridList_, false);
    viewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport_);

    refreshList();
}

void PresetBrowserOverlay::open(bool focusSaveBox)
{
    selectedGlobalIndex_ = processor_.getCurrentPresetIndex();
    nameInput_.setText(processor_.getCurrentPresetName(), false);
    statusMsg_.clear();
    refreshList();
    setVisible(true);
    toFront(true);
    if (focusSaveBox)
    {
        nameInput_.grabKeyboardFocus();
        nameInput_.selectAll();
    }
    resized();
}

void PresetBrowserOverlay::refreshList()
{
    const auto cats = processor_.getPresetManager().getCategories();
    const juce::String prev = activeCategory_;
    categoryCombo_.clear(juce::dontSendNotification);
    for (int i = 0; i < cats.size(); ++i)
        categoryCombo_.addItem(cats[i], i + 1);
    const int prevIdx = cats.indexOf(prev);
    categoryCombo_.setSelectedItemIndex(prevIdx >= 0 ? prevIdx : 0, juce::dontSendNotification);
    activeCategory_ = categoryCombo_.getText();
    rebuildFiltered();
}

void PresetBrowserOverlay::rebuildFiltered()
{
    filtered_.clear();
    const juce::String query = searchBox_.getText().trim().toLowerCase();
    const auto& all = processor_.getPresetManager().getAllPresets();

    for (size_t i = 0; i < all.size(); ++i)
    {
        const auto& p = all[i];
        if (activeCategory_.isNotEmpty() && activeCategory_ != "All" && p.category != activeCategory_)
            continue;
        if (query.isNotEmpty()
            && !p.name.toLowerCase().contains(query)
            && !p.category.toLowerCase().contains(query)
            && !p.description.toLowerCase().contains(query))
            continue;

        filtered_.push_back({ static_cast<int>(i), p });
    }

    const int nFactory = processor_.getPresetManager().getNumFactoryPresets();
    const bool userSelected = (selectedGlobalIndex_ >= nFactory && selectedGlobalIndex_ < static_cast<int>(all.size()));
    renameBtn_.setEnabled(userSelected);
    deleteBtn_.setEnabled(userSelected);

    gridList_.updateHeight(viewport_.getMaximumVisibleWidth() > 0 ? viewport_.getMaximumVisibleWidth() : 700);
    gridList_.repaint();
}

void PresetBrowserOverlay::setStatusMessage(const juce::String& msg, bool isError)
{
    statusMsg_ = msg;
    statusIsError_ = isError;
    repaint();
}

void PresetBrowserOverlay::handleSave()
{
    const juce::String name = nameInput_.getText().trim();
    if (name.isEmpty())
    {
        setStatusMessage("Enter a preset name before saving.", true);
        return;
    }

    juce::String err;
    if (processor_.saveCurrentAsUserPreset(name, "User", &err))
    {
        selectedGlobalIndex_ = processor_.getCurrentPresetIndex();
        refreshList();
        setStatusMessage("Saved user preset: " + name, false);
        if (onPresetChanged) onPresetChanged();
    }
    else
    {
        setStatusMessage(err, true);
    }
}

void PresetBrowserOverlay::handleRename()
{
    juce::String err;
    const juce::String newName = nameInput_.getText().trim();
    if (processor_.renameUserPreset(selectedGlobalIndex_, newName, &err))
    {
        selectedGlobalIndex_ = processor_.getCurrentPresetIndex();
        refreshList();
        setStatusMessage("Renamed preset to: " + newName, false);
        if (onPresetChanged) onPresetChanged();
    }
    else
    {
        setStatusMessage(err, true);
    }
}

void PresetBrowserOverlay::handleDelete()
{
    juce::String err;
    if (processor_.deleteUserPreset(selectedGlobalIndex_, &err))
    {
        selectedGlobalIndex_ = processor_.getCurrentPresetIndex();
        refreshList();
        setStatusMessage("Deleted user preset.", false);
        if (onPresetChanged) onPresetChanged();
    }
    else
    {
        setStatusMessage(err, true);
    }
}

void PresetBrowserOverlay::mouseDown(const juce::MouseEvent& e)
{
    if (!panelBounds_.contains(e.getPosition()))
    {
        setVisible(false);
        if (onClosed) onClosed();
    }
}

void PresetBrowserOverlay::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xBB05070B));
    g.fillRect(getLocalBounds());

    Theme::drawCard(g, panelBounds_.toFloat(), 10.0f, Theme::bgPanel, Theme::cyan.withAlpha(0.45f));

    g.setFont(Theme::font(16.0f, true));
    g.setColour(Theme::textPrimary);
    g.drawFittedText("PRESET BROWSER", panelBounds_.getX() + 18, panelBounds_.getY() + 12, 220, 26,
                     juce::Justification::centredLeft, 1);

    g.setFont(Theme::monoFont(10.0f, false));
    g.setColour(Theme::textMuted);
    g.drawFittedText(juce::String(processor_.getPresetManager().getNumPresets()) + " presets  ("
                         + juce::String(processor_.getPresetManager().getNumFactoryPresets()) + " factory)",
                     panelBounds_.getX() + 168, panelBounds_.getY() + 15, 220, 20,
                     juce::Justification::centredLeft, 1);

    if (statusMsg_.isNotEmpty())
    {
        g.setFont(Theme::font(11.0f, true));
        g.setColour(statusIsError_ ? Theme::crimson : Theme::emerald);
        g.drawFittedText(statusMsg_, panelBounds_.getX() + 18, panelBounds_.getBottom() - 24,
                         panelBounds_.getWidth() - 36, 18, juce::Justification::centredLeft, 1);
    }
}

void PresetBrowserOverlay::resized()
{
    const int pw = std::min(880, getWidth() - 48);
    const int ph = std::min(560, getHeight() - 48);
    panelBounds_ = getLocalBounds().withSizeKeepingCentre(pw, ph);

    closeBtn_.setBounds(panelBounds_.getRight() - 44, panelBounds_.getY() + 12, 28, 26);

    const int topY = panelBounds_.getY() + 48;
    searchBox_.setBounds(panelBounds_.getX() + 18, topY, pw - 220, 28);
    categoryCombo_.setBounds(panelBounds_.getRight() - 192, topY, 174, 28);

    const int footerY = panelBounds_.getBottom() - 62;
    viewport_.setBounds(panelBounds_.getX() + 16, topY + 38, pw - 32, footerY - (topY + 46));
    gridList_.updateHeight(viewport_.getWidth() - 14);

    nameInput_.setBounds(panelBounds_.getX() + 18, footerY, pw - 280, 28);
    saveBtn_.setBounds(panelBounds_.getRight() - 252, footerY, 74, 28);
    renameBtn_.setBounds(panelBounds_.getRight() - 170, footerY, 78, 28);
    deleteBtn_.setBounds(panelBounds_.getRight() - 84, footerY, 66, 28);
}

} // namespace pulsearc::ui

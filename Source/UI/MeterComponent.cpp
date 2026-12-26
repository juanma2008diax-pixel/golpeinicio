#include "MeterComponent.h"
#include "../DSP/Smoothing.h"

#include <algorithm>
#include <cmath>

namespace pulsearc::ui
{

float MeterComponent::toMeterNorm(float linAmp) noexcept
{
    const float db = dsp::gainToDb(linAmp);
    return std::clamp((db + 60.0f) / 63.0f, 0.0f, 1.0f); // -60 dB .. +3 dB
}

void MeterComponent::pushLevels(float inL, float inR, float outL, float outR, float minGain) noexcept
{
    constexpr float decay = 0.84f;
    constexpr float holdDecay = 0.96f;

    inL_ = std::max(inL, inL_ * decay);
    inR_ = std::max(inR, inR_ * decay);
    outL_ = std::max(outL, outL_ * decay);
    outR_ = std::max(outR, outR_ * decay);

    holdInL_  = std::max(inL_, holdInL_ * holdDecay);
    holdInR_  = std::max(inR_, holdInR_ * holdDecay);
    holdOutL_ = std::max(outL_, holdOutL_ * holdDecay);
    holdOutR_ = std::max(outR_, holdOutR_ * holdDecay);

    if (outL > 1.0f) { clipL_ = true; clipHoldFrames_ = 45; }
    if (outR > 1.0f) { clipR_ = true; clipHoldFrames_ = 45; }
    if (clipHoldFrames_ > 0) --clipHoldFrames_;
    else { clipL_ = false; clipR_ = false; }

    const float grDb = std::max(0.0f, -dsp::gainToDb(std::max(1.0e-5f, minGain)));
    const float targetGr = std::clamp(grDb / 24.0f, 0.0f, 1.0f);
    grNorm_ = (targetGr > grNorm_) ? targetGr : (grNorm_ * 0.82f);

    repaint();
}

void MeterComponent::setSimulatedPreview(float inL, float inR, float outL, float outR, float grDb) noexcept
{
    inL_ = holdInL_ = inL;
    inR_ = holdInR_ = inR;
    outL_ = holdOutL_ = outL;
    outR_ = holdOutR_ = outR;
    grNorm_ = std::clamp(grDb / 24.0f, 0.0f, 1.0f);
    repaint();
}

void MeterComponent::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    Theme::drawCard(g, b, 6.0f, Theme::bgControl, Theme::borderSubtle);

    const float topPad = 16.0f;
    const float botPad = 14.0f;
    const float barH = std::max(10.0f, b.getHeight() - topPad - botPad);
    const float barY = b.getY() + topPad;

    const float barW = 7.0f;
    const float xInL = b.getX() + 10.0f;
    const float xInR = xInL + barW + 2.0f;
    const float xGr  = b.getCentreX() - 4.0f;
    const float xOutR = b.getRight() - 10.0f - barW;
    const float xOutL = xOutR - barW - 2.0f;

    auto drawLevelBar = [&](float x, float amp, float holdAmp, bool isClip, bool isOut)
    {
        juce::Rectangle<float> track(x, barY, barW, barH);
        g.setColour(Theme::bgOuter);
        g.fillRoundedRectangle(track, 2.0f);

        const float norm = toMeterNorm(amp);
        if (norm > 0.01f)
        {
            const float fh = barH * norm;
            juce::ColourGradient grad(isOut ? Theme::emerald : Theme::cyan, x, barY + barH,
                                      Theme::amber, x, barY + barH * 0.22f, false);
            grad.addColour(0.95, Theme::crimson);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(x, barY + barH - fh, barW, fh, 2.0f);
        }

        const float holdNorm = toMeterNorm(holdAmp);
        if (holdNorm > 0.02f)
        {
            const float hy = barY + barH - barH * holdNorm;
            g.setColour(isClip ? Theme::crimson : Theme::textPrimary.withAlpha(0.8f));
            g.fillRect(x, hy, barW, 1.5f);
        }

        // Tiny clip LED cap
        g.setColour(isClip ? Theme::crimson : Theme::borderSubtle.withAlpha(0.5f));
        g.fillRect(x, barY - 4.0f, barW, 2.5f);
    };

    drawLevelBar(xInL, inL_, holdInL_, false, false);
    drawLevelBar(xInR, inR_, holdInR_, false, false);
    drawLevelBar(xOutL, outL_, holdOutL_, clipL_, true);
    drawLevelBar(xOutR, outR_, holdOutR_, clipR_, true);

    // Center Gain-Reduction bar (drops from top!)
    juce::Rectangle<float> grTrack(xGr, barY, 8.0f, barH);
    g.setColour(Theme::bgOuter);
    g.fillRoundedRectangle(grTrack, 2.0f);
    if (grNorm_ > 0.01f)
    {
        const float gh = barH * grNorm_;
        juce::ColourGradient grGrad(Theme::purpleBright, xGr, barY,
                                    Theme::purple, xGr, barY + gh, false);
        g.setGradientFill(grGrad);
        g.fillRoundedRectangle(xGr, barY, 8.0f, gh, 2.0f);
    }

    // Labels
    g.setFont(Theme::font(8.5f, true));
    g.setColour(Theme::textMuted);
    g.drawFittedText("IN", static_cast<int>(xInL - 2), static_cast<int>(b.getBottom() - 13), 20, 12, juce::Justification::centred, 1);
    g.setColour(Theme::purpleBright.withAlpha(0.85f));
    g.drawFittedText("GR", static_cast<int>(xGr - 4), static_cast<int>(b.getBottom() - 13), 16, 12, juce::Justification::centred, 1);
    g.setColour(Theme::textMuted);
    g.drawFittedText("OUT", static_cast<int>(xOutL - 3), static_cast<int>(b.getBottom() - 13), 22, 12, juce::Justification::centred, 1);

    g.setColour(Theme::textMuted.withAlpha(0.65f));
    g.setFont(Theme::font(7.5f, true));
    g.drawFittedText("LEVEL / GR", static_cast<int>(b.getX()), static_cast<int>(b.getY() + 2),
                     static_cast<int>(b.getWidth()), 10, juce::Justification::centred, 1);
}

//==============================================================================
void SidechainMeterBar::pushValues(float peakAmp, float thresholdDb, float triggerFlash) noexcept
{
    const float db = dsp::gainToDb(peakAmp);
    const float norm = std::clamp((db + 60.0f) / 60.0f, 0.0f, 1.0f);
    levelNorm_ = std::max(norm, levelNorm_ * 0.80f);
    threshNorm_ = std::clamp((thresholdDb + 60.0f) / 60.0f, 0.0f, 1.0f);
    flash_ = std::max(triggerFlash, flash_ * 0.82f);
    repaint();
}

void SidechainMeterBar::paint(juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float ledSize = 10.0f;
    const auto track = b.withTrimmedRight(ledSize + 8.0f).reduced(0.0f, 3.0f);

    g.setColour(Theme::bgOuter);
    g.fillRoundedRectangle(track, 3.0f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(track, 3.0f, 0.8f);

    if (levelNorm_ > 0.01f)
    {
        const float fw = track.getWidth() * levelNorm_;
        juce::ColourGradient grad(Theme::purple, track.getX(), track.getY(),
                                  levelNorm_ >= threshNorm_ ? Theme::emerald : Theme::cyan,
                                  track.getX() + fw, track.getY(), false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(track.getX() + 1.0f, track.getY() + 1.0f,
                               std::max(2.0f, fw - 2.0f), track.getHeight() - 2.0f, 2.0f);
    }

    // Threshold marker line
    const float tx = track.getX() + track.getWidth() * threshNorm_;
    g.setColour(Theme::amber);
    g.fillRect(tx - 1.0f, track.getY() - 2.0f, 2.0f, track.getHeight() + 4.0f);

    // Trigger LED
    const float lx = b.getRight() - ledSize - 1.0f;
    const float ly = b.getCentreY() - ledSize * 0.5f;
    if (flash_ > 0.08f)
    {
        g.setColour(Theme::emerald.withAlpha(0.38f * flash_));
        g.fillEllipse(lx - 4.0f, ly - 4.0f, ledSize + 8.0f, ledSize + 8.0f);
    }
    g.setColour(Theme::emerald.withAlpha(0.18f + 0.82f * flash_));
    g.fillEllipse(lx, ly, ledSize, ledSize);
    g.setColour(Theme::borderStrong);
    g.drawEllipse(lx, ly, ledSize, ledSize, 0.8f);
}

} // namespace pulsearc::ui

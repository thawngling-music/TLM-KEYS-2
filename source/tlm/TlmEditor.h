/*
  TLM Signature Keys — editor.
  Original UI code for this project, built to the design Sam approved on
  2026-11-29 (reference: UI-APPROVED-V5 + FX-PAGE-APPROVED in the goal files):
  light silver/cream, gold script identity, dominant live keyboard, blue
  embedded light guide, top-bar chord indicator, separate FX page.
*/

#pragma once

#include "../JuceLibraryCode/JuceHeader.h"
#include "../PluginProcessor.h"
#include "TlmChord.h"

//==============================================================================
class TlmLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TlmLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

//==============================================================================
// Blue LED light-guide strip, embedded in the bar above the keys (Req 12).
class TlmLightGuide : public juce::Component, private juce::Timer
{
public:
    TlmLightGuide (juce::MidiKeyboardState& state, int lowNote, int highNote);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    juce::MidiKeyboardState& keyboardState;
    int low = 36, high = 96;
    double startTime = juce::Time::getMillisecondCounterHiRes();
};

//==============================================================================
// Small velocity-curve display (visual, Layer A panel).
class TlmVelocityCurve : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
};

//==============================================================================
class TlmEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TlmEditor (DexedAudioProcessor& processor);
    ~TlmEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setPage (bool fxPage);
    void showPresetMenu();
    void loadSysexCartridge();
    void showAbout();

    juce::Slider& makeKnob (juce::Slider& slider, juce::Label& label, const juce::String& text,
                            double min, double max, double value);
    void layoutKnob (juce::Slider& slider, juce::Label& label, juce::Rectangle<int> cell);

    DexedAudioProcessor& proc;
    TlmLookAndFeel lnf;

    // top bar
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    juce::TextButton presetBtn;
    juce::Label chordCaption, chordName, chordNotes;
    juce::TextButton homeTab { "HOME" }, fxTab { "FX" }, settingsBtn { "SETTINGS" };

    // home — Layer A
    juce::Slider brightKnob, toneKnob, attackKnob, releaseKnob;
    juce::Label brightLbl, toneLbl, attackLbl, releaseLbl;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneAttach;
    TlmVelocityCurve velocityCurve;

    // home — Layer B
    juce::Slider blendKnob, warmthKnob, cutoffKnob, resoKnob;
    juce::Label blendLbl, warmthLbl, cutoffLbl, resoLbl;
    juce::ToggleButton layerToggle;

    juce::TextButton fxEntryBtn;

    // centre
    TlmLightGuide lightGuide;
    juce::MidiKeyboardComponent keyboard;

    // FX page
    struct FxModuleUi
    {
        juce::ToggleButton on;
        juce::Slider k1, k2, k3;
        juce::Label title, l1, l2, l3;
        juce::Colour panel;
    };
    FxModuleUi chorusUi, tremUi, delayUi, verbUi;
    juce::MidiKeyboardComponent slimKeyboard;

    bool onFxPage = false;
    juce::String lastPresetName;
    juce::String lastChordText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TlmEditor)
};

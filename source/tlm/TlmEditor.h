/*
  TLM Signature Keys — editor.
  Original UI code for this project, built to the design Sam approved on
  2026-11-29 (references: UI-APPROVED-V5 + FX-PAGE-APPROVED in the goal
  files). V0.2: image-based build (the method Sam asked for on 2026-11-30 —
  "write the code to match this UI 100%"): the approved renders themselves
  are the editor's background plates, and every live control — knobs,
  toggles, light guide, keyboards, preset/chord readouts — is a real
  component laid over its baked counterpart at measured positions.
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
// Small round LED indicator (Home bottom strip: FX on/off state).
class TlmLed : public juce::Component
{
public:
    explicit TlmLed (juce::Colour c) : onColour (c) {}
    void setState (bool on) { if (on != state) { state = on; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    juce::Colour onColour;
    bool state = false;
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
    void syncFxSliders();

    juce::Rectangle<int> fr (float x, float y, float w, float h) const;
    void placeKnob (juce::Slider& slider, float cx, float cy, float dFrac);
    void placeLed (TlmLed& led, float cx, float cy);
    juce::Slider& makeKnob (juce::Slider& slider, double min, double max, double value);
    void makeHit (juce::TextButton& button);

    DexedAudioProcessor& proc;
    TlmLookAndFeel lnf;
    juce::Image homeImg, fxImg;

    // shared top bar — transparent hit areas over the baked tray + live labels
    juce::TextButton hitPrev, hitNext, hitPreset, hitSettings, hitHome, hitFx;
    juce::Label presetLabel, chordCaption, chordName, chordNotes;

    // home — Layer A (FM keys)
    juce::Slider brightKnob, toneKnob, attackKnob, releaseKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneAttach;

    // home — Layer B (analog pad): 3 knobs + on/off toggle, as in the approved UI
    juce::Slider blendKnob, warmthKnob, cutoffKnob;
    juce::ToggleButton layerToggle;

    // home — centre
    TlmLightGuide lightGuide;
    juce::MidiKeyboardComponent keyboard;

    // home — bottom strip: one quick knob + LED per FX, click a module for the FX page
    juce::TextButton stripHitChorus, stripHitTrem, stripHitVerb;
    juce::Slider stripChorusKnob, stripTremKnob, stripVerbKnob;
    TlmLed stripChorusLed { juce::Colour (0xff58d158) };
    TlmLed stripTremLed   { juce::Colour (0xff58d158) };
    TlmLed stripVerbLed   { juce::Colour (0xffffa726) };

    // FX page
    struct FxModuleUi
    {
        juce::ToggleButton on;
        juce::Slider k1, k2, k3;
    };
    FxModuleUi chorusUi, tremUi, delayUi, verbUi;
    juce::MidiKeyboardComponent slimKeyboard;

    bool onFxPage = false;
    juce::String lastPresetName;
    juce::String lastChordText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TlmEditor)
};

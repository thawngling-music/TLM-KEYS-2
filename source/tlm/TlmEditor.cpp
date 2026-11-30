/*
  TLM Signature Keys — editor implementation. See TlmEditor.h.

  V0.2 image-based UI: the approved renders (UI-APPROVED-V5 home,
  FX-PAGE-APPROVED) are drawn as full-window background plates and every
  live control sits exactly over its baked counterpart. All layout is in
  fractions of the window size, measured from the reference images, so the
  overlay stays registered at any window size. Nothing overlaps the preset
  tray's < > chevrons (the V0.1 "next preset" bug was a label drawn over
  the button).
*/

#include "TlmEditor.h"
#include "BinaryData.h"
#include "../core/Cartridge.h"
#include <set>

namespace
{
    const juce::Colour kGold      (0xffb8912c);
    const juce::Colour kGoldSoft  (0xffc9a227);
    const juce::Colour kCharcoal  (0xff2b2b2b);
    const juce::Colour kLedGreen  (0xff58d158);
}

//==============================================================================
TlmLookAndFeel::TlmLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, kGoldSoft);
    setColour (juce::ToggleButton::textColourId, kCharcoal);
}

void TlmLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider&)
{
    const float d = (float) juce::jmin (width, height);
    const float cx = x + width * 0.5f, cy = y + height * 0.5f;
    const float r = d * 0.5f;

    // soft drop shadow on the panel
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillEllipse (cx - r * 0.97f, cy - r * 0.88f, r * 1.94f, r * 1.94f);

    // knurled rim
    g.setColour (juce::Colour (0xff77726a));
    g.fillEllipse (cx - r, cy - r, d, d);
    g.setColour (juce::Colour (0xff9a958a));
    for (int i = 0; i < 36; ++i)
    {
        const float a = (float) i / 36.0f * juce::MathConstants<float>::twoPi;
        const float sx = std::sin (a), sy = -std::cos (a);
        g.drawLine (cx + sx * r * 0.93f, cy + sy * r * 0.93f,
                    cx + sx * r * 0.995f, cy + sy * r * 0.995f, 1.1f);
    }

    // brushed silver cap (radial shading, light from top-left)
    const float capR = r * 0.80f;
    juce::ColourGradient grad (juce::Colour (0xfffdfbf5), cx - capR * 0.55f, cy - capR * 0.65f,
                               juce::Colour (0xffaeaa9f), cx + capR * 0.45f, cy + capR * 0.75f, false);
    g.setGradientFill (grad);
    g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (juce::Colour (0xff8a857b));
    g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.45f));
    g.drawEllipse (cx - capR * 0.82f, cy - capR * 0.82f, capR * 1.64f, capR * 1.64f, 1.0f);

    // gold pointer (JUCE rotary convention: angle from 12 o'clock, clockwise)
    const float a = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float sx = std::sin (a), sy = -std::cos (a);
    g.setColour (kGold);
    g.drawLine (cx + sx * capR * 0.38f, cy + sy * capR * 0.38f,
                cx + sx * capR * 0.88f, cy + sy * capR * 0.88f, juce::jmax (1.6f, d * 0.05f));

    // centre cap dot
    g.setColour (juce::Colour (0xff7d786d));
    g.fillEllipse (cx - r * 0.09f, cy - r * 0.09f, r * 0.18f, r * 0.18f);
}

void TlmLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                       bool, bool)
{
    // LED dot on the left + small silver pill switch on the right — drawn to
    // sit exactly over the baked switch in the reference images. No text:
    // the ON/OFF / ACTIVE captions are part of the artwork.
    const auto b = button.getLocalBounds().toFloat();
    const bool on = button.getToggleState();
    const float cy = b.getCentreY();

    const float ledR = juce::jmin (5.5f, b.getHeight() * 0.20f);
    const float ledX = b.getX() + ledR + 1.5f;
    if (on)
    {
        g.setColour (kLedGreen.withAlpha (0.35f));
        g.fillEllipse (ledX - ledR * 1.9f, cy - ledR * 1.9f, ledR * 3.8f, ledR * 3.8f);
        g.setColour (kLedGreen);
        g.fillEllipse (ledX - ledR, cy - ledR, ledR * 2.0f, ledR * 2.0f);
    }
    else
    {
        g.setColour (juce::Colour (0xff8f8a7d));
        g.fillEllipse (ledX - ledR * 0.8f, cy - ledR * 0.8f, ledR * 1.6f, ledR * 1.6f);
    }

    const float swW = juce::jmin (30.0f, b.getWidth() * 0.52f);
    const float swH = juce::jmin (16.0f, b.getHeight() * 0.55f);
    const auto sw = juce::Rectangle<float> (b.getRight() - swW - 1.0f, cy - swH * 0.5f, swW, swH);
    juce::ColourGradient grad (juce::Colour (0xfff4f1ea), sw.getX(), sw.getY(),
                               juce::Colour (0xffb9b4a8), sw.getX(), sw.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (sw, swH * 0.5f);
    g.setColour (juce::Colour (0xff8a857b));
    g.drawRoundedRectangle (sw, swH * 0.5f, 1.0f);

    const float knobR = swH * 0.36f;
    const float kx = on ? sw.getRight() - knobR - 2.5f : sw.getX() + knobR + 2.5f;
    g.setColour (juce::Colour (0xff6e6a61));
    g.fillEllipse (kx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.fillEllipse (kx - knobR * 0.55f, cy - knobR * 0.75f, knobR * 0.9f, knobR * 0.7f);
}

//==============================================================================
TlmLightGuide::TlmLightGuide (juce::MidiKeyboardState& state, int lowNote, int highNote)
    : keyboardState (state), low (lowNote), high (highNote)
{
    startTimerHz (30);
}

void TlmLightGuide::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // recessed dark channel, embedded flush in the bar above the keys
    juce::ColourGradient chan (juce::Colour (0xff101216), bounds.getX(), bounds.getY(),
                               juce::Colour (0xff1d222c), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (chan);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);

    auto isBlack = [] (int n) { const int pc = n % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; };
    int numWhites = 0;
    for (int n = low; n <= high; ++n) if (! isBlack (n)) ++numWhites;
    if (numWhites == 0) return;
    const float whiteW = bounds.getWidth() / (float) numWhites;

    const double now = juce::Time::getMillisecondCounterHiRes();
    const float pulse = 0.72f + 0.28f * (float) std::sin ((now - startTime) * 0.006);

    int whiteIndex = 0;
    for (int n = low; n <= high; ++n)
    {
        float centreX;
        if (isBlack (n))
            centreX = bounds.getX() + whiteW * (float) whiteIndex;
        else
        {
            centreX = bounds.getX() + whiteW * ((float) whiteIndex + 0.5f);
            ++whiteIndex;
        }

        bool on = false;
        for (int ch = 1; ch <= 16 && ! on; ++ch)
            on = keyboardState.isNoteOn (ch, n);

        const float ledW = juce::jmax (3.0f, whiteW * 0.44f);
        const auto led = juce::Rectangle<float> (centreX - ledW * 0.5f, bounds.getCentreY() - 2.0f, ledW, 4.0f);

        if (on)
        {
            g.setColour (juce::Colour (0xff2f7bff).withAlpha (0.35f * pulse));
            g.fillEllipse (led.expanded (4.0f, 3.0f));
            g.setColour (juce::Colour (0xff6fb2ff).withAlpha (pulse));
            g.fillRoundedRectangle (led, 2.0f);
            g.setColour (juce::Colour (0xffd8ecff).withAlpha (pulse));
            g.fillRoundedRectangle (led.reduced (ledW * 0.28f, 1.2f), 1.0f);
        }
        else
        {
            g.setColour (juce::Colour (0xff274a75).withAlpha (0.85f));
            g.fillRoundedRectangle (led, 2.0f);
        }
    }
}

//==============================================================================
void TlmLed::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    if (state)
    {
        g.setColour (onColour.withAlpha (0.35f));
        g.fillEllipse (b);
        g.setColour (onColour);
        g.fillEllipse (b.reduced (b.getWidth() * 0.24f));
        g.setColour (juce::Colours::white.withAlpha (0.65f));
        g.fillEllipse (b.reduced (b.getWidth() * 0.38f, b.getHeight() * 0.38f)
                        .translated (-b.getWidth() * 0.08f, -b.getHeight() * 0.08f));
    }
    else
    {
        g.setColour (juce::Colour (0xff8f8a7d));
        g.fillEllipse (b.reduced (b.getWidth() * 0.24f));
    }
}

//==============================================================================
TlmEditor::TlmEditor (DexedAudioProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      lightGuide (p.keyboardState, 36, 96),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      slimKeyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    homeImg = juce::ImageCache::getFromMemory (BinaryData::home_jpg, BinaryData::home_jpgSize);
    fxImg   = juce::ImageCache::getFromMemory (BinaryData::fx_jpg,   BinaryData::fx_jpgSize);

    auto& fx = proc.tlmFx;

    // ---- Layer A knobs -----------------------------------------------------
    makeKnob (brightKnob, -12.0, 12.0, 0.0);
    brightKnob.onValueChange = [this] { proc.tlmFx.brightDb = (float) brightKnob.getValue(); };
    makeKnob (toneKnob, 0.0, 1.0, 1.0);
    makeKnob (attackKnob, 0.0, 1.0, 0.5);
    makeKnob (releaseKnob, 0.0, 1.0, 0.5);
    auto envChanged = [this]
    {
        proc.setTlmEnvelopeMacros ((float) attackKnob.getValue(), (float) releaseKnob.getValue());
    };
    attackKnob.onValueChange = envChanged;
    releaseKnob.onValueChange = envChanged;
    toneAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.parameters, "cutoff", toneKnob);

    // ---- Layer B knobs + toggle (layout exactly as the approved UI) -------
    makeKnob (blendKnob, 0.0, 1.0, proc.tlmPad.blend.load());
    blendKnob.onValueChange = [this] { proc.tlmPad.blend = (float) blendKnob.getValue(); };
    makeKnob (warmthKnob, 0.0, 1.0, proc.tlmPad.warmth.load());
    warmthKnob.onValueChange = [this] { proc.tlmPad.warmth = (float) warmthKnob.getValue(); };
    makeKnob (cutoffKnob, 0.0, 1.0, proc.tlmPad.cutoffNorm.load());
    cutoffKnob.onValueChange = [this] { proc.tlmPad.cutoffNorm = (float) cutoffKnob.getValue(); };
    // (The pad's resonance stays at its designed default — the approved UI
    // gives Layer B three knobs plus the on/off toggle.)
    layerToggle.setToggleState (proc.tlmPad.enabled.load(), juce::dontSendNotification);
    layerToggle.onClick = [this] { proc.tlmPad.enabled = layerToggle.getToggleState(); };
    addChildComponent (layerToggle);

    // ---- keyboards -----------------------------------------------------------
    for (auto* kb : { &keyboard, &slimKeyboard })
    {
        kb->setAvailableRange (36, 96);
        kb->setVelocity (1.0f, true); // velocity follows click height on the key
        kb->setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff8f3e6));
        kb->setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff17181c));
        kb->setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0x668fc7ff));
        kb->setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x228fc7ff));
        kb->setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xffb9b2a2));
        kb->setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colour (0x55000000));
        kb->setScrollButtonsVisible (false);
    }
    addAndMakeVisible (lightGuide);
    addAndMakeVisible (keyboard);
    addChildComponent (slimKeyboard);

    // ---- Home bottom strip: quick FX knobs; click a module -> FX page -------
    makeHit (stripHitChorus); makeHit (stripHitTrem); makeHit (stripHitVerb);
    stripHitChorus.onClick = [this] { setPage (true); };
    stripHitTrem.onClick   = [this] { setPage (true); };
    stripHitVerb.onClick   = [this] { setPage (true); };

    makeKnob (stripChorusKnob, 0.0, 1.0, fx.chorusMix.load());
    stripChorusKnob.onValueChange = [this] { proc.tlmFx.chorusMix = (float) stripChorusKnob.getValue(); };
    makeKnob (stripTremKnob, 0.1, 12.0, fx.tremRate.load());
    stripTremKnob.onValueChange = [this] { proc.tlmFx.tremRate = (float) stripTremKnob.getValue(); };
    makeKnob (stripVerbKnob, 0.3, 10.0, fx.verbDecay.load());
    stripVerbKnob.onValueChange = [this] { proc.tlmFx.verbDecay = (float) stripVerbKnob.getValue(); };
    addAndMakeVisible (stripChorusLed);
    addAndMakeVisible (stripTremLed);
    addAndMakeVisible (stripVerbLed);

    // ---- FX page modules -------------------------------------------------------
    auto setupModule = [this] (FxModuleUi& m, bool on)
    {
        m.on.setToggleState (on, juce::dontSendNotification);
        addChildComponent (m.on);
        addChildComponent (m.k1);
        addChildComponent (m.k2);
        addChildComponent (m.k3);
    };

    makeKnob (chorusUi.k1, 0.05, 8.0, fx.chorusRate.load());
    makeKnob (chorusUi.k2, 0.0, 1.0, fx.chorusDepth.load());
    makeKnob (chorusUi.k3, 0.0, 1.0, fx.chorusMix.load());
    setupModule (chorusUi, fx.chorusOn.load());
    chorusUi.on.onClick = [this] { proc.tlmFx.chorusOn = chorusUi.on.getToggleState(); };
    chorusUi.k1.onValueChange = [this] { proc.tlmFx.chorusRate = (float) chorusUi.k1.getValue(); };
    chorusUi.k2.onValueChange = [this] { proc.tlmFx.chorusDepth = (float) chorusUi.k2.getValue(); };
    chorusUi.k3.onValueChange = [this] { proc.tlmFx.chorusMix = (float) chorusUi.k3.getValue(); syncFxSliders(); };

    makeKnob (tremUi.k1, 0.1, 12.0, fx.tremRate.load());
    makeKnob (tremUi.k2, 0.0, 1.0, fx.tremDepth.load());
    makeKnob (tremUi.k3, 0.0, 1.0, fx.tremShape.load());
    setupModule (tremUi, fx.tremOn.load());
    tremUi.on.onClick = [this] { proc.tlmFx.tremOn = tremUi.on.getToggleState(); };
    tremUi.k1.onValueChange = [this] { proc.tlmFx.tremRate = (float) tremUi.k1.getValue(); syncFxSliders(); };
    tremUi.k2.onValueChange = [this] { proc.tlmFx.tremDepth = (float) tremUi.k2.getValue(); };
    tremUi.k3.onValueChange = [this] { proc.tlmFx.tremShape = (float) tremUi.k3.getValue(); };

    makeKnob (delayUi.k1, 30.0, 1200.0, fx.delayMs.load());
    makeKnob (delayUi.k2, 0.0, 0.85, fx.delayFb.load());
    makeKnob (delayUi.k3, 0.0, 1.0, fx.delayMix.load());
    setupModule (delayUi, fx.delayOn.load());
    delayUi.on.onClick = [this] { proc.tlmFx.delayOn = delayUi.on.getToggleState(); };
    delayUi.k1.onValueChange = [this] { proc.tlmFx.delayMs = (float) delayUi.k1.getValue(); };
    delayUi.k2.onValueChange = [this] { proc.tlmFx.delayFb = (float) delayUi.k2.getValue(); };
    delayUi.k3.onValueChange = [this] { proc.tlmFx.delayMix = (float) delayUi.k3.getValue(); };

    makeKnob (verbUi.k1, 0.3, 10.0, fx.verbDecay.load());
    makeKnob (verbUi.k2, 0.0, 1.0, fx.verbTone.load());
    makeKnob (verbUi.k3, 0.0, 1.0, fx.verbMix.load());
    setupModule (verbUi, fx.verbOn.load());
    verbUi.on.onClick = [this] { proc.tlmFx.verbOn = verbUi.on.getToggleState(); };
    verbUi.k1.onValueChange = [this] { proc.tlmFx.verbDecay = (float) verbUi.k1.getValue(); syncFxSliders(); };
    verbUi.k2.onValueChange = [this] { proc.tlmFx.verbTone = (float) verbUi.k2.getValue(); };
    verbUi.k3.onValueChange = [this] { proc.tlmFx.verbMix = (float) verbUi.k3.getValue(); };

    // ---- top-bar labels (never intercept clicks) ------------------------------
    presetLabel.setColour (juce::Label::textColourId, kCharcoal);
    presetLabel.setJustificationType (juce::Justification::centred);
    presetLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (presetLabel);

    chordCaption.setText ("CHORD", juce::dontSendNotification);
    chordCaption.setColour (juce::Label::textColourId, kCharcoal.withAlpha (0.6f));
    chordCaption.setJustificationType (juce::Justification::centred);
    chordName.setColour (juce::Label::textColourId, kCharcoal);
    chordName.setJustificationType (juce::Justification::centred);
    chordNotes.setColour (juce::Label::textColourId, kCharcoal.withAlpha (0.65f));
    chordNotes.setJustificationType (juce::Justification::centred);
    for (auto* l : { &chordCaption, &chordName, &chordNotes })
    {
        l->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (l);
    }

    // ---- top-bar hit areas (added last: always on top, nothing covers them) ---
    makeHit (hitHome); makeHit (hitFx);
    hitHome.onClick = [this] { setPage (false); };
    hitFx.onClick   = [this] { setPage (true); };
    makeHit (hitPrev); makeHit (hitNext); makeHit (hitPreset); makeHit (hitSettings);
    hitPrev.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n);
    };
    hitNext.onClick = [this]
    {
        proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms());
    };
    hitPreset.onClick = [this] { showPresetMenu(); };
    hitSettings.onClick = [this] { showAbout(); };
    for (auto* b : { &hitPrev, &hitNext, &hitPreset, &hitSettings })
        b->setVisible (true); // shared top-bar hits: always visible (makeHit adds hidden)

    setPage (false);
    startTimerHz (12);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (1.6);
    getConstrainer()->setSizeLimits (870, 544, 1740, 1088);
    setSize (1160, 725);
}

TlmEditor::~TlmEditor()
{
    setLookAndFeel (nullptr);
}

//==============================================================================
juce::Rectangle<int> TlmEditor::fr (float x, float y, float w, float h) const
{
    return { (int) std::lround (x * (float) getWidth()),  (int) std::lround (y * (float) getHeight()),
             (int) std::lround (w * (float) getWidth()),  (int) std::lround (h * (float) getHeight()) };
}

void TlmEditor::placeKnob (juce::Slider& slider, float cx, float cy, float dFrac)
{
    const int d = (int) std::lround (dFrac * (float) getWidth());
    slider.setBounds ((int) std::lround (cx * (float) getWidth()) - d / 2,
                      (int) std::lround (cy * (float) getHeight()) - d / 2, d, d);
}

void TlmEditor::placeLed (TlmLed& led, float cx, float cy)
{
    const int d = juce::jmax (8, (int) std::lround (0.013f * (float) getWidth()));
    led.setBounds ((int) std::lround (cx * (float) getWidth()) - d / 2,
                   (int) std::lround (cy * (float) getHeight()) - d / 2, d, d);
}

juce::Slider& TlmEditor::makeKnob (juce::Slider& slider, double min, double max, double value)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange (min, max, 0.001);
    slider.setValue (value, juce::dontSendNotification);
    addChildComponent (slider);
    return slider;
}

void TlmEditor::makeHit (juce::TextButton& button)
{
    button.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    button.setColour (juce::TextButton::buttonOnColourId, juce::Colours::transparentBlack);
    button.setColour (juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
    button.setColour (juce::TextButton::textColourOnId, juce::Colours::transparentBlack);
    button.setWantsKeyboardFocus (false);
    addChildComponent (button);
}

//==============================================================================
void TlmEditor::syncFxSliders()
{
    auto& fx = proc.tlmFx;
    auto set = [] (juce::Slider& s, float v) { s.setValue ((double) v, juce::dontSendNotification); };
    set (chorusUi.k1, fx.chorusRate.load());  set (chorusUi.k2, fx.chorusDepth.load());
    set (chorusUi.k3, fx.chorusMix.load());
    set (tremUi.k1, fx.tremRate.load());      set (tremUi.k2, fx.tremDepth.load());
    set (tremUi.k3, fx.tremShape.load());
    set (delayUi.k1, fx.delayMs.load());      set (delayUi.k2, fx.delayFb.load());
    set (delayUi.k3, fx.delayMix.load());
    set (verbUi.k1, fx.verbDecay.load());     set (verbUi.k2, fx.verbTone.load());
    set (verbUi.k3, fx.verbMix.load());
    set (stripChorusKnob, fx.chorusMix.load());
    set (stripTremKnob, fx.tremRate.load());
    set (stripVerbKnob, fx.verbDecay.load());
}

void TlmEditor::setPage (bool fxPage)
{
    onFxPage = fxPage;

    juce::Component* homeComps[] = {
        &brightKnob, &toneKnob, &attackKnob, &releaseKnob,
        &blendKnob, &warmthKnob, &cutoffKnob, &layerToggle,
        &lightGuide, &keyboard,
        &stripHitChorus, &stripHitTrem, &stripHitVerb,
        &stripChorusKnob, &stripTremKnob, &stripVerbKnob,
        &stripChorusLed, &stripTremLed, &stripVerbLed,
        &chordCaption, &chordName, &chordNotes
    };
    for (auto* c : homeComps) c->setVisible (! fxPage);

    juce::Component* fxComps[] = {
        &chorusUi.on, &chorusUi.k1, &chorusUi.k2, &chorusUi.k3,
        &tremUi.on, &tremUi.k1, &tremUi.k2, &tremUi.k3,
        &delayUi.on, &delayUi.k1, &delayUi.k2, &delayUi.k3,
        &verbUi.on, &verbUi.k1, &verbUi.k2, &verbUi.k3,
        &slimKeyboard, &hitHome, &hitFx
    };
    for (auto* c : fxComps) c->setVisible (fxPage);

    syncFxSliders();
    resized();
    repaint();
}

void TlmEditor::timerCallback()
{
    // preset name follows host / menu changes
    if (proc.programChanged.get() || lastPresetName.isEmpty())
    {
        proc.programChanged.set (false);
        lastPresetName = proc.getProgramName (proc.getCurrentProgram());
        presetLabel.setText (lastPresetName, juce::dontSendNotification);
    }

    // bottom-strip LEDs mirror the FX on/off states
    stripChorusLed.setState (proc.tlmFx.chorusOn.load());
    stripTremLed.setState (proc.tlmFx.tremOn.load());
    stripVerbLed.setState (proc.tlmFx.verbOn.load());

    // chord indicator from held notes (any channel)
    std::set<int> held;
    for (int ch = 1; ch <= 16; ++ch)
        for (int n = 0; n < 128; ++n)
            if (proc.keyboardState.isNoteOn (ch, n))
                held.insert (n);

    const auto res = TlmChord::detect (held);
    const auto text = res.chord + "|" + res.notes;
    if (text != lastChordText)
    {
        lastChordText = text;
        chordName.setText (res.chord, juce::dontSendNotification);
        chordNotes.setText (res.notes, juce::dontSendNotification);
    }
}

void TlmEditor::showPresetMenu()
{
    juce::PopupMenu menu;
    struct Cat { const char* name; int from, to; };
    const Cat cats[] = { { "Keys", 0, 11 }, { "Pads", 12, 19 }, { "Strings", 20, 23 }, { "Leads", 24, 31 } };
    const int current = proc.getCurrentProgram();

    for (const auto& cat : cats)
    {
        juce::PopupMenu sub;
        for (int i = cat.from; i <= cat.to && i < proc.programNames.size(); ++i)
            sub.addItem (i + 1, proc.programNames[i], true, i == current);
        menu.addSubMenu (cat.name, sub);
    }
    menu.addSeparator();
    menu.addItem (1000, "Load DX7 cartridge (.syx)...");

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (hitPreset),
        [this] (int result)
        {
            if (result == 1000) loadSysexCartridge();
            else if (result > 0) proc.setCurrentProgram (result - 1);
        });
}

void TlmEditor::loadSysexCartridge()
{
    auto chooser = std::make_shared<juce::FileChooser> (
        "Load a DX7/Dexed cartridge (.syx)", juce::File(), "*.syx");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [this, chooser] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file.existsAsFile())
            {
                Cartridge cart;
                if (cart.load (file) != -1)
                {
                    proc.loadCartridge (cart);
                    proc.setCurrentProgram (0);
                    lastPresetName.clear();
                }
            }
        });
}

void TlmEditor::showAbout()
{
    juce::AlertWindow::showMessageBoxAsync (
        juce::MessageBoxIconType::InfoIcon,
        "TLM Signature Keys",
        "TLM Signature Keys v0.2\n"
        "A free R&B keys plugin by TLM (Thawng Ling Music), made in Myanmar.\n\n"
        "FM engine: Dexed by Pascal Gauthier / Digital Suburban (GPL-3.0),\n"
        "incorporating the msfa FM engine (Apache-2.0, (c) 2012 Google Inc. / msfa authors).\n"
        "This plugin is free software under the GNU GPL v3; its full source code\n"
        "is published with it. JUCE framework (GPL / commercial dual licence).\n\n"
        "Factory sounds and UI are original TLM work. Not for sale - free for\n"
        "musicians everywhere.",
        "OK");
}

//==============================================================================
void TlmEditor::paint (juce::Graphics& g)
{
    const auto& img = onFxPage ? fxImg : homeImg;
    if (img.isValid())
        g.drawImage (img, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    else
        g.fillAll (juce::Colour (0xffe9e5da));

    // Live plates over the baked preset pill (both pages) and chord pill
    // (home). Same cream + gold language as the artwork, so the plate reads
    // as the pill itself while its text stays live.
    auto plate = [&g, this] (juce::Rectangle<int> r)
    {
        const auto rf = r.toFloat();
        juce::ColourGradient grad (juce::Colour (0xfffdfaf1), rf.getX(), rf.getY(),
                                   juce::Colour (0xffefe7d6), rf.getX(), rf.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (rf, rf.getHeight() * 0.20f);
        g.setColour (kGoldSoft.withAlpha (0.75f));
        g.drawRoundedRectangle (rf, rf.getHeight() * 0.20f, 1.0f);
    };
    plate (fr (0.382f, 0.047f, 0.196f, 0.086f));
    if (! onFxPage)
        plate (fr (0.744f, 0.042f, 0.120f, 0.096f));
}

void TlmEditor::resized()
{
    const float hF = (float) getHeight();

    // ---- shared top bar ------------------------------------------------------
    hitPrev.setBounds (fr (0.338f, 0.042f, 0.048f, 0.094f));
    hitNext.setBounds (fr (0.574f, 0.042f, 0.048f, 0.094f));
    hitPreset.setBounds (fr (0.382f, 0.047f, 0.196f, 0.086f));
    hitSettings.setBounds (fr (0.890f, 0.036f, 0.080f, 0.050f));
    presetLabel.setBounds (fr (0.382f, 0.047f, 0.196f, 0.086f));
    presetLabel.setFont (juce::Font (juce::FontOptions (hF * 0.027f, juce::Font::bold)));

    chordCaption.setBounds (fr (0.748f, 0.050f, 0.112f, 0.016f));
    chordCaption.setFont (juce::Font (juce::FontOptions (hF * 0.0125f, juce::Font::bold)));
    chordName.setBounds (fr (0.748f, 0.066f, 0.112f, 0.038f));
    chordName.setFont (juce::Font (juce::FontOptions (hF * 0.030f, juce::Font::bold)));
    chordNotes.setBounds (fr (0.748f, 0.104f, 0.112f, 0.020f));
    chordNotes.setFont (juce::Font (juce::FontOptions (hF * 0.0145f)));

    hitHome.setBounds (fr (0.034f, 0.144f, 0.075f, 0.040f));
    hitFx.setBounds (fr (0.108f, 0.144f, 0.050f, 0.040f));

    // ---- home ------------------------------------------------------------------
    placeKnob (brightKnob, 0.082f, 0.332f, 0.046f);
    placeKnob (toneKnob, 0.140f, 0.332f, 0.046f);
    placeKnob (attackKnob, 0.082f, 0.472f, 0.046f);
    placeKnob (releaseKnob, 0.140f, 0.472f, 0.046f);

    placeKnob (blendKnob, 0.848f, 0.332f, 0.046f);
    placeKnob (warmthKnob, 0.907f, 0.332f, 0.046f);
    placeKnob (cutoffKnob, 0.848f, 0.472f, 0.046f);
    layerToggle.setBounds (fr (0.880f, 0.436f, 0.055f, 0.058f));

    lightGuide.setBounds (fr (0.2214f, 0.434f, 0.5651f, 0.028f));
    keyboard.setBounds (fr (0.220f, 0.458f, 0.568f, 0.256f));
    keyboard.setKeyWidth ((float) keyboard.getWidth() / 36.0f);

    stripHitChorus.setBounds (fr (0.030f, 0.788f, 0.300f, 0.184f));
    stripHitTrem.setBounds (fr (0.337f, 0.788f, 0.293f, 0.184f));
    stripHitVerb.setBounds (fr (0.637f, 0.788f, 0.313f, 0.184f));
    placeKnob (stripChorusKnob, 0.160f, 0.880f, 0.044f);
    placeKnob (stripTremKnob, 0.463f, 0.880f, 0.044f);
    placeKnob (stripVerbKnob, 0.763f, 0.880f, 0.044f);
    placeLed (stripChorusLed, 0.199f, 0.872f);
    placeLed (stripTremLed, 0.502f, 0.872f);
    placeLed (stripVerbLed, 0.802f, 0.872f);

    // ---- FX page -----------------------------------------------------------------
    const float centres[4] = { 0.148f, 0.383f, 0.617f, 0.852f };
    FxModuleUi* mods[4] = { &chorusUi, &tremUi, &delayUi, &verbUi };
    for (int i = 0; i < 4; ++i)
    {
        auto& m = *mods[i];
        const float cx = centres[i];
        m.on.setBounds (fr (cx + 0.068f - 0.027f, 0.312f - 0.023f, 0.054f, 0.046f));
        placeKnob (m.k1, cx, 0.360f, 0.062f);
        placeKnob (m.k2, cx, 0.548f, 0.062f);
        placeKnob (m.k3, cx, 0.736f, 0.062f);
    }
    slimKeyboard.setBounds (fr (0.037f, 0.888f, 0.925f, 0.064f));
    slimKeyboard.setKeyWidth ((float) slimKeyboard.getWidth() / 36.0f);
}

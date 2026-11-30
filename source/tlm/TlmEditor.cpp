/*
  TLM Signature Keys — editor implementation. See TlmEditor.h.
*/

#include "TlmEditor.h"
#include "../core/Cartridge.h"
#include <set>

namespace
{
    const juce::Colour kGold      (0xffb8912c);
    const juce::Colour kGoldSoft  (0xffc9a227);
    const juce::Colour kCharcoal  (0xff2b2b2b);
    const juce::Colour kPanelEdge (0xffc8c2b4);

    juce::Font labelFont (float h = 11.0f)
    {
        return juce::Font (juce::FontOptions (h, juce::Font::bold));
    }
}

//==============================================================================
TlmLookAndFeel::TlmLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, kGoldSoft);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xffe9e6df));
    setColour (juce::TextButton::textColourOffId, kCharcoal);
    setColour (juce::ToggleButton::textColourId, kCharcoal);
}

void TlmLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                       juce::Slider&)
{
    const float diameter = (float) juce::jmin (width, height);
    const auto cx = x + width * 0.5f, cy = y + height * 0.5f;
    const float radius = diameter * 0.5f - 2.0f;
    const auto bounds = juce::Rectangle<float> (cx - radius, cy - radius, radius * 2, radius * 2);

    // tick arc
    g.setColour (kCharcoal.withAlpha (0.45f));
    for (int i = 0; i <= 10; ++i)
    {
        const float a = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * (i / 10.0f);
        const float r1 = radius + 1.0f, r2 = radius + (i % 5 == 0 ? 5.0f : 3.0f);
        g.drawLine (cx + std::sin (a) * -r1 * -1.0f, cy - std::cos (a) * r1,
                    cx + std::sin (a) * -r2 * -1.0f, cy - std::cos (a) * r2, 1.0f);
    }

    // brushed silver cap
    juce::ColourGradient grad (juce::Colour (0xfff6f4ef), cx, bounds.getY(),
                               juce::Colour (0xffc9c5bc), cx, bounds.getBottom(), false);
    g.setGradientFill (grad);
    g.fillEllipse (bounds);
    g.setColour (juce::Colour (0xff9a958a));
    g.drawEllipse (bounds, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawEllipse (bounds.reduced (2.5f), 1.0f);

    // gold pointer
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    juce::Path p;
    const float pointerLen = radius * 0.82f;
    p.addRectangle (-1.4f, -pointerLen, 2.8f, pointerLen * 0.62f);
    p.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (kGold);
    g.fillPath (p);
}

void TlmLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                                       bool highlighted, bool down)
{
    auto bounds = b.getLocalBounds().toFloat();
    const float boxSize = juce::jmin (16.0f, bounds.getHeight());
    const auto box = juce::Rectangle<float> (bounds.getX(), bounds.getCentreY() - boxSize * 0.5f, boxSize, boxSize);

    g.setColour (juce::Colour (0xfff4f1ea));
    g.fillRoundedRectangle (box, 3.0f);
    g.setColour (highlighted ? kGold : juce::Colour (0xff8f897d));
    g.drawRoundedRectangle (box, 3.0f, 1.2f);

    if (b.getToggleState())
    {
        g.setColour (juce::Colour (0xff37c978)); // green LED feel, matches approved toggle
        g.fillEllipse (box.reduced (4.0f));
    }

    g.setColour (kCharcoal);
    g.setFont (labelFont (11.0f));
    g.drawFittedText (b.getButtonText(),
                      juce::Rectangle<int> ((int) (box.getRight() + 6), (int) bounds.getY(),
                                            (int) (bounds.getRight() - box.getRight() - 6), (int) bounds.getHeight()),
                      juce::Justification::centredLeft, 1);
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

    // recessed dark channel, embedded in the bar (not stuck on top)
    juce::ColourGradient chan (juce::Colour (0xff14161c), bounds.getX(), bounds.getY(),
                               juce::Colour (0xff232833), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (chan);
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawLine (bounds.getX() + 3, bounds.getY() + 1.5f, bounds.getRight() - 3, bounds.getY() + 1.5f, 1.0f);

    // count white keys in range for positioning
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
            centreX = bounds.getX() + whiteW * (float) whiteIndex; // boundary before next white
        else
        {
            centreX = bounds.getX() + whiteW * ((float) whiteIndex + 0.5f);
            ++whiteIndex;
        }

        const bool on = keyboardState.isNoteOn (1, n) || keyboardState.isNoteOn (2, n)
                     || keyboardState.isNoteOn (3, n) || keyboardState.isNoteOn (4, n)
                     || keyboardState.isNoteOn (5, n) || keyboardState.isNoteOn (6, n)
                     || keyboardState.isNoteOn (7, n) || keyboardState.isNoteOn (8, n)
                     || keyboardState.isNoteOn (9, n) || keyboardState.isNoteOn (10, n)
                     || keyboardState.isNoteOn (11, n) || keyboardState.isNoteOn (12, n)
                     || keyboardState.isNoteOn (13, n) || keyboardState.isNoteOn (14, n)
                     || keyboardState.isNoteOn (15, n) || keyboardState.isNoteOn (16, n);

        const float ledW = juce::jmax (3.0f, whiteW * 0.42f);
        const auto led = juce::Rectangle<float> (centreX - ledW * 0.5f, bounds.getCentreY() - 2.0f, ledW, 4.0f);

        if (on)
        {
            // soft pulsing blue glow
            g.setColour (juce::Colour (0xff2f7bff).withAlpha (0.35f * pulse));
            g.fillEllipse (led.expanded (4.0f, 3.0f));
            g.setColour (juce::Colour (0xff5ea0ff).withAlpha (pulse));
            g.fillRoundedRectangle (led, 2.0f);
            g.setColour (juce::Colour (0xffcfe4ff).withAlpha (pulse));
            g.fillRoundedRectangle (led.reduced (ledW * 0.22f, 1.2f), 1.5f);
        }
        else
        {
            g.setColour (juce::Colour (0xff1d3a66).withAlpha (0.85f));
            g.fillRoundedRectangle (led, 2.0f);
        }
    }
}

//==============================================================================
void TlmVelocityCurve::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (juce::Colour (0xfffbf7ee));
    g.fillRoundedRectangle (bounds, 4.0f);
    g.setColour (kPanelEdge);
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    g.setColour (kCharcoal.withAlpha (0.15f));
    for (int i = 1; i < 4; ++i)
    {
        const float fx = bounds.getX() + bounds.getWidth() * i / 4.0f;
        const float fy = bounds.getY() + bounds.getHeight() * i / 4.0f;
        g.drawLine (fx, bounds.getY(), fx, bounds.getBottom());
        g.drawLine (bounds.getX(), fy, bounds.getRight(), fy);
    }

    juce::Path curve;
    const int steps = 40;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = i / (float) steps;
        const float v = std::pow (t, 1.6f);
        const float px = bounds.getX() + t * bounds.getWidth();
        const float py = bounds.getBottom() - v * bounds.getHeight();
        if (i == 0) curve.startNewSubPath (px, py); else curve.lineTo (px, py);
    }
    g.setColour (juce::Colour (0xffe08a2e));
    g.strokePath (curve, juce::PathStrokeType (2.0f));
}

//==============================================================================
TlmEditor::TlmEditor (DexedAudioProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      lightGuide (p.keyboardState, 36, 96),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      slimKeyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    // ---- top bar controls ----------------------------------------------------
    for (auto* b : { &prevBtn, &nextBtn, &homeTab, &fxTab, &settingsBtn })
        addAndMakeVisible (b);

    presetBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xfff7f3ea));
    addAndMakeVisible (presetBtn);
    presetBtn.onClick = [this] { showPresetMenu(); };
    prevBtn.onClick = [this]
    {
        const int n = proc.getNumPrograms();
        proc.setCurrentProgram ((proc.getCurrentProgram() + n - 1) % n);
    };
    nextBtn.onClick = [this]
    {
        proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % proc.getNumPrograms());
    };
    homeTab.onClick = [this] { setPage (false); };
    fxTab.onClick   = [this] { setPage (true); };
    settingsBtn.onClick = [this] { showAbout(); };

    chordCaption.setText ("CHORD", juce::dontSendNotification);
    chordCaption.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
    chordCaption.setColour (juce::Label::textColourId, kCharcoal.withAlpha (0.6f));
    chordCaption.setJustificationType (juce::Justification::centred);
    chordName.setFont (juce::Font (juce::FontOptions (19.0f, juce::Font::bold)));
    chordName.setColour (juce::Label::textColourId, kCharcoal);
    chordName.setJustificationType (juce::Justification::centred);
    chordNotes.setFont (juce::Font (juce::FontOptions (10.0f)));
    chordNotes.setColour (juce::Label::textColourId, kCharcoal.withAlpha (0.65f));
    chordNotes.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (chordCaption);
    addAndMakeVisible (chordName);
    addAndMakeVisible (chordNotes);

    // ---- Layer A knobs ---------------------------------------------------------
    makeKnob (brightKnob, brightLbl, "BRIGHTNESS", -12.0, 12.0, 0.0);
    brightKnob.onValueChange = [this] { proc.tlmFx.brightDb = (float) brightKnob.getValue(); };
    makeKnob (toneKnob, toneLbl, "TONE", 0.0, 1.0, 1.0);
    makeKnob (attackKnob, attackLbl, "ATTACK", 0.0, 1.0, 0.5);
    makeKnob (releaseKnob, releaseLbl, "RELEASE", 0.0, 1.0, 0.5);
    auto envChanged = [this]
    {
        proc.setTlmEnvelopeMacros ((float) attackKnob.getValue(), (float) releaseKnob.getValue());
    };
    attackKnob.onValueChange = envChanged;
    releaseKnob.onValueChange = envChanged;
    toneAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        proc.parameters, "cutoff", toneKnob);
    addAndMakeVisible (velocityCurve);

    // ---- Layer B knobs ---------------------------------------------------------
    makeKnob (blendKnob, blendLbl, "BLEND", 0.0, 1.0, proc.tlmPad.blend.load());
    blendKnob.onValueChange = [this] { proc.tlmPad.blend = (float) blendKnob.getValue(); };
    makeKnob (warmthKnob, warmthLbl, "WARMTH", 0.0, 1.0, proc.tlmPad.warmth.load());
    warmthKnob.onValueChange = [this] { proc.tlmPad.warmth = (float) warmthKnob.getValue(); };
    makeKnob (cutoffKnob, cutoffLbl, "CUTOFF", 0.0, 1.0, proc.tlmPad.cutoffNorm.load());
    cutoffKnob.onValueChange = [this] { proc.tlmPad.cutoffNorm = (float) cutoffKnob.getValue(); };
    makeKnob (resoKnob, resoLbl, "RESONANCE", 0.0, 1.0, proc.tlmPad.resoNorm.load());
    resoKnob.onValueChange = [this] { proc.tlmPad.resoNorm = (float) resoKnob.getValue(); };

    layerToggle.setButtonText ("LAYER ON/OFF");
    layerToggle.setToggleState (proc.tlmPad.enabled.load(), juce::dontSendNotification);
    layerToggle.onClick = [this] { proc.tlmPad.enabled = layerToggle.getToggleState(); };
    addAndMakeVisible (layerToggle);

    fxEntryBtn.setButtonText (juce::String::fromUTF8 ("FX  \xc2\xb7  CHORUS / TREMOLO / DELAY / REVERB   >"));
    fxEntryBtn.onClick = [this] { setPage (true); };
    addAndMakeVisible (fxEntryBtn);

    // ---- keyboards --------------------------------------------------------------
    for (auto* kb : { &keyboard, &slimKeyboard })
    {
        kb->setAvailableRange (36, 96);
        kb->setVelocity (1.0f, true); // velocity follows click height on the key
        kb->setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff8f3e6));
        kb->setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff17181c));
        kb->setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0xd9ff9d2e));
        kb->setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x22ff9d2e));
        kb->setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xffb9b2a2));
        kb->setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colour (0x55000000));
        kb->setScrollButtonsVisible (false);
    }
    addAndMakeVisible (lightGuide);
    addAndMakeVisible (keyboard);
    addChildComponent (slimKeyboard);

    // ---- FX page modules ----------------------------------------------------------
    auto setupModule = [this] (FxModuleUi& m, const juce::String& title, juce::Colour panel,
                               const juce::String& t1, double min1, double max1, double v1,
                               const juce::String& t2, double min2, double max2, double v2,
                               const juce::String& t3, double min3, double max3, double v3,
                               bool on)
    {
        m.panel = panel;
        m.title.setText (title, juce::dontSendNotification);
        m.title.setFont (juce::Font (juce::FontOptions (14.0f, juce::Font::bold)));
        m.title.setColour (juce::Label::textColourId, kCharcoal);
        m.title.setJustificationType (juce::Justification::centred);
        m.on.setButtonText ("ON/OFF");
        m.on.setToggleState (on, juce::dontSendNotification);
        makeKnob (m.k1, m.l1, t1, min1, max1, v1);
        makeKnob (m.k2, m.l2, t2, min2, max2, v2);
        makeKnob (m.k3, m.l3, t3, min3, max3, v3);
        for (auto* c : { (juce::Component*) &m.title, (juce::Component*) &m.on,
                         (juce::Component*) &m.k1, (juce::Component*) &m.k2, (juce::Component*) &m.k3,
                         (juce::Component*) &m.l1, (juce::Component*) &m.l2, (juce::Component*) &m.l3 })
            addChildComponent (c);
    };

    auto& fx = proc.tlmFx;
    setupModule (chorusUi, "CHORUS", juce::Colour (0xffd9cfee), "RATE", 0.05, 8.0, fx.chorusRate.load(),
                 "DEPTH", 0.0, 1.0, fx.chorusDepth.load(), "MIX", 0.0, 1.0, fx.chorusMix.load(), fx.chorusOn.load());
    chorusUi.on.onClick = [this] { proc.tlmFx.chorusOn = chorusUi.on.getToggleState(); };
    chorusUi.k1.onValueChange = [this] { proc.tlmFx.chorusRate = (float) chorusUi.k1.getValue(); };
    chorusUi.k2.onValueChange = [this] { proc.tlmFx.chorusDepth = (float) chorusUi.k2.getValue(); };
    chorusUi.k3.onValueChange = [this] { proc.tlmFx.chorusMix = (float) chorusUi.k3.getValue(); };

    setupModule (tremUi, "TREMOLO", juce::Colour (0xfff2dcae), "RATE", 0.1, 12.0, fx.tremRate.load(),
                 "DEPTH", 0.0, 1.0, fx.tremDepth.load(), "SHAPE", 0.0, 1.0, fx.tremShape.load(), fx.tremOn.load());
    tremUi.on.onClick = [this] { proc.tlmFx.tremOn = tremUi.on.getToggleState(); };
    tremUi.k1.onValueChange = [this] { proc.tlmFx.tremRate = (float) tremUi.k1.getValue(); };
    tremUi.k2.onValueChange = [this] { proc.tlmFx.tremDepth = (float) tremUi.k2.getValue(); };
    tremUi.k3.onValueChange = [this] { proc.tlmFx.tremShape = (float) tremUi.k3.getValue(); };

    setupModule (delayUi, "DELAY", juce::Colour (0xffbcdcd2), "TIME", 30.0, 1200.0, fx.delayMs.load(),
                 "FEEDBACK", 0.0, 0.85, fx.delayFb.load(), "MIX", 0.0, 1.0, fx.delayMix.load(), fx.delayOn.load());
    delayUi.on.onClick = [this] { proc.tlmFx.delayOn = delayUi.on.getToggleState(); };
    delayUi.k1.onValueChange = [this] { proc.tlmFx.delayMs = (float) delayUi.k1.getValue(); };
    delayUi.k2.onValueChange = [this] { proc.tlmFx.delayFb = (float) delayUi.k2.getValue(); };
    delayUi.k3.onValueChange = [this] { proc.tlmFx.delayMix = (float) delayUi.k3.getValue(); };

    setupModule (verbUi, "REVERB", juce::Colour (0xffbfd6ee), "DECAY", 0.3, 10.0, fx.verbDecay.load(),
                 "TONE", 0.0, 1.0, fx.verbTone.load(), "MIX", 0.0, 1.0, fx.verbMix.load(), fx.verbOn.load());
    verbUi.on.onClick = [this] { proc.tlmFx.verbOn = verbUi.on.getToggleState(); };
    verbUi.k1.onValueChange = [this] { proc.tlmFx.verbDecay = (float) verbUi.k1.getValue(); };
    verbUi.k2.onValueChange = [this] { proc.tlmFx.verbTone = (float) verbUi.k2.getValue(); };
    verbUi.k3.onValueChange = [this] { proc.tlmFx.verbMix = (float) verbUi.k3.getValue(); };

    setPage (false);
    startTimerHz (12);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (1160.0 / 700.0);
    getConstrainer()->setSizeLimits (812, 490, 1624, 980);
    setSize (1160, 700);
}

TlmEditor::~TlmEditor()
{
    setLookAndFeel (nullptr);
}

juce::Slider& TlmEditor::makeKnob (juce::Slider& slider, juce::Label& label, const juce::String& text,
                                   double min, double max, double value)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRange (min, max, 0.001);
    slider.setValue (value, juce::dontSendNotification);
    addChildComponent (slider);

    label.setText (text, juce::dontSendNotification);
    label.setFont (labelFont (10.0f));
    label.setColour (juce::Label::textColourId, kCharcoal.withAlpha (0.85f));
    label.setJustificationType (juce::Justification::centred);
    addChildComponent (label);
    return slider;
}

void TlmEditor::layoutKnob (juce::Slider& slider, juce::Label& label, juce::Rectangle<int> cell)
{
    slider.setBounds (cell.removeFromTop (cell.getWidth()).withHeight (cell.getWidth()));
    label.setBounds (cell.withHeight (16));
}

//==============================================================================
void TlmEditor::setPage (bool fx)
{
    onFxPage = fx;
    homeTab.setColour (juce::TextButton::buttonColourId,
                       fx ? juce::Colour (0xffe9e6df) : juce::Colour (0xfff3d9a0));
    fxTab.setColour (juce::TextButton::buttonColourId,
                     fx ? juce::Colour (0xfff3d9a0) : juce::Colour (0xffe9e6df));

    juce::Component* homeComps[] = {
        &brightKnob, &toneKnob, &attackKnob, &releaseKnob,
        &brightLbl, &toneLbl, &attackLbl, &releaseLbl,
        &blendKnob, &warmthKnob, &cutoffKnob, &resoKnob,
        &blendLbl, &warmthLbl, &cutoffLbl, &resoLbl,
        &velocityCurve, &layerToggle, &fxEntryBtn, &lightGuide, &keyboard
    };
    for (auto* c : homeComps) c->setVisible (! fx);

    juce::Component* fxComps[] = {
        &chorusUi.title, &chorusUi.on, &chorusUi.k1, &chorusUi.k2, &chorusUi.k3, &chorusUi.l1, &chorusUi.l2, &chorusUi.l3,
        &tremUi.title, &tremUi.on, &tremUi.k1, &tremUi.k2, &tremUi.k3, &tremUi.l1, &tremUi.l2, &tremUi.l3,
        &delayUi.title, &delayUi.on, &delayUi.k1, &delayUi.k2, &delayUi.k3, &delayUi.l1, &delayUi.l2, &delayUi.l3,
        &verbUi.title, &verbUi.on, &verbUi.k1, &verbUi.k2, &verbUi.k3, &verbUi.l1, &verbUi.l2, &verbUi.l3,
        &slimKeyboard
    };
    for (auto* c : fxComps) c->setVisible (fx);

    repaint();
}

void TlmEditor::timerCallback()
{
    // preset name follows host / menu changes
    if (proc.programChanged.get() || lastPresetName.isEmpty())
    {
        proc.programChanged.set (false);
        lastPresetName = proc.getProgramName (proc.getCurrentProgram());
        presetBtn.setButtonText (lastPresetName);
    }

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

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBtn),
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
        "TLM Signature Keys v0.1\n"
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
    const auto w = (float) getWidth(), h = (float) getHeight();

    // warm off-white body
    juce::ColourGradient body (juce::Colour (0xfff7f3ec), 0, 0,
                               juce::Colour (0xffe6e1d6), 0, h, false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (0, 0, w, h, 10.0f);

    // top bar — brushed silver
    auto topBar = juce::Rectangle<float> (8, 8, w - 16, 76);
    juce::ColourGradient silver (juce::Colour (0xfff2efe9), 0, topBar.getY(),
                                 juce::Colour (0xffcfccc4), 0, topBar.getBottom(), false);
    g.setGradientFill (silver);
    g.fillRoundedRectangle (topBar, 8.0f);
    g.setColour (kPanelEdge);
    g.drawRoundedRectangle (topBar, 8.0f, 1.0f);

    // gold script logo
    g.setColour (kGold);
    g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), 27.0f,
                                              juce::Font::italic | juce::Font::bold)));
    g.drawText ("TLM Signature Keys",
                juce::Rectangle<int> (26, 8, 300, 76),
                juce::Justification::centredLeft, false);

    // chord pill background
    auto chordPill = juce::Rectangle<float> (w * 0.615f, 18, w * 0.155f, 56);
    g.setColour (juce::Colour (0xfffaf6ec));
    g.fillRoundedRectangle (chordPill, 8.0f);
    g.setColour (kGoldSoft.withAlpha (0.7f));
    g.drawRoundedRectangle (chordPill, 8.0f, 1.0f);

    if (! onFxPage)
    {
        // side panels
        auto panel = [&] (juce::Rectangle<float> r, const juce::String& title)
        {
            g.setColour (juce::Colour (0xfff1eee7));
            g.fillRoundedRectangle (r, 8.0f);
            g.setColour (kPanelEdge);
            g.drawRoundedRectangle (r, 8.0f, 1.0f);
            g.setColour (kGoldSoft);
            const float tick = 14.0f;
            g.drawLine (r.getX(), r.getY() + tick, r.getX(), r.getY(), 2.0f);
            g.drawLine (r.getX(), r.getY(), r.getX() + tick, r.getY(), 2.0f);
            g.drawLine (r.getRight(), r.getY() + tick, r.getRight(), r.getY(), 2.0f);
            g.drawLine (r.getRight() - tick, r.getY(), r.getRight(), r.getY(), 2.0f);
            g.setColour (kCharcoal);
            g.setFont (labelFont (12.0f));
            g.drawText (title, r.withHeight (30).toNearestInt(), juce::Justification::centred, false);
        };

        const float panelW = w * 0.155f;
        panel ({ 16, 100, panelW, h - 190 }, "LAYER A - FM KEYS");
        panel ({ w - 16 - panelW, 100, panelW, h - 190 }, "LAYER B - ANALOG PAD");

        // fallboard titles
        g.setColour (kCharcoal);
        g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        g.drawText ("ELECTRIC PIANO", juce::Rectangle<int> ((int) (w * 0.19f), 104, (int) (w * 0.62f), 22),
                    juce::Justification::centred, false);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.setColour (kCharcoal.withAlpha (0.65f));
        g.drawText ("KEYBOARD VIEW  -  POLY - 16 VOICES",
                    juce::Rectangle<int> ((int) (w * 0.19f), 126, (int) (w * 0.62f), 16),
                    juce::Justification::centred, false);

        g.setFont (labelFont (10.0f));
        g.setColour (kCharcoal.withAlpha (0.7f));
        g.drawText ("VELOCITY CURVE",
                    juce::Rectangle<int> (24, (int) (h - 190), (int) panelW - 16, 14),
                    juce::Justification::centred, false);
    }
    else
    {
        // FX module panels
        FxModuleUi* mods[4] = { &chorusUi, &tremUi, &delayUi, &verbUi };
        const float gap = 12.0f;
        const float modW = (w - 32.0f - gap * 3.0f) / 4.0f;
        for (int i = 0; i < 4; ++i)
        {
            auto r = juce::Rectangle<float> (16.0f + i * (modW + gap), 100.0f, modW, h - 190.0f);
            g.setColour (mods[i]->panel);
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (mods[i]->panel.darker (0.25f));
            g.drawRoundedRectangle (r, 10.0f, 1.2f);
            // LED dot next to the title area
            const bool on = mods[i]->on.getToggleState();
            g.setColour (on ? juce::Colour (0xffffa726) : juce::Colour (0xff9a958a));
            g.fillEllipse (r.getX() + 14.0f, r.getY() + 14.0f, 9.0f, 9.0f);
        }
    }
}

void TlmEditor::resized()
{
    const int w = getWidth(), h = getHeight();

    // top bar: preset pill centre, chord pill right of it, tabs + settings far right
    const int pillW = (int) (w * 0.24f);
    prevBtn.setBounds ((w - pillW) / 2 - 40, 26, 36, 40);
    presetBtn.setBounds ((w - pillW) / 2, 26, pillW, 40);
    nextBtn.setBounds ((w + pillW) / 2 + 4, 26, 36, 40);

    const int chordX = (int) (w * 0.615f), chordW = (int) (w * 0.155f);
    chordCaption.setBounds (chordX, 20, chordW, 12);
    chordName.setBounds (chordX, 30, chordW, 26);
    chordNotes.setBounds (chordX, 56, chordW, 14);

    settingsBtn.setBounds (w - 108, 14, 92, 26);
    homeTab.setBounds (w - 196, 48, 62, 24);
    fxTab.setBounds (w - 128, 48, 62, 24);

    if (! onFxPage)
    {
        const int panelW = (int) (w * 0.155f);
        const int panelTop = 132, panelH = h - 190 - 32;
        const int cellW = (panelW - 24) / 2, cellH = (panelH - 120) / 2;

        // Layer A 2x2
        layoutKnob (brightKnob, brightLbl, { 16 + 8, panelTop, cellW, cellH });
        layoutKnob (toneKnob, toneLbl, { 16 + 12 + cellW, panelTop, cellW, cellH });
        layoutKnob (attackKnob, attackLbl, { 16 + 8, panelTop + cellH, cellW, cellH });
        layoutKnob (releaseKnob, releaseLbl, { 16 + 12 + cellW, panelTop + cellH, cellW, cellH });
        velocityCurve.setBounds (24, h - 190 + 22, panelW - 16, 62);

        // Layer B 2x2
        const int rx = w - 16 - panelW;
        layoutKnob (blendKnob, blendLbl, { rx + 8, panelTop, cellW, cellH });
        layoutKnob (warmthKnob, warmthLbl, { rx + 12 + cellW, panelTop, cellW, cellH });
        layoutKnob (cutoffKnob, cutoffLbl, { rx + 8, panelTop + cellH, cellW, cellH });
        layoutKnob (resoKnob, resoLbl, { rx + 12 + cellW, panelTop + cellH, cellW, cellH });
        layerToggle.setBounds (rx + 12, h - 190 + 30, panelW - 24, 22);

        // centre: light guide + keyboard
        const int centreX = 16 + panelW + 14;
        const int centreW = w - centreX - panelW - 30;
        lightGuide.setBounds (centreX, 152, centreW, 16);
        keyboard.setBounds (centreX, 172, centreW, h - 172 - 66);
        const float whiteW = (float) centreW / 36.0f;
        keyboard.setKeyWidth (whiteW);

        fxEntryBtn.setBounds (centreX, h - 58, centreW, 34);
    }
    else
    {
        const int gap = 12;
        const int modW = (w - 32 - gap * 3) / 4;
        const int modH = h - 190;
        FxModuleUi* mods[4] = { &chorusUi, &tremUi, &delayUi, &verbUi };
        for (int i = 0; i < 4; ++i)
        {
            auto& m = *mods[i];
            const int x = 16 + i * (modW + gap);
            m.title.setBounds (x, 108, modW, 24);
            m.on.setBounds (x + modW / 2 - 52, 140, 104, 22);
            const int kw = juce::jmin (92, modW - 30);
            m.k1.setBounds (x + (modW - kw) / 2, 176, kw, kw);
            m.l1.setBounds (x, 176 + kw + 2, modW, 16);
            m.k2.setBounds (x + (modW - kw) / 2, 176 + kw + 24, kw, kw);
            m.l2.setBounds (x, 176 + (kw + 24) * 2 - 22, modW, 16);
            m.k3.setBounds (x + (modW - kw) / 2, 176 + (kw + 24) * 2, kw, kw);
            m.l3.setBounds (x, 176 + (kw + 24) * 3 - 22, modW, 16);
            juce::ignoreUnused (modH);
        }
        slimKeyboard.setBounds (16, h - 74, w - 32, 56);
        slimKeyboard.setKeyWidth ((float) (w - 32) / 36.0f);
    }
}

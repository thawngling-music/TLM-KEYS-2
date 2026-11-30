/*
  TLM Signature Keys — Layer B: original analog-style pad synth.
  Written from scratch for this project: detuned PolyBLEP saw pair per voice
  through a resonant state-variable lowpass, slow pad envelope, gentle stereo
  spread. No third-party code.
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>

class TlmPadSynth
{
public:
    std::atomic<bool>  enabled   { false };
    std::atomic<float> blend     { 0.45f };  // output level 0..1
    std::atomic<float> warmth    { 0.45f };  // detune + filter darkening 0..1
    std::atomic<float> cutoffNorm{ 0.70f };  // 0..1
    std::atomic<float> resoNorm  { 0.20f };  // 0..1

    void prepare (double sr)
    {
        sampleRate = (sr > 0.0 ? sr : 44100.0);
        for (auto& v : voices) v.reset();
    }

    void noteOn (int note, int velocity)
    {
        if (note < 0 || note > 127) return;
        heldNotes[note] = true;

        Voice* free = nullptr;
        Voice* oldest = &voices[0];
        for (auto& v : voices)
        {
            if (v.note == note) { free = &v; break; }
            if (! v.active && free == nullptr) free = &v;
            if (v.age > oldest->age) oldest = &v;
        }
        Voice& v = (free != nullptr ? *free : *oldest);
        v.note = note;
        v.active = true;
        v.releasing = false;
        v.sustained = false;
        v.age = 0;
        v.phase1 = 0.0;
        v.phase2 = 0.5;
        v.env = 0.0f;
        v.gain = juce::jlimit (0.1f, 1.0f, velocity / 127.0f) * 0.9f + 0.1f;
        v.freq = juce::MidiMessage::getMidiNoteInHertz (note);
        v.pan = juce::jlimit (-0.5f, 0.5f, (note - 60) / 60.0f) * 0.4f;
        v.filter.reset();
    }

    void noteOff (int note)
    {
        heldNotes[note] = false;
        for (auto& v : voices)
            if (v.active && v.note == note)
            {
                if (sustainPedal) v.sustained = true;
                else v.releasing = true;
            }
    }

    void setSustain (bool down)
    {
        sustainPedal = down;
        if (! down)
            for (auto& v : voices)
                if (v.sustained && ! heldNotes[v.note]) { v.sustained = false; v.releasing = true; }
    }

    void allNotesOff()
    {
        for (auto& v : voices) v.releasing = true;
        for (auto& h : heldNotes) h = false;
    }

    // Immediate silence — used on program change so pad tails from the
    // previous preset never bleed into the next one.
    void panic()
    {
        for (auto& v : voices) v.reset();
        for (auto& h : heldNotes) h = false;
        sustainPedal = false;
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (! enabled.load())
            return;

        const int numSamples = buffer.getNumSamples();
        const int numCh = juce::jmin (2, buffer.getNumChannels());
        if (numCh == 0) return;

        float* L = buffer.getWritePointer (0);
        float* R = numCh > 1 ? buffer.getWritePointer (1) : L;

        const float level = blend.load() * 0.22f;
        const float warm = warmth.load();
        const float detuneCents = 2.0f + warm * 13.0f;
        const float cutoffHz = 250.0f * std::pow (2.0f, cutoffNorm.load() * 5.2f) * (1.0f - warm * 0.35f);
        const float reso = 0.4f + resoNorm.load() * 9.0f; // Q-ish for SVF k factor mapping below
        const double attackInc  = 1.0 / (sampleRate * (0.25 + warm * 0.9));
        const double releaseInc = 1.0 / (sampleRate * 0.7);

        for (int i = 0; i < numSamples; ++i)
        {
            float mixL = 0.0f, mixR = 0.0f;
            for (auto& v : voices)
            {
                if (! v.active) continue;
                v.age++;

                if (! v.releasing)
                    v.env = juce::jmin (1.0, v.env + attackInc);
                else
                {
                    v.env -= releaseInc;
                    if (v.env <= 0.0) { v.env = 0.0; v.active = false; continue; }
                }

                const double f1 = v.freq * std::pow (2.0,  detuneCents / 1200.0);
                const double f2 = v.freq * std::pow (2.0, -detuneCents / 1200.0);
                v.phase1 += f1 / sampleRate; if (v.phase1 >= 1.0) v.phase1 -= 1.0;
                v.phase2 += f2 / sampleRate; if (v.phase2 >= 1.0) v.phase2 -= 1.0;

                float s = 0.5f * (polyblepSaw (v.phase1, f1 / sampleRate)
                                + polyblepSaw (v.phase2, f2 / sampleRate));
                s = v.filter.process (s, (float) cutoffHz, reso, (float) sampleRate);
                s *= (float) v.env * v.gain;

                const float panL = 0.7071f - v.pan * 0.5f;
                const float panR = 0.7071f + v.pan * 0.5f;
                mixL += s * panL;
                mixR += s * panR;
            }
            L[i] += mixL * level;
            if (numCh > 1) R[i] += mixR * level;
        }
    }

private:
    struct SVF
    {
        float ic1 = 0, ic2 = 0;
        void reset() { ic1 = ic2 = 0; }
        // trapezoidal state-variable filter, lowpass output
        float process (float x, float freqHz, float q, float sr)
        {
            const float f = juce::jlimit (40.0f, sr * 0.45f, freqHz);
            const float g = std::tan (juce::MathConstants<float>::pi * f / sr);
            const float k = 2.0f - 2.0f / juce::jmax (0.5f, q);
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            return v2;
        }
    };

    struct Voice
    {
        bool active = false, releasing = false, sustained = false;
        int note = -1;
        long age = 0;
        double phase1 = 0, phase2 = 0, freq = 440.0, env = 0.0;
        float gain = 0.8f, pan = 0.0f;
        SVF filter;
        void reset() { active = false; note = -1; env = 0; filter.reset(); }
    };

    static float polyblepSaw (double phase, double dt)
    {
        double t = phase;
        float value = (float) (2.0 * t - 1.0);
        if (t < dt)
        {
            t /= dt;
            value -= (float) (2.0 * t - t * t - 1.0);
        }
        else if (t > 1.0 - dt)
        {
            t = (t - 1.0) / dt;
            value -= (float) (t * t + 2.0 * t + 1.0);
        }
        return value;
    }

    double sampleRate = 44100.0;
    Voice voices[10];
    bool heldNotes[128] = {};
    bool sustainPedal = false;
};

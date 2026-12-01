/*
  TLM Signature Keys — analog character stage (V0.3, original TLM work, GPL-3).

  Sam's V0.2 verdict: the sound is "robotic / cold, no analog warmth". The FM
  engine itself is authentic DX7 — the coldness comes from what surrounds it:
  bone-dry digital output, no saturation, no voicing, and (in V0.2) a plain
  tanh makeup stage that hardened transients across the whole spectrum.

  This stage sits AFTER the FM + Layer B pad mix and BEFORE the FX chain and
  gives the instrument a console/tape-style output section:

    1. 2x-oversampled tape-style saturation. The waveshaper only acts on a
       lowpassed copy of the signal (one-pole, ~6.5 kHz) — lows and mids get
       the gentle tanh rounding, high frequencies pass clean, so the result
       warms instead of fizzing. Low drive: normal playing stays near-linear,
       peaks round off softly. Oversampling keeps the generated harmonics
       from aliasing back into the band.
    2. Warm EQ voicing (RBJ biquads): low shelf +1 dB @ 200 Hz (body),
       high shelf -1.5 dB @ 7.5 kHz (takes the digital edge off).
    3. Clean gain staging: a purely LINEAR makeup gain lifts the DX7
       engine's quiet, 16-voice-headroom output to a healthy level, then a
       soft-knee peak catcher (C1-continuous tanh bend, ceiling 0.99) that
       only engages above 0.80 — below the knee the signal is untouched.

  Everything is original code written for this project from standard,
  published DSP techniques (RBJ Audio EQ Cookbook biquads; windowed-sinc
  interpolation; tanh soft clipping). No third-party DSP code is copied.
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

class TlmAnalog
{
public:
    void prepare (double sr, int maxBlockSize)
    {
        sampleRate = (sr > 0.0 ? sr : 44100.0);

        buildOversamplingFilter();
        for (auto& f : upFilter)   f.reset();
        for (auto& f : downFilter) f.reset();

        // one-pole lowpass inside the saturation path, ~6.5 kHz at the
        // oversampled rate
        const double osRate = sampleRate * 2.0;
        satLpCoef = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * 6500.0 / osRate));
        satLpState[0] = satLpState[1] = 0.0f;

        buildShelves();
        for (int ch = 0; ch < 2; ++ch)
            lowShelfState[ch] = highShelfState[ch] = BiquadState {};

        chunk = juce::jmax (256, maxBlockSize);
        osScratch.assign ((size_t) chunk * 2, 0.0f);
    }

    // Clear all filter/saturation state (called on program change, alongside
    // the pad panic + FX reset, so a preset switch is a fully clean break).
    void reset()
    {
        for (auto& f : upFilter)   f.reset();
        for (auto& f : downFilter) f.reset();
        satLpState[0] = satLpState[1] = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            lowShelfState[ch] = highShelfState[ch] = BiquadState {};
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numCh = juce::jmin (2, buffer.getNumChannels());
        if (numCh == 0 || numSamples == 0)
            return;

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* data = buffer.getWritePointer (ch);
            int done = 0;
            while (done < numSamples)
            {
                const int n = juce::jmin (chunk, numSamples - done);
                saturateOversampled (data + done, n, ch);
                done += n;
            }
        }

        // Warm EQ + clean makeup gain + peak catcher, per sample.
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < numCh; ++ch)
            {
                float* data = buffer.getWritePointer (ch);
                float s = data[i];
                s = lowShelf.process (s, lowShelfState[ch]);
                s = highShelf.process (s, highShelfState[ch]);
                s *= makeupGain;
                data[i] = peakCatch (s);
            }
        }
    }

private:
    // ------------------------------------------------------------------
    // 2x oversampling: windowed-sinc (Blackman) linear-phase FIR, 64 taps.
    struct Fir
    {
        static constexpr int taps = 64;
        std::array<float, taps> coef {};
        std::array<float, taps> state {};
        int idx = 0;
        void reset() { state.fill (0.0f); idx = 0; }
        float process (float x)
        {
            state[(size_t) idx] = x;
            float y = 0.0f;
            int p = idx;
            for (int i = 0; i < taps; ++i)
            {
                y += coef[(size_t) i] * state[(size_t) p];
                p = (p - 1 + taps) % taps;
            }
            idx = (idx + 1) % taps;
            return y;
        }
    };

    void buildOversamplingFilter()
    {
        // Interpolation/decimation filter for 2x: cutoff at half the base
        // rate (= 0.25 of the oversampled rate), gain 2 for interpolation.
        constexpr int taps = Fir::taps;
        const double centre = (taps - 1) / 2.0;
        double sum = 0.0;
        std::array<double, taps> c {};
        for (int i = 0; i < taps; ++i)
        {
            const double t = i - centre;
            const double sinc = (std::abs (t) < 1e-9) ? 0.5
                                : std::sin (juce::MathConstants<double>::pi * 0.5 * t)
                                      / (juce::MathConstants<double>::pi * t);
            // Blackman window
            const double w = 0.42 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (taps - 1))
                                  + 0.08 * std::cos (4.0 * juce::MathConstants<double>::pi * i / (taps - 1));
            c[(size_t) i] = sinc * w;
            sum += c[(size_t) i];
        }
        // Normalise so a DC signal passes at unity after decimation; the
        // interpolation path needs an extra x2 (zero-stuffing halves energy).
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < taps; ++i)
            {
                upFilter[ch].coef[(size_t) i]   = (float) (c[(size_t) i] / sum * 2.0);
                downFilter[ch].coef[(size_t) i] = (float) (c[(size_t) i] / sum);
            }
        }
    }

    void saturateOversampled (float* data, int n, int ch)
    {
        // upsample 2x (zero-stuff + interpolation FIR)
        for (int i = 0; i < n; ++i)
        {
            osScratch[(size_t) i * 2]     = upFilter[ch].process (data[i]);
            osScratch[(size_t) i * 2 + 1] = upFilter[ch].process (0.0f);
        }
        // tape-style saturation: only the lowpassed band is shaped; the
        // difference (shaped - lowpassed) is added back onto the clean
        // signal, so HF content passes untouched.
        float lp = satLpState[ch];
        for (int i = 0; i < n * 2; ++i)
        {
            const float s = osScratch[(size_t) i];
            lp += satLpCoef * (s - lp);
            const float shaped = std::tanh (satDrive * lp) / satNorm;
            osScratch[(size_t) i] = s + (shaped - lp);
        }
        satLpState[ch] = lp;
        // decimate 2x (anti-alias FIR + take every second sample)
        for (int i = 0; i < n; ++i)
        {
            downFilter[ch].process (osScratch[(size_t) i * 2]);
            data[i] = downFilter[ch].process (osScratch[(size_t) i * 2 + 1]);
        }
    }

    // ------------------------------------------------------------------
    struct BiquadState { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        float process (float x, BiquadState& s) const
        {
            const float y = b0 * x + b1 * s.x1 + b2 * s.x2 - a1 * s.y1 - a2 * s.y2;
            s.x2 = s.x1; s.x1 = x; s.y2 = s.y1; s.y1 = y;
            return y;
        }
    };

    static Biquad makeShelf (bool low, double freq, double gainDb, double sr)
    {
        // RBJ Audio EQ Cookbook shelf, slope S = 0.9
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * freq / sr;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / 2.0 * std::sqrt ((A + 1.0 / A) * (1.0 / 0.9 - 1.0) + 2.0);
        const double sqA = std::sqrt (A);
        Biquad q;
        double a0;
        if (low)
        {
            a0 = (A + 1) + (A - 1) * cw + 2 * sqA * alpha;
            q.b0 = (float) (A * ((A + 1) - (A - 1) * cw + 2 * sqA * alpha) / a0);
            q.b1 = (float) (2 * A * ((A - 1) - (A + 1) * cw) / a0);
            q.b2 = (float) (A * ((A + 1) - (A - 1) * cw - 2 * sqA * alpha) / a0);
            q.a1 = (float) (-2 * ((A - 1) + (A + 1) * cw) / a0);
            q.a2 = (float) (((A + 1) - (A - 1) * cw - 2 * sqA * alpha) / a0);
        }
        else
        {
            a0 = (A + 1) - (A - 1) * cw + 2 * sqA * alpha;
            q.b0 = (float) (A * ((A + 1) + (A - 1) * cw + 2 * sqA * alpha) / a0);
            q.b1 = (float) (-2 * A * ((A - 1) + (A + 1) * cw) / a0);
            q.b2 = (float) (A * ((A + 1) + (A - 1) * cw - 2 * sqA * alpha) / a0);
            q.a1 = (float) (2 * ((A - 1) - (A + 1) * cw) / a0);
            q.a2 = (float) (((A + 1) + (A - 1) * cw - 2 * sqA * alpha) / a0);
        }
        return q;
    }

    void buildShelves()
    {
        lowShelf  = makeShelf (true,  200.0,  +1.0, sampleRate);
        highShelf = makeShelf (false, 7500.0, -1.5, sampleRate);
    }

    // Soft-knee peak catcher: identity below 0.80, C1-continuous tanh bend
    // above it, ceiling 0.99. Only true peaks are touched.
    static float peakCatch (float x)
    {
        constexpr float thr = 0.80f, ceil = 0.99f;
        const float ax = std::abs (x);
        if (ax <= thr)
            return x;
        constexpr float k = (1.0f - thr) / (ceil - thr); // makes slope 1 at the knee
        const float t = (ax - thr) / (1.0f - thr);
        const float y = thr + (ceil - thr) * std::tanh (t * k);
        return x < 0.0f ? -y : y;
    }

    // ------------------------------------------------------------------
    double sampleRate = 44100.0;
    Fir upFilter[2], downFilter[2];
    std::vector<float> osScratch;
    int chunk = 1024;

    float satLpCoef = 0.2f;
    float satLpState[2] = { 0.0f, 0.0f };
    static constexpr float satDrive = 1.6f;                    // low drive: subtle
    static constexpr float satNorm = satDrive; // tanh(drive*x)/drive: unity slope
                                               // at 0 (quiet signals untouched),
                                               // peaks rounded progressively

    Biquad lowShelf, highShelf;
    BiquadState lowShelfState[2], highShelfState[2];

    static constexpr float makeupGain = 1.9f;                  // ~ +5.6 dB, purely linear
};

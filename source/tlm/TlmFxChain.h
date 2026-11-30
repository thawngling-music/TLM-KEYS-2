/*
  TLM Signature Keys — original stereo FX chain (Chorus / Tremolo / Delay / Reverb)
  plus a Brightness high-shelf. Written from scratch for this project (GPL-3, same
  licence as the combined work). No third-party DSP code.
*/

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <cmath>
#include <vector>

class TlmFxChain
{
public:
    // Parameters (written by the editor, read on the audio thread)
    std::atomic<float> brightDb   { 0.0f };   // -12 .. +12 dB high shelf

    std::atomic<bool>  chorusOn   { true };
    std::atomic<float> chorusRate { 0.8f };   // Hz
    std::atomic<float> chorusDepth{ 0.35f };  // 0..1
    std::atomic<float> chorusMix  { 0.35f };  // 0..1

    std::atomic<bool>  tremOn     { false };
    std::atomic<float> tremRate   { 4.5f };   // Hz
    std::atomic<float> tremDepth  { 0.5f };   // 0..1
    std::atomic<float> tremShape  { 0.2f };   // 0 = sine, 1 = square-ish

    std::atomic<bool>  delayOn    { false };
    std::atomic<float> delayMs    { 380.0f }; // 30..1200
    std::atomic<float> delayFb    { 0.35f };  // 0..0.85
    std::atomic<float> delayMix   { 0.25f };  // 0..1

    std::atomic<bool>  verbOn     { true };
    std::atomic<float> verbDecay  { 2.8f };   // seconds, approx
    std::atomic<float> verbTone   { 0.6f };   // 0..1 (loop damping)
    std::atomic<float> verbMix    { 0.30f };  // 0..1

    void prepare (double sr)
    {
        sampleRate = (sr > 0.0 ? sr : 44100.0);

        // Brightness shelf (RBJ high shelf, fixed freq/slope)
        updateShelf();

        // Chorus delay lines: max 40 ms
        chorusLen = (int) std::ceil (0.045 * sampleRate) + 4;
        chorusBufL.assign ((size_t) chorusLen, 0.0f);
        chorusBufR.assign ((size_t) chorusLen, 0.0f);
        chorusWrite = 0;

        // Delay lines: max 1.5 s per side
        delayLen = (int) std::ceil (1.5 * sampleRate) + 4;
        delayBufL.assign ((size_t) delayLen, 0.0f);
        delayBufR.assign ((size_t) delayLen, 0.0f);
        delayWrite = 0;

        // Reverb (Schroeder/Freeverb-style network, own implementation)
        const double scale = sampleRate / 44100.0;
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < numCombs; ++i)
            {
                combLen[ch][i] = (int) std::lround (combTunings[i] * scale);
                combBuf[ch][i].assign ((size_t) combLen[ch][i], 0.0f);
                combIdx[ch][i] = 0;
                combStore[ch][i] = 0.0f;
            }
            for (int i = 0; i < numAllpass; ++i)
            {
                apLen[ch][i] = (int) std::lround (apTunings[i] * scale);
                apBuf[ch][i].assign ((size_t) apLen[ch][i], 0.0f);
                apIdx[ch][i] = 0;
            }
        }
    }

    // Clear every delay line / reverb state — called on program change so the
    // previous preset's tails never bleed into the next one.
    void reset()
    {
        std::fill (chorusBufL.begin(), chorusBufL.end(), 0.0f);
        std::fill (chorusBufR.begin(), chorusBufR.end(), 0.0f);
        chorusWrite = 0; chorusPhase = 0.0;
        std::fill (delayBufL.begin(), delayBufL.end(), 0.0f);
        std::fill (delayBufR.begin(), delayBufR.end(), 0.0f);
        delayWrite = 0;
        tremPhase = 0.0;
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < numCombs; ++i)
            {
                std::fill (combBuf[ch][i].begin(), combBuf[ch][i].end(), 0.0f);
                combIdx[ch][i] = 0; combStore[ch][i] = 0.0f;
            }
            for (int i = 0; i < numAllpass; ++i)
            {
                std::fill (apBuf[ch][i].begin(), apBuf[ch][i].end(), 0.0f);
                apIdx[ch][i] = 0;
            }
        }
        shX1L = shY1L = shX2L = shY2L = 0.0f;
        shX1R = shY1R = shX2R = shY2R = 0.0f;
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numCh = juce::jmin (2, buffer.getNumChannels());
        if (numCh == 0 || numSamples == 0)
            return;

        float* L = buffer.getWritePointer (0);
        float* R = numCh > 1 ? buffer.getWritePointer (1) : L;

        // --- Brightness high shelf -------------------------------------------
        {
            const float target = brightDb.load();
            if (std::abs (target - lastBrightDb) > 0.01f)
            {
                lastBrightDb = target;
                updateShelf();
            }
            for (int i = 0; i < numSamples; ++i)
            {
                L[i] = shelf (L[i], shX1L, shY1L, shX2L, shY2L);
                if (numCh > 1) R[i] = shelf (R[i], shX1R, shY1R, shX2R, shY2R);
            }
        }

        // --- Chorus ------------------------------------------------------------
        if (chorusOn.load() && ! chorusBufL.empty())
        {
            const float rate = chorusRate.load();
            const float depthMs = 0.5f + chorusDepth.load() * 2.6f;      // ± ms
            const float baseMs  = 9.0f;
            const float mix = chorusMix.load();
            const double inc = juce::MathConstants<double>::twoPi * rate / sampleRate;
            for (int i = 0; i < numSamples; ++i)
            {
                chorusPhase += inc;
                if (chorusPhase > juce::MathConstants<double>::twoPi) chorusPhase -= juce::MathConstants<double>::twoPi;
                const float lfoL = (float) std::sin (chorusPhase);
                const float lfoR = (float) std::sin (chorusPhase + juce::MathConstants<double>::halfPi);
                const float dL = (baseMs + lfoL * depthMs) * 0.001f * (float) sampleRate;
                const float dR = (baseMs + lfoR * depthMs) * 0.001f * (float) sampleRate;
                chorusBufL[(size_t) chorusWrite] = L[i];
                chorusBufR[(size_t) chorusWrite] = R[i];
                const float wetL = readDelay (chorusBufL, chorusWrite, dL);
                const float wetR = readDelay (chorusBufR, chorusWrite, dR);
                L[i] += wetL * mix;
                R[i] += wetR * mix;
                chorusWrite = (chorusWrite + 1) % chorusLen;
            }
        }

        // --- Tremolo -----------------------------------------------------------
        if (tremOn.load())
        {
            const float rate = tremRate.load();
            const float depth = tremDepth.load();
            const float shape = tremShape.load();
            const double inc = juce::MathConstants<double>::twoPi * rate / sampleRate;
            for (int i = 0; i < numSamples; ++i)
            {
                tremPhase += inc;
                if (tremPhase > juce::MathConstants<double>::twoPi) tremPhase -= juce::MathConstants<double>::twoPi;
                float s = (float) std::sin (tremPhase);
                // morph sine towards a rounded square as shape rises
                const float sq = std::tanh (s * 3.0f);
                const float lfo = s + (sq - s) * shape;
                const float g = 1.0f - depth * 0.5f * (lfo + 1.0f);
                L[i] *= g;
                R[i] *= g;
            }
        }

        // --- Delay (stereo, gentle cross-feedback) ------------------------------
        if (delayOn.load() && ! delayBufL.empty())
        {
            const float fb = delayFb.load();
            const float mix = delayMix.load();
            const int d = juce::jlimit (1, delayLen - 2,
                                        (int) std::lround (delayMs.load() * 0.001 * sampleRate));
            for (int i = 0; i < numSamples; ++i)
            {
                const int rp = (delayWrite - d + delayLen * 2) % delayLen;
                const float outL = delayBufL[(size_t) rp];
                const float outR = delayBufR[(size_t) rp];
                delayBufL[(size_t) delayWrite] = L[i] + outR * fb * 0.6f + outL * fb * 0.4f;
                delayBufR[(size_t) delayWrite] = R[i] + outL * fb * 0.6f + outR * fb * 0.4f;
                L[i] += outL * mix;
                R[i] += outR * mix;
                delayWrite = (delayWrite + 1) % delayLen;
            }
        }

        // --- Reverb --------------------------------------------------------------
        if (verbOn.load())
        {
            const float mix = verbMix.load();
            // decay seconds -> comb feedback (approx: -60 dB at decay time)
            const float dec = juce::jlimit (0.3f, 12.0f, verbDecay.load());
            const float damp = 0.15f + (1.0f - verbTone.load()) * 0.6f; // higher tone knob = brighter
            for (int i = 0; i < numSamples; ++i)
            {
                const float inL = L[i], inR = R[i];
                float wetL = 0.0f, wetR = 0.0f;
                for (int c = 0; c < numCombs; ++c)
                {
                    const float fb = combFeedback (combLen[0][c], dec);
                    wetL += combProcess (0, c, inL, fb, damp);
                    wetR += combProcess (1, c, inR, fb, damp);
                }
                wetL *= 0.125f; wetR *= 0.125f;
                for (int a = 0; a < numAllpass; ++a)
                {
                    wetL = allpassProcess (0, a, wetL);
                    wetR = allpassProcess (1, a, wetR);
                }
                L[i] = inL + wetL * mix;
                R[i] = inR + wetR * mix;
            }
        }

        // --- Master makeup gain + soft safety clip ---------------------------
        // The DX7 engine is gain-staged for 16-voice polyphony, so a single
        // voice is quiet on its own (Sam's V0.1 feedback: "sounds too low").
        // A gentle tanh stage lifts the level ~+4 dB near-linear for normal
        // playing and soft-limits only true peaks.
        for (int i = 0; i < numSamples; ++i)
        {
            L[i] = std::tanh (1.8f * L[i]) * 0.92f;
            if (numCh > 1) R[i] = std::tanh (1.8f * R[i]) * 0.92f;
        }
    }

private:
    double sampleRate = 44100.0;

    // shelf state
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float shX1L = 0, shY1L = 0, shX2L = 0, shY2L = 0;
    float shX1R = 0, shY1R = 0, shX2R = 0, shY2R = 0;
    float lastBrightDb = 0.0f;

    void updateShelf()
    {
        const double freq = 6500.0, slope = 0.9;
        const double A = std::pow (10.0, lastBrightDb / 40.0);
        const double w0 = juce::MathConstants<double>::twoPi * freq / sampleRate;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / 2.0 * std::sqrt ((A + 1.0 / A) * (1.0 / slope - 1.0) + 2.0);
        const double sqA = std::sqrt (A);
        const double a0 = (A + 1) - (A - 1) * cw + 2 * sqA * alpha;
        b0 = (float) (((A + 1) + (A - 1) * cw + 2 * sqA * alpha) / a0);
        b1 = (float) ((-2 * ((A - 1) + (A + 1) * cw)) / a0);
        b2 = (float) (((A + 1) + (A - 1) * cw - 2 * sqA * alpha) / a0);
        a1 = (float) ((2 * ((A - 1) - (A + 1) * cw)) / a0);
        a2 = (float) (((A + 1) - (A - 1) * cw - 2 * sqA * alpha) / a0);
    }

    inline float shelf (float x, float& x1, float& y1, float& x2, float& y2)
    {
        const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return y;
    }

    // chorus / delay helpers
    std::vector<float> chorusBufL, chorusBufR;
    int chorusLen = 0, chorusWrite = 0;
    double chorusPhase = 0.0;

    std::vector<float> delayBufL, delayBufR;
    int delayLen = 0, delayWrite = 0;

    double tremPhase = 0.0;

    float readDelay (const std::vector<float>& buf, int writePos, float delaySamples) const
    {
        const int len = (int) buf.size();
        float rp = (float) writePos - delaySamples;
        while (rp < 0.0f) rp += (float) len;
        const int i0 = (int) rp;
        const float frac = rp - (float) i0;
        const float s0 = buf[(size_t) i0];
        const float s1 = buf[(size_t) ((i0 + 1) % len)];
        return s0 + (s1 - s0) * frac;
    }

    // reverb network
    static constexpr int numCombs = 8;
    static constexpr int numAllpass = 4;
    static constexpr int combTunings[numCombs] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    static constexpr int apTunings[numAllpass] = { 556, 441, 341, 225 };
    std::vector<float> combBuf[2][numCombs];
    std::vector<float> apBuf[2][numAllpass];
    int combLen[2][numCombs] = {};
    int apLen[2][numAllpass] = {};
    int combIdx[2][numCombs] = {};
    int apIdx[2][numAllpass] = {};
    float combStore[2][numCombs] = {};

    float combFeedback (int lenSamples, float decaySeconds) const
    {
        // gain for -60 dB after decaySeconds of recirculation
        const double loops = (decaySeconds * sampleRate) / (double) juce::jmax (1, lenSamples);
        const float fb = (float) std::pow (10.0, -3.0 / juce::jmax (1.0, loops));
        return juce::jlimit (0.0f, 0.98f, fb);
    }

    float combProcess (int ch, int c, float input, float feedback, float damp)
    {
        auto& buf = combBuf[ch][c];
        if (buf.empty()) return 0.0f;
        int& idx = combIdx[ch][c];
        const float out = buf[(size_t) idx];
        combStore[ch][c] = out * (1.0f - damp) + combStore[ch][c] * damp; // lowpass in loop
        buf[(size_t) idx] = input + combStore[ch][c] * feedback;
        idx = (idx + 1) % (int) buf.size();
        return out;
    }

    float allpassProcess (int ch, int a, float input)
    {
        auto& buf = apBuf[ch][a];
        if (buf.empty()) return input;
        int& idx = apIdx[ch][a];
        const float bufOut = buf[(size_t) idx];
        const float out = -input + bufOut;
        buf[(size_t) idx] = input + bufOut * 0.5f;
        idx = (idx + 1) % (int) buf.size();
        return out;
    }
};

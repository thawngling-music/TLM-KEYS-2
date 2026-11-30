/*
  TLM Signature Keys — chord / note identification from held MIDI notes.
  Original code for this project: pitch-class template matching with
  R&B extensions (7, maj7, m9, 9, add9, sus, dim, aug, m7b5, 6) and
  slash-bass detection from the lowest held note.
*/

#pragma once

#include <juce_core/juce_core.h>
#include <set>
#include <vector>

namespace TlmChord
{
    // Flat-style names — the natural spelling for R&B / soul keys.
    inline const char* pitchClassName (int pc)
    {
        static const char* names[12] = { "C", "Db", "D", "Eb", "E", "F",
                                         "Gb", "G", "Ab", "A", "Bb", "B" };
        return names[((pc % 12) + 12) % 12];
    }

    inline juce::String noteNameWithOctave (int midiNote)
    {
        return juce::String (pitchClassName (midiNote)) + juce::String (midiNote / 12 - 1);
    }

    struct Result
    {
        juce::String chord;   // e.g. "Fm9", "A3", "" when nothing is held
        juce::String notes;   // e.g. "F · Ab · C · Eb · G"
    };

    inline Result detect (const std::set<int>& held)
    {
        Result result;
        if (held.empty())
            return result;

        // note names line: unique pitch classes, lowest first
        std::vector<int> pcsInOrder;
        for (int n : held)
        {
            int pc = n % 12;
            bool seen = false;
            for (int p : pcsInOrder) if (p == pc) seen = true;
            if (! seen) pcsInOrder.push_back (pc);
        }
        juce::StringArray names;
        for (int pc : pcsInOrder) names.add (pitchClassName (pc));
        result.notes = names.joinIntoString (juce::String::fromUTF8 (" \xc2\xb7 "));

        if (held.size() == 1)
        {
            result.chord = noteNameWithOctave (*held.begin());
            return result;
        }

        const int bassPc = (*held.begin()) % 12;
        std::set<int> pcSet;
        for (int n : held) pcSet.insert (n % 12);

        if (pcSet.size() < 3)
        {
            // two pitch classes: show both names, no chord guess
            result.chord = names.joinIntoString (" + ");
            return result;
        }

        struct Candidate { int root; juce::String suffix; int matched; };
        std::vector<Candidate> candidates;

        auto has = [&] (const std::set<int>& s, int iv) { return s.count (iv) > 0; };

        for (int root : pcsInOrder)
        {
            std::set<int> rel;
            for (int pc : pcSet) rel.insert ((pc - root + 12) % 12);

            juce::String suffix;
            int matched = 1; // the root itself

            const bool maj3 = has (rel, 4), min3 = has (rel, 3);
            const bool p5 = has (rel, 7), b5 = has (rel, 6), aug5 = has (rel, 8);
            const bool maj7 = has (rel, 11), dom7 = has (rel, 10);
            const bool ext9 = has (rel, 2), sixth = has (rel, 9);
            const bool sus4 = has (rel, 5), sus2 = has (rel, 2);

            if (min3 && b5 && dom7)            { suffix = "m7b5"; matched = 4; }
            else if (min3 && b5 && sixth && !dom7 && !p5) { suffix = "dim7"; matched = 4; }
            else if (min3 && b5)               { suffix = "dim";  matched = 3; }
            else if (maj3 && aug5)             { suffix = "aug";  matched = 3; }
            else if (maj3 && p5)
            {
                matched = 3;
                if (maj7 && ext9)      { suffix = "maj9"; matched = 5; }
                else if (maj7)         { suffix = "maj7"; matched = 4; }
                else if (dom7 && ext9) { suffix = "9";    matched = 5; }
                else if (dom7)         { suffix = "7";    matched = 4; }
                else if (sixth)        { suffix = "6";    matched = 4; }
                else if (ext9)         { suffix = "add9"; matched = 4; }
            }
            else if (min3 && p5)
            {
                matched = 3;
                suffix = "m";
                if (dom7 && ext9)      { suffix = "m9";   matched = 5; }
                else if (dom7)         { suffix = "m7";   matched = 4; }
                else if (maj7)         { suffix = "mmaj7"; matched = 4; }
                else if (sixth)        { suffix = "m6";   matched = 4; }
                else if (ext9)         { suffix = "madd9"; matched = 4; }
            }
            else if (! maj3 && ! min3 && p5 && sus4)
            {
                matched = 3;
                suffix = dom7 ? "7sus4" : "sus4";
                if (dom7) matched = 4;
            }
            else if (! maj3 && ! min3 && p5 && sus2)
            {
                matched = 3;
                suffix = "sus2";
            }
            else if (p5 && ! maj3 && ! min3 && ! sus4)
            {
                matched = 2;
                suffix = "5";
            }
            else
            {
                continue; // this root explains nothing useful
            }

            candidates.push_back ({ root, suffix, matched });
        }

        if (candidates.empty())
        {
            result.chord = names.joinIntoString (" ");
            return result;
        }

        // Prefer: most pitch classes explained, then root == bass, then lowest root.
        const Candidate* best = &candidates[0];
        for (const auto& c : candidates)
        {
            const int cScore = c.matched * 2 + (c.root == bassPc ? 1 : 0);
            const int bScore = best->matched * 2 + (best->root == bassPc ? 1 : 0);
            if (cScore > bScore) best = &c;
        }

        juce::String chordName = juce::String (pitchClassName (best->root)) + best->suffix;
        if (best->root != bassPc)
            chordName += "/" + juce::String (pitchClassName (bassPc));

        result.chord = chordName;
        return result;
    }
}

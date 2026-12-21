#pragma once
// MG-2696: the key of a few bars, or of each section, with its evidence. Runs the one key module (key_estimate.h, notes
// only) on the notes that start in the bars, and says so when the notes leave the key or its mode open.
// Contract: specs/2696-mg-2696-extends-mg-736-single-key-estimate-module-with-shipped-and-n/contracts/key-phrase.md.
// Qt-free, no I/O, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/key_estimate.h"

namespace mg::analysis {

inline constexpr const char* kKeyPhraseSchema = "mg.key_phrase/1";

// The pitched notes (not drums, percussion or channel 10) that start in the bars, with their tracks' roles, and nothing
// else of the song. startBar counts from 0; bars <= 0 means to the end of the song.
Composition notesInBars(const Composition& song, int startBar, int bars);

// "C major", or for a tie every key: "C major or A minor (tie)".
std::string keyChoiceText(const std::vector<KeySignature>& keys);

struct ModeReading {
    std::string mode;    // major | minor | unresolved | undefined
    std::string reason;  // "" | tie | no_third | both_thirds | empty | flat_distribution
};
// The mode is open when tied best keys disagree on it, or when the third of the estimated mode does not outweigh the
// other third above the estimated tonic.
ModeReading readMode(const KeyEstimateResult& estimate, double majorThird, double minorThird);

struct KeyPhrase {
    int startBar = 0, bars = 0;  // startBar from 0
    KeyEstimateResult estimate;
    std::vector<KeyScore> best;  // up to five, best first; empty when undefined
    double majorThird = 0, minorThird = 0;  // weights above the estimated tonic
    ModeReading mode;
    std::optional<KeySignature> declared;  // the declared key at the first bar
    std::string text;                      // one sentence for people and models
};

struct SectionChord {
    int bar = 0;  // from 0
    std::string symbol;
    std::string name;  // in the section's own key; "" when that key is open or the chord is not known
};

struct SectionKey {
    std::string section;
    KeyPhrase phrase;
    std::vector<SectionChord> chords;  // those that start in the section
};

// options.mode is ignored: a phrase is always read from its notes only. Errors: those of estimateKeyWith.
Result<KeyPhrase> keyOfBars(const Composition& song, int startBar, int bars, KeyOptions options = {});
Result<std::vector<SectionKey>> keyOfSections(const Composition& song, const KeyOptions& options = {});

Json keyPhraseJson(const KeyPhrase& phrase);
Json sectionKeysJson(const std::vector<SectionKey>& sections);

}  // namespace mg::analysis

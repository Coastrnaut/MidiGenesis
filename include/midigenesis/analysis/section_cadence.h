#pragma once
// MG-1985 (album, system: measure): the cadence that closes each section, read in the key in force at the section's
// last beat (the declared key replaced by each declared key change from its bar on; the notes-only key estimate when the
// song declares no key), so a half cadence after a modulation is not read as an authentic cadence in the old key.
// Chords come from the frozen theory labeller (mg::theory::labelSpan: root and quality over one beat window); the
// cadence rules are applied here to root offsets from the local tonic, so a secondary dominant (V of V) before a root
// position dominant is a half cadence. The frozen MG-753 cadence checkers are not used or changed. A description of the
// harmony, not a quality judgement. Contract: specs/1985-mg-1985-album-system-measure/contracts/section-cadence.md.
// Qt-free, offline, deterministic.
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::analysis {

inline constexpr const char* kSectionCadenceSchema = "mg.section_cadence/1";

struct SectionCadenceHarmony {
    int root = -1;        // pitch class
    std::string quality;  // maj, min, dim, aug, dom7, maj7, min7, hdim7, dim7
    Tick start = 0;       // start of the beat window
    int bass = -1;        // lowest pitch sounding at the window start (-1 none)
    bool rootPosition = false;
};

struct SectionCadence {
    int index = 0;
    std::string label;
    int firstBar = 0, lastBar = 0;  // 0-based, inclusive
    KeySignature key;
    bool keyKnown = false;
    std::string keySource;  // declared | key_change | estimated | local_estimate (MG-2035) | "" (no key)
    std::optional<SectionCadenceHarmony> finalChord, penultimate;
    int top = -1;           // highest pitch sounding at the final's start (-1 none)
    std::string subtype;    // PAC, IAC, HC, DC, PC, none, unknown
    std::string reason;     // no_change | silent | unlabelled | no_key | ""
};

struct SectionCadenceReport {
    std::vector<SectionCadence> sections;  // song section order; sections of zero bars are skipped
};

// Section ends of `c` read in the key in force (FR-001..FR-004).
SectionCadenceReport sectionCadences(const Composition& c);
// As sectionCadences, but every section read in `key` (the whole-song reading the feature replaces; kept for comparison
// and for the planted-failure test).
SectionCadenceReport sectionCadencesInKey(const Composition& c, const KeySignature& key);
// MG-2035: each section read in the key its own notes give (notes-only estimate of the notes starting in the section,
// used when defined and untied; key source "local_estimate"), so a cadence in a passage in another key is found. A
// declared key change covering the section wins; otherwise, or when the local estimate is undefined or tied, the key is
// the one sectionCadences uses. A song without sections is read in 8-bar windows from bar 0 ("window 1", ...). The
// cadence rules are those of sectionCadences, which is unchanged.
SectionCadenceReport sectionCadencesLocalKey(const Composition& c);
// Canonical JSON, schema mg.section_cadence/1.
Json sectionCadencesJson(const SectionCadenceReport& r);
// True for the closing subtypes PAC, IAC and HC.
bool sectionCadenceCloses(const std::string& subtype);
// "C major", "Bb minor" (sharps except Eb, Ab, Bb).
std::string sectionCadenceKeyName(const KeySignature& k);

}  // namespace mg::analysis

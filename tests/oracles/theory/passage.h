// Passage model of the independent theory oracle mg_oracle_theory (MG-1049): mg.theory.notes/1 validation, voices,
// chord spans, pre/1 and sep/1, and the located-finding builder. Ported from the research reference
// scripts/experiments/theory_reference/theory_reference.py (version 3), which was written from the frozen definitions
// (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, -v2.md and amendments 1-2). Standard C++20 only;
// shares no code with the product (PROTOCOL.md).
#pragma once

#include "../metric_family/json.h"
#include "pyout.h"

#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace th {

constexpr std::int64_t kBar = 1920;
constexpr std::int64_t kBeat = 480;

// Test-only defect switches (contract mutation rows); consumers never pass them.
struct Plants {
    bool interval = false;      // interval taken lower - upper (signed), so classes 7 and 0 are missed
    bool rotation = false;      // profile rotated the wrong way
    bool voiceOrder = false;    // voices checked lowest first
    bool cadenceOrder = false;  // the IAC row is tried before the PAC row
};

// An input that is not mg.theory.notes/1; the message names the field (exit 5).
struct InputError : std::runtime_error {
    explicit InputError(const std::string& m) : std::runtime_error(m) {}
};

struct Note {
    std::int64_t on = 0;
    std::int64_t dur = 0;
    std::int64_t pitch = 0;
    std::int64_t end() const { return on + dur; }
    bool operator==(const Note& o) const { return on == o.on && dur == o.dur && pitch == o.pitch; }
    bool operator<(const Note& o) const {
        if (on != o.on) return on < o.on;
        if (dur != o.dur) return dur < o.dur;
        return pitch < o.pitch;
    }
};

struct Voice {
    int index = 0;
    std::string name;
    std::int64_t low = 0, high = 127;
    std::vector<Note> notes;  // sorted by onset
    int pos = 0;              // place in role order (differs from index only after sep/1)
    std::optional<std::string> base;  // source track name of a sep/1 line

    const Note* noteAt(std::int64_t t) const;
    std::optional<std::int64_t> pitchAt(std::int64_t t) const;
    bool restsIn(std::int64_t start, std::int64_t end) const;
    const Note* lastOnsetIn(std::int64_t start, std::int64_t end) const;
};

// A JSON scalar of the chord map compared as Python compares it (a number equals an int of the same value; null).
struct Val {
    bool isNull = true;
    bool isNum = false;
    double num = 0.0;
    bool equalsInt(std::optional<std::int64_t> v) const;  // Python `v == self` for an int or None
};

struct Span {
    std::int64_t tick = 0, dur = 0;
    std::optional<std::string> roman;
    Val root;
    std::set<double> pcs;        // numeric members of the pitch-class set
    std::set<std::string> other; // any other members (compared for set equality only)
    Val seventh;
    bool known = false;
    std::int64_t end() const { return tick + dur; }
    bool hasPc(double pc) const { return pcs.count(pc) > 0; }
};

struct ChordIn {
    std::int64_t tick = 0, dur = 0;
    std::string roman;
    Val root, seventh;
    std::set<double> pcs;
    std::set<std::string> other;
};

struct Passage {
    PV id;  // passage_id as given (or null)
    std::vector<Voice> voices;
    std::vector<ChordIn> chords;
    std::vector<std::int64_t> phraseEnds;
    bool hasKey = false;
    std::int64_t tonic = 0;
    std::string mode;
    std::vector<PV> offGrid;  // pre/1 diagnostics
};

Passage loadPassage(const oracle::JValue& data, int version, bool performed);
std::vector<Span> chordSpans(const std::vector<ChordIn>& chords, const std::string& mode);

// mg.theory.finding/1 (definitions section 15).
PV finding(const std::string& rule, const std::optional<std::string>& subtype, const std::vector<const Voice*>& voices,
           std::int64_t tick, const std::string& severity, PV evidence);
PV intOrNull(std::optional<std::int64_t> v);
PV pitchesPV(std::int64_t a, std::int64_t b);
PV toPV(const oracle::JValue& v);

extern const char* const kDefinitionsSha256;
extern const char* const kDefinitionsV2Sha256;

}  // namespace th
